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

# 架构相关编译选项（aarch64 适配）
set(COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS "")
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm|aarch64|armv7|armv8|armhf")
    message(STATUS "Detected ARM Architecture: ${CMAKE_SYSTEM_PROCESSOR}")
    list(APPEND COMPILE_OPTIONS
        -march=native
        -mtune=native
    )
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "armv7|armhf|arm$")
        list(APPEND COMPILE_OPTIONS
            -mfloat-abi=hard
            -mfpu=neon
        )
    endif()
    set(ARM_EXTRA_LIBS m)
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

## Qt5
set(Qt5_DIR "/usr/lib/aarch64-linux-gnu/cmake/Qt5" CACHE PATH "Qt5 CMake config path")
set(Qt5Core_DIR "/usr/lib/aarch64-linux-gnu/cmake/Qt5Core" CACHE PATH "Qt5Core CMake config path")
set(Qt5Concurrent_DIR "/usr/lib/aarch64-linux-gnu/cmake/Qt5Concurrent" CACHE PATH "Qt5Concurrent CMake config path")
find_package(Qt5 REQUIRED COMPONENTS Core Concurrent)
if(Qt5_FOUND)
    include_directories(
        ${Qt5Core_INCLUDE_DIRS}
        ${Qt5Concurrent_INCLUDE_DIRS}
        /usr/include/aarch64-linux-gnu/qt5
        /usr/include/aarch64-linux-gnu/qt5/QtCore
        /usr/include/aarch64-linux-gnu/qt5/QtConcurrent
    )
    add_definitions(${Qt5Core_DEFINITIONS} ${Qt5Concurrent_DEFINITIONS})
    set(QT_LIBS ${Qt5Core_LIBRARIES} ${Qt5Concurrent_LIBRARIES})
    message(STATUS "Found Qt5: ${Qt5_VERSION}, Libraries: ${QT_LIBS}")
else()
    message(FATAL_ERROR "Qt5 Core/Concurrent not found! Install: sudo apt install qt5-default libqt5concurrent5")
endif()

# ========== 手动创建 CCCoreLibExport.h ==========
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

# 检查 nanoflann 文件是否存在，不存在则自动下载
set(NANOFLANN_HEADER "${CCCORELIB_ROOT}/extern/nanoflann/nanoflann.hpp")
if(NOT EXISTS ${NANOFLANN_HEADER})
    message(STATUS "Downloading nanoflann.hpp to ${CCCORELIB_ROOT}/extern/nanoflann/")
    file(MAKE_DIRECTORY ${CCCORELIB_ROOT}/extern/nanoflann)
    file(DOWNLOAD 
        "https://raw.githubusercontent.com/jlblancoc/nanoflann/1.4.2/include/nanoflann.hpp"
        ${NANOFLANN_HEADER}
        STATUS NANOFLANN_DOWNLOAD_STATUS
    )
    if(NOT NANOFLANN_DOWNLOAD_STATUS EQUAL 0)
        message(FATAL_ERROR "Failed to download nanoflann.hpp! Please download manually.")
    endif()
endif()

file(GLOB_RECURSE CCCORELIB_SOURCES
    ${CCCORELIB_ROOT}/src/*.cpp
    ${CCCORELIB_ROOT}/extern/nanoflann/*.hpp
)
if(NOT CCCORELIB_SOURCES)
    message(FATAL_ERROR "No CCCoreLib source files found! Check: ${CCCORELIB_ROOT}/src")
endif()

set(MAIN_SOURCES
    src/icp_cc.cpp
)

set(ALL_SOURCES
    ${MAIN_SOURCES}
    ${CCCORELIB_SOURCES}
)

# ========== 创建可执行目标 ==========
add_executable(cc_icp ${ALL_SOURCES})

# ========== 可执行目标配置 ==========
target_include_directories(cc_icp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include
    ${CCCORELIB_ROOT}/extern          # nanoflann 基础路径
    ${CCCORELIB_ROOT}/extern/nanoflann  # 关键：nanoflann 头文件路径
    ${PCL_INCLUDE_DIRS}
    ${Qt5Core_INCLUDE_DIRS}
    ${Qt5Concurrent_INCLUDE_DIRS}
    ${CMAKE_CURRENT_BINARY_DIR}/cccorelib_exports
    /usr/include/aarch64-linux-gnu/qt5
)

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

target_compile_definitions(cc_icp PRIVATE
    CC_CORE_LIB_USES_FLOAT
    PCL_NO_PRECOMPILE
    CC_CORE_LIB_STATIC_DEFINE
    CC_CORE_LIB_API=
    CCCORELIB_USE_QT_CONCURRENT=1
    QT_CORE_LIB
    QT_CONCURRENT_LIB
)

target_link_libraries(cc_icp PRIVATE
    ${PCL_LIBRARIES}
    ${QT_LIBS}
    pthread
    z
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
)

set_target_properties(cc_icp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
    DEBUG_POSTFIX "_d"
)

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
message(STATUS "nanoflann Path: ${CCCORELIB_ROOT}/extern/nanoflann")
message(STATUS "Output Executable: ${CMAKE_CURRENT_BINARY_DIR}/bin/cc_icp")
message(STATUS "=======================================\n")