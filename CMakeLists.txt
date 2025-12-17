cmake_minimum_required(VERSION 3.10)
project(cc_icp VERSION 1.0 LANGUAGES CXX)

# 全局编译配置
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/" ${CMAKE_MODULE_PATH})

# 默认构建类型为Release
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# 架构相关编译选项（aarch64 适配：移除 -mfloat-abi=hard）
set(COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS "")
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm|aarch64|armv7|armv8|armhf")
    message(STATUS "Detected ARM Architecture: ${CMAKE_SYSTEM_PROCESSOR}")
    list(APPEND COMPILE_OPTIONS
        -march=native
        -mtune=native
    )
    # 仅 32位 ARM 启用 -mfloat-abi=hard 和 -mfpu=neon
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "armv7|armhf|arm$")
        list(APPEND COMPILE_OPTIONS
            -mfloat-abi=hard
            -mfpu=neon
        )
    endif()
    set(ARM_EXTRA_LIBS m)  # 数学库
else()
    message(STATUS "Detected x86_64 Architecture")
endif()
list(FILTER COMPILE_OPTIONS EXCLUDE REGEX "^$")

# 查找系统依赖
## OpenMP
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
    set(OPENMP_LIBS OpenMP::OpenMP_CXX)
else()
    set(OPENMP_LIBS "")
    message(WARNING "OpenMP not found - parallel processing disabled")
endif()

## PCL
find_package(PCL 1.8 REQUIRED COMPONENTS io common visualization)
if(PCL_FOUND)
    include_directories(${PCL_INCLUDE_DIRS})
    link_directories(${PCL_LIBRARY_DIRS})
    add_definitions(${PCL_DEFINITIONS})
    message(STATUS "Found PCL: ${PCL_VERSION}")
else()
    message(FATAL_ERROR "PCL library not found - required for point cloud processing")
endif()

## Qt5（核心：显式查找 Core + Concurrent 模块，适配 CMake 3.10）
# 手动指定 Qt5 模块路径（aarch64 环境默认路径）
set(Qt5_DIR "/usr/lib/aarch64-linux-gnu/cmake/Qt5" CACHE PATH "Qt5 CMake config path")
set(Qt5Core_DIR "/usr/lib/aarch64-linux-gnu/cmake/Qt5Core" CACHE PATH "Qt5Core CMake config path")
set(Qt5Concurrent_DIR "/usr/lib/aarch64-linux-gnu/cmake/Qt5Concurrent" CACHE PATH "Qt5Concurrent CMake config path")

# 查找 Qt5 Core 和 Concurrent 模块
find_package(Qt5 REQUIRED COMPONENTS Core Concurrent)
if(Qt5_FOUND)
    # 添加 Qt 头文件路径
    include_directories(
        ${Qt5Core_INCLUDE_DIRS}
        ${Qt5Concurrent_INCLUDE_DIRS}
        /usr/include/aarch64-linux-gnu/qt5  # 兜底：Qt5 全局头文件路径
        /usr/include/aarch64-linux-gnu/qt5/QtCore
        /usr/include/aarch64-linux-gnu/qt5/QtConcurrent
    )
    # 添加 Qt 编译定义
    add_definitions(${Qt5Core_DEFINITIONS} ${Qt5Concurrent_DEFINITIONS})
    # 保存 Qt 链接库
    set(QT_LIBS ${Qt5Core_LIBRARIES} ${Qt5Concurrent_LIBRARIES})
    message(STATUS "Found Qt5: ${Qt5_VERSION}, Libraries: ${QT_LIBS}")
else()
    message(FATAL_ERROR "Qt5 Core/Concurrent not found! Install: sudo apt install qt5-default libqt5concurrent5")
endif()

# ========== 手动创建 CCCoreLibExport.h（解决头文件缺失） ==========
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/cccorelib_exports)
set(EXPORT_HEADER_PATH "${CMAKE_CURRENT_BINARY_DIR}/cccorelib_exports/CCCoreLibExport.h")
file(WRITE ${EXPORT_HEADER_PATH} "
#ifndef CC_CORE_LIB_EXPORT_H
#define CC_CORE_LIB_EXPORT_H
#define CC_CORE_LIB_API 
#define CC_CORE_LIB_STATIC_DEFINE
#define CC_CORE_LIB_NO_EXPORT
#define CC_CORE_LIB_DEPRECATED __attribute__((deprecated))
#endif // CC_CORE_LIB_EXPORT_H
")
include_directories(${CMAKE_CURRENT_BINARY_DIR}/cccorelib_exports)

# ========== 收集所有源码 ==========
set(CCCORELIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/CCCoreLib")
if(NOT EXISTS ${CCCORELIB_ROOT})
    message(FATAL_ERROR "CCCoreLib source not found at: ${CCCORELIB_ROOT}")
endif()

# 1. 收集 CCCoreLib 所有源码
file(GLOB_RECURSE CCCORELIB_SOURCES
    ${CCCORELIB_ROOT}/src/*.cpp
    ${CCCORELIB_ROOT}/extern/nanoflann/*.hpp
)
if(NOT CCCORELIB_SOURCES)
    message(FATAL_ERROR "No CCCoreLib source files found! Check: ${CCCORELIB_ROOT}/src")
endif()

# 2. 收集主程序源码
set(MAIN_SOURCES
    src/icp_cc.cpp
    # 补充其他主程序源码（如有）
)

# 3. 合并所有源码
set(ALL_SOURCES
    ${MAIN_SOURCES}
    ${CCCORELIB_SOURCES}
)

# ========== 创建可执行目标 ==========
add_executable(cc_icp ${ALL_SOURCES})

# ========== 可执行目标配置 ==========
# 头文件路径（包含所有依赖）
target_include_directories(cc_icp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include
    ${CCCORELIB_ROOT}/extern
    ${PCL_INCLUDE_DIRS}
    ${Qt5Core_INCLUDE_DIRS}
    ${Qt5Concurrent_INCLUDE_DIRS}
    ${CMAKE_CURRENT_BINARY_DIR}/cccorelib_exports
    /usr/include/aarch64-linux-gnu/qt5  # Qt5 兜底路径
)

# 编译选项
target_compile_options(cc_icp PRIVATE
    ${COMPILE_OPTIONS}
    -Wall
    -Wextra
    -Wno-unused-parameter
    -Wno-sign-compare
    -Wno-unused-variable
    $<$<CONFIG:RELEASE>:-O3>
    $<$<CONFIG:DEBUG>:-g -O0>
)

# 编译宏定义（启用 QtConcurrent）
target_compile_definitions(cc_icp PRIVATE
    CC_CORE_LIB_USES_FLOAT
    PCL_NO_PRECOMPILE
    CC_CORE_LIB_STATIC_DEFINE
    CC_CORE_LIB_API=
    CCCORELIB_USE_QT_CONCURRENT=1  # 启用 QtConcurrent
    QT_CORE_LIB                    # 标记 Qt Core 库
    QT_CONCURRENT_LIB              # 标记 Qt Concurrent 库
)

# 链接依赖（核心：添加 Qt 库）
target_link_libraries(cc_icp PRIVATE
    ${PCL_LIBRARIES}
    ${QT_LIBS}          # Qt5 Core + Concurrent
    pthread
    z
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
)

# 可执行文件输出配置
set_target_properties(cc_icp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
    DEBUG_POSTFIX "_d"
)

# 安装配置（可选）
install(TARGETS cc_icp
    RUNTIME DESTINATION bin
)

# 构建信息汇总
message(STATUS "\n===== Build Configuration Summary =====")
message(STATUS "Project: ${PROJECT_NAME} v${PROJECT_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Architecture: ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "Compile Options: ${COMPILE_OPTIONS}")
message(STATUS "Qt5 Libraries: ${QT_LIBS}")
message(STATUS "Output Executable: ${CMAKE_CURRENT_BINARY_DIR}/bin/cc_icp")
message(STATUS "=======================================\n")