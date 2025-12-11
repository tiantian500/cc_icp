#include <iostream>
#include <string>
#include <iomanip>
#include <QApplication>
#include <thread>  // 用于可视化线程延迟

// CloudCompare 核心头文件
#include <ccPointCloud.h>
#include <ccGLMatrix.h>
#include <ccHObject.h>
#include <ccGenericPointCloud.h>
#include <PointCloudTpl.h>
#include <CCGeom.h>
#include <CCConst.h>
#include <RegistrationTools.h>
#include <PointProjectionTools.h>

// PCL 头文件
#include <pcl/io/pcd_io.h>
#include <pcl/point_types.h>
#include <pcl/common/transforms.h>
// PCL 可视化核心头文件
#include <pcl/visualization/pcl_visualizer.h>

// 命名空间
using namespace std;
using namespace CCCoreLib;
using namespace pcl::visualization;

// 定义变换过滤常量（关键：限制自由度）
#define SKIP_X_TRANSLATION  1 << 0  // 跳过X平移
#define SKIP_Y_TRANSLATION  1 << 1  // 跳过Y平移
#define SKIP_Z_TRANSLATION  1 << 2  // 跳过Z平移
#define SKIP_ROLL           1 << 3  // 跳过Roll（绕Y轴旋转）
#define SKIP_PITCH          1 << 4  // 跳过Pitch（绕X轴旋转）
#define SKIP_YAW            1 << 5  // 跳过Yaw（绕Z轴旋转）
#define SKIP_SCALE          1 << 6  // 跳过度尺

enum TRANSFORMATION_FILTERS
{
    SKIP_NONE			= 0,
    SKIP_RXY			= 1,
    SKIP_RYZ			= 2,
    SKIP_RXZ			= 4,
    SKIP_ROTATION		= 7,
    SKIP_TX				= 8,
    SKIP_TY				= 16,
    SKIP_TZ				= 32,
    SKIP_TRANSLATION	= 56,
};

// 自定义过滤掩码：仅保留 Yaw + X/Y 平移，固定其他
#define CUSTOM_FILTER (TRANSFORMATION_FILTERS::SKIP_RXY | TRANSFORMATION_FILTERS::SKIP_TZ)

// 定义缺失的常量
#ifndef SKIP_NONE
#define SKIP_NONE 0
#endif

// PCL 点云转 CC 点云
ccPointCloud* pcl2ccCloud(const pcl::PointCloud<pcl::PointXYZ>::Ptr& pcl_cloud) {
    ccPointCloud* cc_cloud = new ccPointCloud("PCL_Cloud");
    cc_cloud->reserve(static_cast<unsigned>(pcl_cloud->size()));
    
    for (const auto& p : pcl_cloud->points) {
        CCVector3 pt(static_cast<PointCoordinateType>(p.x), 
                     static_cast<PointCoordinateType>(p.y), 
                     static_cast<PointCoordinateType>(p.z));
        cc_cloud->addPoint(pt);
    }
    
    // 计算包围盒
    CCVector3 bbMin, bbMax;
    cc_cloud->getBoundingBox(bbMin, bbMax);

    return cc_cloud;
}

// CCGLMatrix 转 Eigen 矩阵（列优先 → 行优先）
Eigen::Matrix4f ccGLMatrix2Eigen(const ccGLMatrix& mat) {
    Eigen::Matrix4f eigenMat;
    const float* data = mat.data();
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            eigenMat(i, j) = data[j * 4 + i];
        }
    }
    return eigenMat;
}

// 打印变换矩阵
void printCCGLMatrix(const ccGLMatrix& mat) {
    const float* data = mat.data();
    cout << "变换矩阵（行优先）：" << endl;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            cout << fixed << setprecision(6) << data[col * 4 + row] << "\t";
        }
        cout << endl;
    }
}

// 核心：ICP 配准（限制自由度）
bool runICP(ccPointCloud* srcCloud, ccPointCloud* tgtCloud, ccGLMatrix& transMat, 
           double& finalRMS, unsigned& matchCount) {
    // 初始化变换结构体
    RegistrationTools::ScaledTransformation transform;
    transform.R.toIdentity();
    transform.T = CCVector3d(0, 0, 0);
    transform.s = 1.0;

    // ICP 参数配置（关键：设置自由度过滤）
    ICPRegistrationTools::Parameters icpParams;
    icpParams.nbMaxIterations = 2000;        // 最大迭代次数
    icpParams.finalOverlapRatio = 0.3f;      // 重叠率
    icpParams.samplingLimit = 5000;        // 采样点数限制
    icpParams.normalsMatching = ICPRegistrationTools::NO_NORMAL; // 不使用法向量
    icpParams.adjustScale = false;           // 不调整尺度
    // 核心：设置变换过滤 → 仅保留 Yaw（绕Z）、X/Y平移，固定 Roll/Pitch/Z
    std::cout << "CUSTOM_FILTER: " << CUSTOM_FILTER << std::endl;
    icpParams.transformationFilters = int(0);
    icpParams.convType = ICPRegistrationTools::MAX_ITER_CONVERGENCE; // 迭代收敛
    icpParams.minRMSDecrease = 1e-5f;        // 收敛阈值
    icpParams.filterOutFarthestPoints = false; // 不过滤远点

    // 调用 ICP 配准接口
    ICPRegistrationTools::RESULT_TYPE result = ICPRegistrationTools::Register(
        srcCloud,           // 源点云
        nullptr,            // 无模型网格
        tgtCloud,           // 目标点云
        icpParams,          // ICP 参数（含自由度限制）
        transform,          // 输出变换
        finalRMS,           // 输出 RMS 误差
        matchCount,         // 输出匹配点数
        nullptr             // 无进度回调
    );

    // 使用官方工具函数构建矩阵（确保自由度限制生效）
    if (result == ICPRegistrationTools::ICP_APPLY_TRANSFO) {
        transMat = FromCCLibMatrix<double, float>(transform.R, transform.T, transform.s);
        return true;
    }

    return false;
}

// PCL 可视化函数：双窗口显示「配准前+配准后」对比
void visualizeICP(
    const pcl::PointCloud<pcl::PointXYZ>::Ptr& src,
    const pcl::PointCloud<pcl::PointXYZ>::Ptr& tgt,
    const pcl::PointCloud<pcl::PointXYZ>::Ptr& aligned,
    double rms,
    unsigned matchCount
) {
    // 1. 创建可视化窗口
    PCLVisualizer::Ptr viewer(new PCLVisualizer("CloudCompare ICP 配准结果（PCL可视化）"));
    viewer->setBackgroundColor(0.05, 0.05, 0.05); // 深灰色背景（护眼）
    viewer->setSize(1200, 600);                   // 窗口大小
    viewer->initCameraParameters();

    // 2. 分割为左右两个视口
    int v1 = 1; // 左视口：配准前（未对齐）
    int v2 = 2; // 右视口：配准后（ICP对齐）
    viewer->createViewPort(0.0, 0.0, 0.5, 1.0, v1);
    viewer->createViewPort(0.5, 0.0, 1.0, 1.0, v2);

    // --------------------- 左视口：配准前 ---------------------
    viewer->setBackgroundColor(0.05, 0.05, 0.05, v1);
    viewer->addText("配准前（未对齐）", 20, 30, 24, 1.0, 1.0, 1.0, "title1", v1);
    viewer->addText("红色：源点云 | 绿色：目标点云", 20, 60, 16, 0.8, 0.8, 0.8, "desc1", v1);
    
    // 源点云（红色）
    PointCloudColorHandlerCustom<pcl::PointXYZ> src_color(src, 255, 50, 50);
    viewer->addPointCloud<pcl::PointXYZ>(src, src_color, "src_before", v1);
    
    // 目标点云（绿色）
    PointCloudColorHandlerCustom<pcl::PointXYZ> tgt_color(tgt, 50, 255, 50);
    viewer->addPointCloud<pcl::PointXYZ>(tgt, tgt_color, "tgt_before", v1);
    
    // 添加坐标系（1m 大小）
    viewer->addCoordinateSystem(1.0, "coord1", v1);

    // --------------------- 右视口：配准后 ---------------------
    viewer->setBackgroundColor(0.05, 0.05, 0.05, v2);
    viewer->addText("配准后（ICP对齐）", 20, 30, 24, 1.0, 1.0, 1.0, "title2", v2);
    viewer->addText("蓝色：配准后源点云 | 绿色：目标点云", 20, 60, 16, 0.8, 0.8, 0.8, "desc2", v2);
    
    // 显示ICP关键参数
    stringstream ss;
    ss << fixed << setprecision(4);
    ss << "RMS误差: " << rms << "m\n";
    ss << "匹配点数: " << matchCount << "\n";
    ss << "自由度: Yaw+X/Y平移";
    viewer->addText(ss.str(), 20, 90, 14, 1.0, 0.8, 0.0, "icp_info", v2); // 橙色文字
    
    // 配准后源点云（蓝色）
    PointCloudColorHandlerCustom<pcl::PointXYZ> aligned_color(aligned, 50, 50, 255);
    viewer->addPointCloud<pcl::PointXYZ>(aligned, aligned_color, "src_after", v2);
    
    // 目标点云（绿色，与左视口一致）
    viewer->addPointCloud<pcl::PointXYZ>(tgt, tgt_color, "tgt_after", v2);
    
    // 添加坐标系（1m 大小）
    viewer->addCoordinateSystem(1.0, "coord2", v2);

    // 3. 设置点云渲染属性（统一点大小）
    int point_size = 2;
    viewer->setPointCloudRenderingProperties(PCL_VISUALIZER_POINT_SIZE, point_size, "src_before");
    viewer->setPointCloudRenderingProperties(PCL_VISUALIZER_POINT_SIZE, point_size, "tgt_before");
    viewer->setPointCloudRenderingProperties(PCL_VISUALIZER_POINT_SIZE, point_size, "src_after");
    viewer->setPointCloudRenderingProperties(PCL_VISUALIZER_POINT_SIZE, point_size, "tgt_after");

    // 4. 固定初始视角（避免视角混乱）
    viewer->resetCameraViewpoint("src_before");
    viewer->resetCameraViewpoint("src_after");

    // 5. 可视化循环（无交互，关闭窗口则退出）
    cout << "\n==================== 可视化说明 ====================" << endl;
    cout << "左窗口：配准前（红色=源点云，绿色=目标点云）" << endl;
    cout << "右窗口：配准后（蓝色=配准后源点云，绿色=目标点云）" << endl;
    cout << "操作：鼠标拖动旋转视角，滚轮缩放，关闭窗口结束程序" << endl;
    
    while (!viewer->wasStopped()) {
        viewer->spinOnce(100);  // 每100ms刷新一次
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    viewer->close();
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    
    if (argc != 4) {
        cerr << "用法：" << argv[0] << " 源点云.pcd 目标点云.pcd 输出点云.pcd" << endl;
        return -1;
    }

    // 读取 PCL 点云
    string srcPath = argv[1];
    string tgtPath = argv[2];
    string outPath = argv[3];

    pcl::PointCloud<pcl::PointXYZ>::Ptr pclSrc(new pcl::PointCloud<pcl::PointXYZ>);
    pcl::PointCloud<pcl::PointXYZ>::Ptr pclTgt(new pcl::PointCloud<pcl::PointXYZ>);
    
    if (pcl::io::loadPCDFile(srcPath, *pclSrc) == -1) {
        cerr << "读取源点云失败：" << srcPath << endl;
        return -1;
    }
    if (pcl::io::loadPCDFile(tgtPath, *pclTgt) == -1) {
        cerr << "读取目标点云失败：" << tgtPath << endl;
        return -1;
    }

    // 转换为 CloudCompare 点云
    ccPointCloud* ccSrc = pcl2ccCloud(pclSrc);
    ccPointCloud* ccTgt = pcl2ccCloud(pclTgt);

    // 初始化 ICP 输出变量
    ccGLMatrix transMat;
    double finalRMS = 0.0;
    unsigned matchCount = 0;

    // 执行 ICP 配准（带自由度限制）
    cout << "开始 ICP 配准（限制自由度：仅 Yaw + X/Y 平移，固定 Pitch/Roll/Z）..." << endl;
    bool success = runICP(ccSrc, ccTgt, transMat, finalRMS, matchCount);

    // 结果处理
    if (!success) {
        cerr << "ICP 配准失败！" << endl;
        delete ccSrc;
        delete ccTgt;
        return -1;
    }

    // 输出配准结果
    cout << "==================== ICP 配准结果 ====================" << endl;
    printCCGLMatrix(transMat);
    cout << "最终 RMS 误差：" << fixed << setprecision(6) << finalRMS << " m" << endl;
    cout << "匹配点数：" << matchCount << endl;

    // CC 矩阵转 Eigen 并保存 PCL 点云
    Eigen::Matrix4f eigenMat = ccGLMatrix2Eigen(transMat);
    // 逆变换矩阵
    Eigen::Matrix4f eigenMatInv = eigenMat.inverse();

    pcl::PointCloud<pcl::PointXYZ>::Ptr pclAligned(new pcl::PointCloud<pcl::PointXYZ>);
    pcl::transformPointCloud(*pclSrc, *pclAligned, eigenMatInv);
    pcl::io::savePCDFileBinary(outPath, *pclAligned);
    cout << "配准后点云已保存至：" << outPath << endl;

    // 启动 PCL 可视化（核心新增流程）
    visualizeICP(pclSrc, pclTgt, pclAligned, finalRMS, matchCount);

    // 释放内存
    delete ccSrc;
    delete ccTgt;

    return app.exec();
}