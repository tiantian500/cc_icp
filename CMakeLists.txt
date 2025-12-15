# 最低版本要求（适配CCCoreLib的3.10）
cmake_minimum_required(VERSION 3.10)
project(cc_icp)

# ========== 全局基础配置（核心） ==========
# C++14 标准（和CCCoreLib保持一致）
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译模式（Release优化，适配aarch64）
set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)

# 位置无关代码（静态库/动态库通用）
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ========== aarch64 专属编译优化 ==========
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|armv8-a")
    message(STATUS "===== Detected AArch64 Architecture =====")
    # ARMv8-A 架构优化 + 浮点优化
    set(ARM_COMPILE_OPTIONS
        -march=armv8-a
        -mtune=cortex-a53  # 根据你的CPU型号调整（如cortex-a72）
        -O3
        -ffast-math
        -funroll-loops
        -fno-math-errno
        # 关闭无用警告（避免编译刷屏）
        -Wno-psabi
        -Wno-unused-parameter
        -Wno-sign-compare
    )
    # ARM 专属链接库
    set(ARM_LINK_LIBS m dl rt pthread z)
else()
    set(ARM_COMPILE_OPTIONS -O3)
    set(ARM_LINK_LIBS pthread z)
endif()

# ========== 导入自定义脚本（可选，保留） ==========
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake)
else()
    message(WARNING "⚠️ Install.cmake not found in cmake/ directory (optional)")
endif()

# ========== 查找系统依赖（PCL + OpenMP） ==========
# OpenMP（可选，并行优化）
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND ARM_COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
    list(APPEND ARM_LINK_LIBS ${OpenMP_CXX_LIBRARIES})
    message(STATUS "✅ OpenMP found, enabled parallel compilation")
else()
    message(WARNING "⚠️ OpenMP not found, disable parallel compilation")
endif()

# PCL 核心依赖（必须）
find_package(PCL REQUIRED COMPONENTS io common visualization)
if(PCL_FOUND)
    message(STATUS "✅ PCL found: ${PCL_VERSION}")
    # PCL 包含路径 + 定义
    include_directories(${PCL_INCLUDE_DIRS})
    link_directories(${PCL_LIBRARY_DIRS})
    add_definitions(${PCL_DEFINITIONS})
else()
    message(FATAL_ERROR "❌ PCL not found! Please install PCL first.")
endif()

# ========== CCCoreLib 配置（核心修复） ==========
# 1. 定义CCCoreLib路径
set(CCCORELIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/CCCoreLib")

# 2. 路径有效性校验
if(NOT EXISTS ${CCCORELIB_ROOT})
    message(FATAL_ERROR "❌ CCCoreLib root dir not found: ${CCCORELIB_ROOT}")
endif()
if(NOT EXISTS ${CCCORELIB_ROOT}/CMakeLists.txt)
    message(FATAL_ERROR "❌ CCCoreLib CMakeLists.txt not found: ${CCCORELIB_ROOT}/CMakeLists.txt")
endif()

# 3. 提前创建CCCoreLib导出目录（解决文件生成失败）
set(CCCORELIB_EXPORT_DIR "${CMAKE_BINARY_DIR}/CCCoreLib_build/exports")
file(MAKE_DIRECTORY ${CCCORELIB_EXPORT_DIR})
message(STATUS "✅ CCCoreLib export dir created: ${CCCORELIB_EXPORT_DIR}")

# 4. 修复CACHE变量（CMake 3.10.2 严格语法）
# 强制关闭CCCoreLib的高版本依赖（Qt/CGAL/TBB）
set(CCCORELIB_USE_QT_CONCURRENT OFF CACHE BOOL "Disable QtConcurrent for aarch64" FORCE)
set(CCCORELIB_USE_CGAL OFF CACHE BOOL "Disable CGAL for aarch64" FORCE)
set(CCCORELIB_USE_TBB OFF CACHE BOOL "Disable TBB for aarch64" FORCE)
set(CCCORELIB_SHARED OFF CACHE BOOL "Build CCCoreLib as static library" FORCE)
set(CCCORELIB_SCALAR_DOUBLE OFF CACHE BOOL "Use float for aarch64" FORCE)

# 5. 禁用默认安装路径（避免权限问题）
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/dummy_install" CACHE PATH "Dummy install prefix" FORCE)

# 6. 添加CCCoreLib子目录（指定二进制目录，避免缓存冲突）
add_subdirectory(
    ${CCCORELIB_ROOT}
    ${CMAKE_BINARY_DIR}/CCCoreLib_build  # 显式指定二进制目录
    EXCLUDE_FROM_ALL  # 仅按需编译，不加入默认目标
)

# 7. 验证CCCoreLib目标 + 修复链接/包含路径（核心兜底）
if(TARGET CCCoreLib)
    # 强制指定链接语言（双重保障）
    set_target_properties(CCCoreLib PROPERTIES
        LINKER_LANGUAGE CXX
        COMPILE_OPTIONS "${ARM_COMPILE_OPTIONS}"  # 传递ARM优化选项
    )
    # 补充导出目录到包含路径（解决头文件找不到）
    target_include_directories(CCCoreLib PUBLIC
        ${CCCORELIB_EXPORT_DIR}
        ${CCCORELIB_ROOT}/include
        ${CCCORELIB_ROOT}/include/CCCoreLib
    )
    message(STATUS "✅ CCCoreLib target initialized successfully")
else()
    message(FATAL_ERROR "❌ CCCoreLib target not created! Check CCCoreLib/CMakeLists.txt")
endif()

# ========== 主程序（cc_icp）编译配置 ==========
# 1. 包含路径（覆盖所有依赖）
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src          # 主程序源码头文件
    ${CCCORELIB_ROOT}/include                # CCCoreLib公共头文件
    ${CCCORELIB_ROOT}/include/CCCoreLib      # CCCoreLib核心头文件
    ${CCCORELIB_EXPORT_DIR}                  # 导出头文件目录
    ${PCL_INCLUDE_DIRS}                      # PCL头文件
)

# 2. 编译主程序
add_executable(cc_icp
    src/icp_cc.cpp  # 你的主程序源码（根据实际文件名调整）
    # 如需其他源码，添加此处...
)

# 3. 主程序依赖（确保先编译CCCoreLib）
add_dependencies(cc_icp CCCoreLib)

# 4. 主程序编译选项
target_compile_options(cc_icp PRIVATE
    ${ARM_COMPILE_OPTIONS}
    -Wall          # 基础警告
    -Wno-unused-variable  # 关闭无用警告
)

# 5. 主程序宏定义（和CCCoreLib保持一致）
target_compile_definitions(cc_icp PRIVATE
    CC_CORE_LIB_USES_FLOAT    # 浮点类型一致
    PCL_NO_PRECOMPILE         # 禁用PCL预编译
    __ARM_NEON__              # 启用ARM NEON优化
)

# ========== 链接依赖（核心） ==========
target_link_libraries(cc_icp PRIVATE
    CCCoreLib::CCCoreLib  # CCCoreLib别名（兼容官方配置）
    ${PCL_LIBRARIES}      # PCL核心库
    ${ARM_LINK_LIBS}      # ARM专属链接库
)

# ========== 输出配置（可选） ==========
# 主程序输出目录（统一到build/bin）
set_target_properties(cc_icp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ========== 调试信息（可选，便于排查） ==========
message(STATUS "========================================")
message(STATUS "📌 Build Summary (AArch64 + CMake 3.10.2)")
message(STATUS "========================================")
message(STATUS "CCCoreLib Root:      ${CCCORELIB_ROOT}")
message(STATUS "CCCoreLib Export Dir:${CCCORELIB_EXPORT_DIR}")
message(STATUS "ARM Compile Options: ${ARM_COMPILE_OPTIONS}")
message(STATUS "PCL Libraries:       ${PCL_LIBRARIES}")
message(STATUS "Output Binary:       ${CMAKE_BINARY_DIR}/bin/cc_icp")
message(STATUS "CMake Version:       ${CMAKE_VERSION}")
message(STATUS "System Arch:         ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "========================================")