cmake_minimum_required(VERSION 3.10)
project(cc_icp)

# ========== 核心修复：开启 CMP0079 策略（允许跨目录修改目标） ==========
cmake_policy(SET CMP0079 NEW)

# ========== 全局基础配置 ==========
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

# ========== 核心修复：安全的编译选项管理（避免空参数） ==========
set(CCCORELIB_COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS "")

# x86_64 无需 ARM 编译选项，直接跳过
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm|aarch64|armv7|armv8|armhf")
    message(STATUS "===== Detected ARM Architecture: ${CMAKE_SYSTEM_PROCESSOR} =====")
    list(APPEND CCCORELIB_COMPILE_OPTIONS
        -march=native
        -mtune=native
        -mfloat-abi=hard
        -mfpu=neon
    )
    list(FILTER CCCORELIB_COMPILE_OPTIONS EXCLUDE REGEX "^$")
    set(ARM_EXTRA_LIBS m)
else()
    message(STATUS "===== Detected x86_64 Architecture =====")
endif()

# ========== 1. 导入自定义脚本（可选） ==========
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake)
else()
    message(WARNING "Install.cmake not found in cmake/ directory (optional)")
endif()

# ========== 2. 查找系统依赖 ==========
# OpenMP（可选）
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND CCCORELIB_COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
    set(OPENMP_LIBS OpenMP::OpenMP_CXX)
else()
    set(OPENMP_LIBS "")
endif()

# PCL（核心依赖）
find_package(PCL REQUIRED COMPONENTS io common visualization)
include_directories(${PCL_INCLUDE_DIRS})
link_directories(${PCL_LIBRARY_DIRS})
add_definitions(${PCL_DEFINITIONS})

# ========== 3. 配置 CCCoreLib 路径（关键：cc_icp/libs/CCCoreLib） ==========
set(CCCORELIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/CCCoreLib")

if(NOT EXISTS ${CCCORELIB_ROOT})
    message(FATAL_ERROR "CCCoreLib path not found! Path: ${CCCORELIB_ROOT}")
endif()
if(NOT EXISTS ${CCCORELIB_ROOT}/CMakeLists.txt)
    message(FATAL_ERROR "CCCoreLib CMakeLists.txt not found! Path: ${CCCORELIB_ROOT}/CMakeLists.txt")
endif()

# ========== 4. 编译 CCCoreLib（核心：禁用子模块的 install/export） ==========
# 强制关闭 CCCoreLib 的 Qt/TBB/CGAL 依赖（避免冲突）
set(CCCORELIB_USE_QT_CONCURRENT ON CACHE BOOL "Force disable QtConcurrent" FORCE)
set(CCCORELIB_SHARED OFF CACHE BOOL "Force static library" FORCE)
set(CCCORELIB_SCALAR_DOUBLE OFF CACHE BOOL "Force float scalar type" FORCE)
set(CCCORELIB_USE_CGAL OFF CACHE BOOL "Force disable CGAL" FORCE)
set(CCCORELIB_USE_TBB OFF CACHE BOOL "Force disable TBB" FORCE)

# 关键：禁用 CCCoreLib 的 install/export（避免导出集冲突）
set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/dummy_install" CACHE PATH "" FORCE)
set(CMAKE_EXPORT_NO_PACKAGE_REGISTRY ON CACHE BOOL "" FORCE)

# 编译 CCCoreLib（保留 EXCLUDE_FROM_ALL，避免默认编译）
add_subdirectory(${CCCORELIB_ROOT} EXCLUDE_FROM_ALL)

# ========== 5. 修正 CCCoreLib 编译选项/链接库（不引入新目标） ==========
# 直接修改 CCCoreLib 编译选项（跨目录，已开启 CMP0079）
target_compile_options(CCCoreLib PRIVATE
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wextra
    -Wno-unused-parameter
    -Wno-sign-compare
    $<$<CONFIG:RELEASE>:-O3>
    $<$<CONFIG:DEBUG>:-g -O0>
)

# 直接链接系统库（仅添加到编译阶段，不参与导出）
target_link_libraries(CCCoreLib PRIVATE
    pthread
    ${OPENMP_LIBS}
    $<$<BOOL:${ARM_EXTRA_LIBS}>:${ARM_EXTRA_LIBS}>
)

# ========== 6. 全局头文件路径 ==========
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include  # CCCoreLib 头文件
    ${PCL_INCLUDE_DIRS}
)

# ========== 7. 编译 ICP 可执行文件 ==========
add_executable(cc_icp_exec src/icp_cc.cpp)
set_target_properties(cc_icp_exec PROPERTIES
    OUTPUT_NAME "cc_icp"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
)

# ========== 关键：显式建立依赖，强制编译 CCCoreLib ==========
add_dependencies(cc_icp_exec CCCoreLib)

# ========== 8. 可执行文件配置 ==========
target_compile_definitions(cc_icp_exec PRIVATE
    CC_CORE_LIB_USES_FLOAT
    PCL_NO_PRECOMPILE
)

target_compile_options(cc_icp_exec PRIVATE
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wno-unused-variable
)

# ========== 9. 链接依赖（核心） ==========
target_link_libraries(cc_icp_exec PRIVATE
    CCCoreLib  # 直接链接，不用 ALIAS 避免导出问题
    ${PCL_LIBRARIES}
    pthread
    z
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
)

# ========== 10. 调试信息 ==========
message(STATUS "===== Build Configuration Summary =====")
message(STATUS "CCCoreLib Root: ${CCCORELIB_ROOT}")
message(STATUS "CCCoreLib Compile Options: ${CCCORELIB_COMPILE_OPTIONS}")
message(STATUS "PCL Libraries: ${PCL_LIBRARIES}")
message(STATUS "Executable Output: ${CMAKE_CURRENT_BINARY_DIR}/bin/cc_icp")
message(STATUS "Target Architecture: ${CMAKE_SYSTEM_PROCESSOR}")

# 验证 CCCoreLib 目标是否存在
if(TARGET CCCoreLib)
    message(STATUS "✅ CCCoreLib target is available")
else()
    message(FATAL_ERROR "❌ CCCoreLib target not found!")
endif()