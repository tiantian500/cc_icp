#include <iostream>
#include <string>
#include <iomanip>
#include <thread>
#include <memory>
#include <cmath>
#include <sstream>
#include <chrono>

// ===================== 头文件包含（CCCoreLib 原生路径格式） =====================
// CCCoreLib 核心头文件（直接用 <> 包含，依赖 CMake 配置 include 路径）
#include <CCCoreLib.h>
#include <CCGeom.h>
#include <CCConst.h>
#include <SquareMatrix.h>
#include <GenericCloud.h>
#include <GenericIndexedCloudPersist.h>
#include <PointCloudTpl.h>
#include <PointProjectionTools.h>  // 原生路径（关键修正）
#include <RegistrationTools.h>
#include <BoundingBox.h>
#include <ScalarField.h>

// 2. Eigen 头文件
#include <Eigen/Core>
#include <Eigen/Geometry>

// 3. PCL 头文件
#include <pcl/point_types.h>
#include <pcl/io/pcd_io.h>
#include <pcl/common/transforms.h>
#include <pcl/visualization/pcl_visualizer.h>

// ===================== 命名空间 & 常量定义 =====================
using namespace CCCoreLib;
using Eigen::Matrix4f;
using Eigen::Matrix3f;
using Eigen::Vector3f;
using std::cerr;
using std::cout;
using std::endl;
using std::fixed;
using std::setprecision;
using std::string;
using std::stringstream;
using std::unique_ptr;

// 自由度过滤枚举（CCCoreLib 原生定义兼容）
enum TransformationFilterFlags {
    SKIP_X_TRANSLATION  = 1 << 0,
    SKIP_Y_TRANSLATION  = 1 << 1,
    SKIP_Z_TRANSLATION  = 1 << 2,
    SKIP_ROLL           = 1 << 3,
    SKIP_PITCH          = 1 << 4,
    SKIP_YAW            = 1 << 5,
    SKIP_SCALE          = 1 << 6
};
const int CUSTOM_FILTER = SKIP_ROLL | SKIP_PITCH | SKIP_Z_TRANSLATION;

// ===================== 核心类型定义 =====================
using CCCorePointCloud = PointCloudTpl<GenericIndexedCloudPersist>;

// ===================== 工具函数1：PCL 转 CCCoreLib =====================
unique_ptr<CCCorePointCloud> pcl2ccCoreCloud(const pcl::PointCloud<pcl::PointXYZ>::Ptr& pcl_cloud) {
    if (!pcl_cloud || pcl_cloud->empty()) {
        cerr << "[ERROR] 输入PCL点云为空！" << endl;
        return nullptr;
    }

    auto cc_cloud = std::make_unique<CCCorePointCloud>();
    cc_cloud->reserve(static_cast<unsigned>(pcl_cloud->size()));
    
    for (const auto& p : pcl_cloud->points) {
        if (std::isnan(p.x) || std::isnan(p.y) || std::isnan(p.z) || 
            std::isinf(p.x) || std::isinf(p.y) || std::isinf(p.z)) {
            continue;
        }
        
        CCVector3 pt(static_cast<PointCoordinateType>(p.x), 
                     static_cast<PointCoordinateType>(p.y), 
                     static_cast<PointCoordinateType>(p.z));
        cc_cloud->addPoint(pt);
    }

    if (cc_cloud->size() < 3) {
        cerr << "[ERROR] 转换后点云点数不足！当前：" << cc_cloud->size() 
             << "，需至少3个有效点" << endl;
        return nullptr;
    }

    cout << "[INFO] PCL转CCCoreLib成功，有效点数：" << cc_cloud->size() << endl;
    return cc_cloud;
}

// ===================== 工具函数2：ScaledTransformation 转 Eigen 矩阵 =====================
Matrix4f transformToEigen(const RegistrationTools::ScaledTransformation& transform) {
    Matrix4f eigenMat = Matrix4f::Identity();

    // SquareMatrix 元素访问（CCCoreLib 原生接口）
    Matrix3f rotMat;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            rotMat(i, j) = static_cast<float>(transform.R.getValue(i, j));
        }
    }

    // 平移向量转换
    Vector3f transVec(
        static_cast<float>(transform.T.x),
        static_cast<float>(transform.T.y),
        static_cast<float>(transform.T.z)
    );

    // 尺度因子
    float scale = static_cast<float>(transform.s);

    // 构建4×4变换矩阵
    eigenMat.block<3, 3>(0, 0) = rotMat * scale;
    eigenMat.block<3, 1>(0, 3) = transVec;

    return eigenMat;
}

// ===================== 工具函数3：打印变换矩阵 =====================
void printEigenMatrix(const Matrix4f& mat) {
    cout << "\n=== 4×4变换矩阵（行优先） ===" << endl;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            cout << fixed << setprecision(6) << mat(row, col) << "\t";
        }
        cout << endl;
    }
}

// ===================== 核心：ICP 配准 =====================
bool runICP(CCCorePointCloud* srcCloud, 
            CCCorePointCloud* tgtCloud, 
            RegistrationTools::ScaledTransformation& transform,
            double& finalRMS, 
            unsigned& matchCount) {
    if (!srcCloud || !tgtCloud) {
        cerr << "[ERROR] 源/目标点云指针为空！" << endl;
        return false;
    }
    if (srcCloud->size() < 3 || tgtCloud->size() < 3) {
        cerr << "[ERROR] 点云点数不足！源：" << srcCloud->size() 
             << "，目标：" << tgtCloud->size() << "（需至少3个有效点）" << endl;
        return false;
    }

    // 初始化变换
    transform.R.toIdentity();
    transform.T = CCVector3d(0.0, 0.0, 0.0);
    transform.s = 1.0;

    // ICP 参数配置
    ICPRegistrationTools::Parameters icpParams;
    icpParams.convType = ICPRegistrationTools::MAX_ITER_CONVERGENCE;
    icpParams.nbMaxIterations = 2000;
    icpParams.minRMSDecrease = 1e-5f;
    icpParams.finalOverlapRatio = 0.3f;
    icpParams.samplingLimit = 5000;
    icpParams.adjustScale = false;
    icpParams.filterOutFarthestPoints = false;
    icpParams.normalsMatching = ICPRegistrationTools::NO_NORMAL;
    icpParams.transformationFilters = CUSTOM_FILTER;

    cout << "[INFO] 开始ICP配准（限制：仅Yaw+X/Y平移，固定Roll/Pitch/Z平移）..." << endl;
    auto start = std::chrono::steady_clock::now();

    // 调用 CCCoreLib ICP 核心接口
    ICPRegistrationTools::RESULT_TYPE result = ICPRegistrationTools::Register(
        tgtCloud,
        nullptr,
        srcCloud,
        icpParams,
        transform,
        finalRMS,
        matchCount,
        nullptr
    );

    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    cout << "[INFO] ICP配准耗时：" << duration << "ms" << endl;

    if (result != ICPRegistrationTools::ICP_APPLY_TRANSFO) {
        cerr << "[ERROR] ICP配准失败！错误码：" << result << endl;
        return false;
    }

    return true;
}

// ===================== PCL 可视化 =====================
void visualizeICP(
    const pcl::PointCloud<pcl::PointXYZ>::Ptr& src,
    const pcl::PointCloud<pcl::PointXYZ>::Ptr& tgt,
    const pcl::PointCloud<pcl::PointXYZ>::Ptr& aligned,
    double rms,
    unsigned matchCount
) {
    pcl::visualization::PCLVisualizer::Ptr viewer(
        new pcl::visualization::PCLVisualizer("CCCoreLib ICP 配准结果（PCL可视化）")
    );
    viewer->setBackgroundColor(0.05, 0.05, 0.05);
    viewer->setSize(1200, 600);
    viewer->initCameraParameters();

    int v1 = 1, v2 = 2;
    viewer->createViewPort(0.0, 0.0, 0.5, 1.0, v1);
    viewer->createViewPort(0.5, 0.0, 1.0, 1.0, v2);

    // 左视口：配准前
    viewer->setBackgroundColor(0.05, 0.05, 0.05, v1);
    viewer->addText("配准前（未对齐）", 20, 30, 24, 1.0, 1.0, 1.0, "title1", v1);
    viewer->addText("红色：源点云 | 绿色：目标点云", 20, 60, 16, 0.8, 0.8, 0.8, "desc1", v1);
    
    pcl::visualization::PointCloudColorHandlerCustom<pcl::PointXYZ> src_color(src, 255, 50, 50);
    viewer->addPointCloud<pcl::PointXYZ>(src, src_color, "src_before", v1);
    
    pcl::visualization::PointCloudColorHandlerCustom<pcl::PointXYZ> tgt_color(tgt, 50, 255, 50);
    viewer->addPointCloud<pcl::PointXYZ>(tgt, tgt_color, "tgt_before", v1);
    
    viewer->addCoordinateSystem(1.0, "coord1", v1);

    // 右视口：配准后
    viewer->setBackgroundColor(0.05, 0.05, 0.05, v2);
    viewer->addText("配准后（ICP对齐）", 20, 30, 24, 1.0, 1.0, 1.0, "title2", v2);
    viewer->addText("蓝色：配准后源点云 | 绿色：目标点云", 20, 60, 16, 0.8, 0.8, 0.8, "desc2", v2);
    
    stringstream ss;
    ss << fixed << setprecision(4);
    ss << "RMS误差: " << rms << "m\n";
    ss << "匹配点数: " << matchCount << "\n";
    ss << "自由度: Yaw+X/Y平移";
    viewer->addText(ss.str(), 20, 90, 14, 1.0, 0.8, 0.0, "icp_info", v2);
    
    pcl::visualization::PointCloudColorHandlerCustom<pcl::PointXYZ> aligned_color(aligned, 50, 50, 255);
    viewer->addPointCloud<pcl::PointXYZ>(aligned, aligned_color, "src_after", v2);
    
    viewer->addPointCloud<pcl::PointXYZ>(tgt, tgt_color, "tgt_after", v2);
    
    viewer->addCoordinateSystem(1.0, "coord2", v2);

    // 设置点云渲染属性
    int point_size = 2;
    viewer->setPointCloudRenderingProperties(pcl::visualization::PCL_VISUALIZER_POINT_SIZE, point_size, "src_before");
    viewer->setPointCloudRenderingProperties(pcl::visualization::PCL_VISUALIZER_POINT_SIZE, point_size, "tgt_before");
    viewer->setPointCloudRenderingProperties(pcl::visualization::PCL_VISUALIZER_POINT_SIZE, point_size, "src_after");
    viewer->setPointCloudRenderingProperties(pcl::visualization::PCL_VISUALIZER_POINT_SIZE, point_size, "tgt_after");

    viewer->resetCameraViewpoint("src_before");
    viewer->resetCameraViewpoint("src_after");

    // 可视化说明
    cout << "\n=== 可视化操作说明 ===" << endl;
    cout << "左窗口：配准前（红色=源点云，绿色=目标点云）" << endl;
    cout << "右窗口：配准后（蓝色=配准后源点云，绿色=目标点云）" << endl;
    cout << "操作：鼠标拖动旋转视角，滚轮缩放，关闭窗口结束程序" << endl;
    
    while (!viewer->wasStopped()) {
        viewer->spinOnce(100);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    viewer->close();
}

// ===================== 主函数 =====================
int main(int argc, char** argv) {
    if (argc != 4) {
        cerr << "【用法】" << argv[0] << " 源点云.pcd 目标点云.pcd 输出点云.pcd" << endl;
        return -1;
    }

    const string srcPath = argv[1];
    const string tgtPath = argv[2];
    const string outPath = argv[3];

    // 读取PCL点云
    pcl::PointCloud<pcl::PointXYZ>::Ptr pclSrc(new pcl::PointCloud<pcl::PointXYZ>);
    pcl::PointCloud<pcl::PointXYZ>::Ptr pclTgt(new pcl::PointCloud<pcl::PointXYZ>);
    
    if (pcl::io::loadPCDFile(srcPath, *pclSrc) == -1) {
        cerr << "[ERROR] 读取源点云失败：" << srcPath << endl;
        return -1;
    }
    if (pcl::io::loadPCDFile(tgtPath, *pclTgt) == -1) {
        cerr << "[ERROR] 读取目标点云失败：" << tgtPath << endl;
        return -1;
    }

    cout << "[INFO] 源点云点数：" << pclSrc->size() << endl;
    cout << "[INFO] 目标点云点数：" << pclTgt->size() << endl;

    // 转换为CCCoreLib点云
    auto ccSrc = pcl2ccCoreCloud(pclSrc);
    auto ccTgt = pcl2ccCoreCloud(pclTgt);
    if (!ccSrc || !ccTgt) {
        cerr << "[ERROR] PCL转CCCoreLib点云失败！" << endl;
        return -1;
    }

    // 初始化ICP变量
    RegistrationTools::ScaledTransformation transform;
    double finalRMS = 0.0;
    unsigned matchCount = 0;

    // 执行ICP配准
    bool success = runICP(ccSrc.get(), ccTgt.get(), transform, finalRMS, matchCount);
    if (!success) {
        cerr << "[ERROR] ICP配准失败！" << endl;
        return -1;
    }

    // 输出配准结果
    cout << "\n=== ICP 配准结果 ===" << endl;
    Matrix4f eigenMat = transformToEigen(transform);
    printEigenMatrix(eigenMat);
    cout << "最终RMS误差：" << fixed << setprecision(6) << finalRMS << " m" << endl;
    cout << "匹配点数：" << matchCount << endl;

    // 应用变换并保存
    Matrix4f eigenMatInv = eigenMat.inverse();
    pcl::PointCloud<pcl::PointXYZ>::Ptr pclAligned(new pcl::PointCloud<pcl::PointXYZ>);
    pcl::transformPointCloud(*pclSrc, *pclAligned, eigenMatInv);
    
    if (pcl::io::savePCDFileBinary(outPath, *pclAligned) == -1) {
        cerr << "[ERROR] 保存配准后点云失败：" << outPath << endl;
        return -1;
    }
    cout << "[INFO] 配准后点云已保存至：" << outPath << endl;

    // 可视化
    visualizeICP(pclSrc, pclTgt, pclAligned, finalRMS, matchCount);

    return 0;
}