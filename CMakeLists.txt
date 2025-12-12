cmake_minimum_required(VERSION 3.10)
project(cc_icp)

# ========== 全局基础配置（纯CMake 3.10.2语法） ==========
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

# ========== aarch64 专属编译优化（核心） ==========
set(CCCORELIB_COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS m dl rt)  # aarch64必需系统库

# 仅针对aarch64架构配置
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|armv8|armv8-a")
    message(STATUS "===== Detected AArch64 Architecture (CMake 3.10.2) =====")
    # aarch64编译选项（全部为CMake 3.10.2兼容语法）
    set(CCCORELIB_COMPILE_OPTIONS
        -march=armv8-a
        -mtune=cortex-a53
        -ffast-math
        -funroll-loops
        -fno-math-errno
        -Wno-psabi
        -Wno-unused-parameter
        -Wno-sign-compare
        -O3  # 直接用-O3替代高版本的$<CONFIG>语法
    )
else()
    message(STATUS "===== Detected x86_64 Architecture =====")
    set(CCCORELIB_COMPILE_OPTIONS -O3)
endif()

# ========== 1. 查找系统依赖（CMake 3.10.2兼容） ==========
# OpenMP（可选，兼容低版本）
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND CCCORELIB_COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
    set(OPENMP_LIBS ${OpenMP_CXX_LIBRARIES})
else()
    set(OPENMP_LIBS "")
    message(WARNING "⚠️ OpenMP not found on aarch64 (CMake 3.10.2)")
endif()

# PCL（核心依赖，强制检查）
find_package(PCL REQUIRED COMPONENTS io common visualization)
include_directories(${PCL_INCLUDE_DIRS})
link_directories(${PCL_LIBRARY_DIRS})
add_definitions(${PCL_DEFINITIONS})

# ========== 2. 配置CCCoreLib（修复CACHE语法，适配3.10.2） ==========
set(CCCORELIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/CCCoreLib")

# 路径校验
if(NOT EXISTS ${CCCORELIB_ROOT})
    message(FATAL_ERROR "CCCoreLib path not found! Path: ${CCCORELIB_ROOT}")
endif()
if(NOT EXISTS ${CCCORELIB_ROOT}/CMakeLists.txt)
    message(FATAL_ERROR "CCCoreLib CMakeLists.txt not found!")
endif()

# ========== 核心修复：给CACHE变量补充类型参数（CMake 3.10.2必需） ==========
# 格式：set(变量名 值 CACHE 类型 "描述" FORCE)
set(CCCORELIB_USE_QT_CONCURRENT OFF CACHE BOOL "Disable QtConcurrent for aarch64" FORCE)
set(CCCORELIB_SHARED OFF CACHE BOOL "Build CCCoreLib as static library" FORCE)
set(CCCORELIB_SCALAR_DOUBLE OFF CACHE BOOL "Use float scalar type for aarch64" FORCE)
set(CCCORELIB_USE_CGAL OFF CACHE BOOL "Disable CGAL for aarch64" FORCE)
set(CCCORELIB_USE_TBB OFF CACHE BOOL "Disable TBB for aarch64" FORCE)

# 禁用install/export（低版本兼容，补充类型参数）
set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/dummy_install" CACHE PATH "Dummy install prefix" FORCE)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.11)
    set(CMAKE_EXPORT_NO_PACKAGE_REGISTRY ON CACHE BOOL "Disable package registry export" FORCE)
endif()

# 编译CCCoreLib（指定二进制目录，避免缓存冲突）
add_subdirectory(${CCCORELIB_ROOT} 
                 ${CMAKE_BINARY_DIR}/CCCoreLib_build  # 单独二进制目录
                 EXCLUDE_FROM_ALL)

# ========== 3. 全局头文件路径（aarch64兜底） ==========
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include
    ${CCCORELIB_ROOT}/include/CCCoreLib
    ${PCL_INCLUDE_DIRS}
)

# ========== 4. 编译ICP可执行文件（纯3.10.2语法） ==========
add_executable(cc_icp src/icp_cc.cpp)  # 简化目标名，避免OUTPUT_NAME兼容问题
set_target_properties(cc_icp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
)

# 强制依赖CCCoreLib（确保编译顺序）
add_dependencies(cc_icp CCCoreLib)

# ========== 5. 可执行文件编译配置（低版本兼容） ==========
# 替换高版本的target_compile_definitions，用add_definitions
add_definitions(
    -DCC_CORE_LIB_USES_FLOAT
    -DPCL_NO_PRECOMPILE
    -D__ARM_NEON__
)

# 编译选项（直接用target_compile_options，3.10.2支持）
target_compile_options(cc_icp PRIVATE
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wno-unused-variable
)

# ========== 6. 链接依赖（核心，纯3.10.2语法） ==========
target_link_libraries(cc_icp PRIVATE
    CCCoreLib
    ${PCL_LIBRARIES}
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
    pthread
    z
)

# ========== 7. 调试信息（低版本兼容） ==========
message(STATUS "===== CMake 3.10.2 + AArch64 Build Summary =====")
message(STATUS "CCCoreLib Root: ${CCCORELIB_ROOT}")
message(STATUS "Compile Options: ${CCCORELIB_COMPILE_OPTIONS}")
message(STATUS "PCL Libraries: ${PCL_LIBRARIES}")
message(STATUS "Executable: ${CMAKE_CURRENT_BINARY_DIR}/bin/cc_icp")
message(STATUS "CMake Version: ${CMAKE_VERSION} (fully compatible)")

# 验证CCCoreLib目标
if(TARGET CCCoreLib)
    message(STATUS "✅ CCCoreLib target is available (CMake 3.10.2)")
else()
    message(FATAL_ERROR "❌ CCCoreLib target not found!")
endif()