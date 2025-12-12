cmake_minimum_required(VERSION 3.10)
project(cc_icp)

# ========== 全局基础配置 ==========
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

# ========== aarch64 专属编译优化 ==========
set(CCCORELIB_COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS m dl rt)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|armv8|armv8-a")
    message(STATUS "===== Detected AArch64 Architecture =====")
    set(CCCORELIB_COMPILE_OPTIONS
        -march=armv8-a
        -mtune=cortex-a53
        -ffast-math
        -funroll-loops
        -fno-math-errno
        -Wno-psabi
        -Wno-unused-parameter
        -Wno-sign-compare
        -O3
    )
else()
    message(STATUS "===== Detected x86_64 Architecture =====")
    set(CCCORELIB_COMPILE_OPTIONS -O3)
endif()

# ========== 1. 导入自定义脚本（可选） ==========
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake)
else()
    message(WARNING "Install.cmake not found in cmake/ directory (optional)")
endif()

# ========== 查找系统依赖 ==========
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND CCCORELIB_COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
    set(OPENMP_LIBS ${OpenMP_CXX_LIBRARIES})
else()
    set(OPENMP_LIBS "")
endif()

# PCL（核心依赖）
find_package(PCL REQUIRED COMPONENTS io common visualization)
include_directories(${PCL_INCLUDE_DIRS})
link_directories(${PCL_LIBRARY_DIRS})
add_definitions(${PCL_DEFINITIONS})

# ========== 配置CCCoreLib（核心修复：调整代码顺序） ==========
set(CCCORELIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/CCCoreLib")

# 路径校验
if(NOT EXISTS ${CCCORELIB_ROOT})
    message(FATAL_ERROR "CCCoreLib path not found! Path: ${CCCORELIB_ROOT}")
endif()
if(NOT EXISTS ${CCCORELIB_ROOT}/CMakeLists.txt)
    message(FATAL_ERROR "CCCoreLib CMakeLists.txt not found!")
endif()

# ========== 恢复：创建导出目录 ==========
set(CCCORELIB_EXPORT_DIR "${CMAKE_BINARY_DIR}/CCCoreLib_build/exports")
file(MAKE_DIRECTORY ${CCCORELIB_EXPORT_DIR})
message(STATUS "✅ CCCoreLib export dir created: ${CCCORELIB_EXPORT_DIR}")

# ========== 恢复：指定CCCoreLib二进制目录 ==========


# ========== 步骤2：先通过add_subdirectory创建CCCoreLib目标 ==========
# 修复CACHE语法（CMake 3.10.2兼容）
set(CCCORELIB_USE_QT_CONCURRENT OFF CACHE BOOL "Disable QtConcurrent for aarch64" FORCE)
set(CCCORELIB_SHARED OFF CACHE BOOL "Build CCCoreLib as static library" FORCE)
set(CCCORELIB_SCALAR_DOUBLE OFF CACHE BOOL "Use float scalar type for aarch64" FORCE)
set(CCCORELIB_USE_CGAL OFF CACHE BOOL "Disable CGAL for aarch64" FORCE)
set(CCCORELIB_USE_TBB OFF CACHE BOOL "Disable TBB for aarch64" FORCE)

set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/dummy_install" CACHE PATH "Dummy install prefix" FORCE)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.11)
    set(CMAKE_EXPORT_NO_PACKAGE_REGISTRY ON CACHE BOOL "Disable package registry export" FORCE)
endif()

# # 编译CCCoreLib（先创建目标）
# add_subdirectory(${CCCORELIB_ROOT} 
#                 #  ${CMAKE_BINARY_DIR}/CCCoreLib_build 
#                  EXCLUDE_FROM_ALL)

# # ========== 步骤3：目标创建后，再修改其属性（核心修复） ==========
# 找到修改 CCCoreLib 属性的代码块，添加 INCLUDE_DIRECTORIES：
if(TARGET CCCoreLib)
    # 强制指定链接语言为C++ + 补充包含路径
    set_target_properties(CCCoreLib PROPERTIES
        LINKER_LANGUAGE CXX
        COMPILE_OPTIONS "${CCCORELIB_COMPILE_OPTIONS}"
        INCLUDE_DIRECTORIES "${CCCORELIB_EXPORT_DIR};${CCCORELIB_ROOT}/include;${CCCORELIB_ROOT}/include/CCCoreLib"  # 关键：添加导出目录到包含路径
    )
    message(STATUS "✅ CCCoreLib target found, set linker language to CXX and include dirs")
else()
    message(FATAL_ERROR "❌ CCCoreLib target not created by add_subdirectory!")
endif()

# # ========== 全局头文件路径 ==========
# include_directories(
#     ${CMAKE_CURRENT_SOURCE_DIR}/src
#     ${CCCORELIB_ROOT}/include
#     ${CCCORELIB_ROOT}/include/CCCoreLib
#     ${CCCORELIB_EXPORT_DIR}  # 添加导出目录到包含路径
#     ${PCL_INCLUDE_DIRS}
# )

add_subdirectory(${CCCORELIB_ROOT} 
                 ${CMAKE_BINARY_DIR}/CCCoreLib_build  # 恢复二进制目录
                 EXCLUDE_FROM_ALL)

# ========== 保留：导出目录加入包含路径 ==========
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include
    ${CCCORELIB_ROOT}/include/CCCoreLib
    ${CCCORELIB_EXPORT_DIR}  # 保留此行
    ${PCL_INCLUDE_DIRS}
)

# ========== 编译ICP可执行文件 ==========
add_executable(cc_icp src/icp_cc.cpp)
set_target_properties(cc_icp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
)

# 强制依赖CCCoreLib（确保编译顺序）
add_dependencies(cc_icp CCCoreLib)

# ========== 编译配置 ==========
add_definitions(
    -DCC_CORE_LIB_USES_FLOAT
    -DPCL_NO_PRECOMPILE
    -D__ARM_NEON__
)

target_compile_options(cc_icp PRIVATE
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wno-unused-variable
)

# ========== 链接依赖 ==========
target_link_libraries(cc_icp PRIVATE
    CCCoreLib
    ${PCL_LIBRARIES}
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
    pthread
    z
)

# ========== 调试信息 ==========
message(STATUS "===== CMake 3.10.2 + AArch64 Build Summary =====")
message(STATUS "CCCoreLib Root: ${CCCORELIB_ROOT}")
message(STATUS "Compile Options: ${CCCORELIB_COMPILE_OPTIONS}")
message(STATUS "PCL Libraries: ${PCL_LIBRARIES}")
message(STATUS "Executable: ${CMAKE_CURRENT_BINARY_DIR}/bin/cc_icp")
message(STATUS "CMake Version: ${CMAKE_VERSION}")

if(TARGET CCCoreLib)
    message(STATUS "✅ CCCoreLib target is available (final check)")
else()
    message(FATAL_ERROR "❌ CCCoreLib target not found!")
endif()