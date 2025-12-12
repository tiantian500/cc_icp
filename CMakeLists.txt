cmake_minimum_required(VERSION 3.10)
project(cc_icp)

# ========== 核心适配：ARM架构下兼容低版本CMake（移除CMP0079或降级处理） ==========
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.13)
    cmake_policy(SET CMP0079 NEW)  # 高版本CMake保留
    message(STATUS "✅ CMake 3.13+, enable CMP0079 policy")
else()
    message(STATUS "⚠️ CMake <3.13, skip CMP0079 (ARM compatible)")
endif()

# ========== 全局基础配置 ==========
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

# ========== 核心修复：ARM专属编译选项（适配ARMv7/ARMv8/AArch64） ==========
set(CCCORELIB_COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS "")

# ARM架构检测 & 编译优化（核心适配）
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm|aarch64|armv7|armv8|armhf|aarch64-linux-gnu")
    message(STATUS "===== Detected ARM Architecture: ${CMAKE_SYSTEM_PROCESSOR} =====")
    # ARM核心编译选项（硬浮点+NEON加速+架构优化）
    list(APPEND CCCORELIB_COMPILE_OPTIONS
        -march=native
        -mtune=native
        -mfloat-abi=hard          # ARM硬浮点ABI（必须）
        -mfpu=neon                # NEON指令集加速
        -ffast-math               # 浮点运算优化
        -funroll-loops            # 循环展开优化
        -fno-math-errno           # 禁用数学库错误处理（提速）
        -Wno-psabi                # 屏蔽ARM ABI警告
    )
    list(FILTER CCCORELIB_COMPILE_OPTIONS EXCLUDE REGEX "^$")
    set(ARM_EXTRA_LIBS m)  # ARM必须显式链接数学库
else()
    message(STATUS "===== Detected x86_64 Architecture =====")
endif()

# ========== 1. 导入自定义脚本（可选） ==========
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake)
else()
    message(WARNING "Install.cmake not found in cmake/ directory (optional)")
endif()

# ========== 2. 查找系统依赖（ARM适配版） ==========
# OpenMP（ARM可选，部分ARM编译器不支持）
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND CCCORELIB_COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
    set(OPENMP_LIBS OpenMP::OpenMP_CXX)
else()
    set(OPENMP_LIBS "")
    message(WARNING "⚠️ OpenMP not found on ARM, disable OpenMP optimization")
endif()

# PCL（ARM核心依赖，强制检查）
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

# ========== 4. 编译 CCCoreLib（ARM适配：禁用所有可选依赖） ==========
# 强制关闭 CCCoreLib 的 Qt/TBB/CGAL 依赖（ARM编译减负）
set(CCCORELIB_USE_QT_CONCURRENT OFF CACHE BOOL "Force disable QtConcurrent (ARM)" FORCE)
set(CCCORELIB_SHARED OFF CACHE BOOL "Force static library (ARM)" FORCE)
set(CCCORELIB_SCALAR_DOUBLE OFF CACHE BOOL "Force float scalar type (ARM)" FORCE)
set(CCCORELIB_USE_CGAL OFF CACHE BOOL "Force disable CGAL (ARM)" FORCE)
set(CCCORELIB_USE_TBB OFF CACHE BOOL "Force disable TBB (ARM)" FORCE)

# 关键：禁用 CCCoreLib 的 install/export（避免ARM编译冲突）
set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/dummy_install" CACHE PATH "" FORCE)
set(CMAKE_EXPORT_NO_PACKAGE_REGISTRY ON CACHE BOOL "" FORCE)

# 编译 CCCoreLib（保留 EXCLUDE_FROM_ALL，避免默认编译）
add_subdirectory(${CCCORELIB_ROOT} EXCLUDE_FROM_ALL)

# ========== 5. 修正 CCCoreLib 编译选项/链接库（ARM适配） ==========
if(TARGET CCCoreLib)
    # 直接修改 CCCoreLib 编译选项（兼容跨目录修改）
    target_compile_options(CCCoreLib PRIVATE
        ${CCCORELIB_COMPILE_OPTIONS}
        -Wall
        -Wextra
        -Wno-unused-parameter
        -Wno-sign-compare
        -Wno-maybe-uninitialized  # ARM编译器常见警告屏蔽
        $<$<CONFIG:RELEASE>:-O3>
        $<$<CONFIG:DEBUG>:-g -O0>
    )

    # 直接链接系统库（ARM必须链接数学库+线程库）
    target_link_libraries(CCCoreLib PRIVATE
        pthread
        ${OPENMP_LIBS}
        $<$<BOOL:${ARM_EXTRA_LIBS}>:${ARM_EXTRA_LIBS}>
        dl  # ARM额外系统库
    )
else()
    message(FATAL_ERROR "❌ CCCoreLib target not found!")
endif()

# ========== 6. 全局头文件路径 ==========
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include        # CCCoreLib 头文件
    ${CCCORELIB_ROOT}/include/CCCoreLib  # ARM兜底：直接指向核心头文件
    ${PCL_INCLUDE_DIRS}
)

# ========== 7. 编译 ICP 可执行文件（ARM命名适配） ==========
add_executable(cc_icp_exec src/icp_cc.cpp)
set_target_properties(cc_icp_exec PROPERTIES
    OUTPUT_NAME "cc_icp"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
    # ARM链接优化：解决动态库路径问题
    LINK_FLAGS "-Wl,-rpath-link,${PCL_LIBRARY_DIRS} -Wl,--no-as-needed"
)

# ========== 关键：显式建立依赖，强制编译 CCCoreLib ==========
add_dependencies(cc_icp_exec CCCoreLib)

# ========== 8. 可执行文件配置（ARM专属） ==========
target_compile_definitions(cc_icp_exec PRIVATE
    CC_CORE_LIB_USES_FLOAT
    PCL_NO_PRECOMPILE          # ARM PCL编译优化
    __ARM_NEON__               # 显式声明NEON支持
)

target_compile_options(cc_icp_exec PRIVATE
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wno-unused-variable
    -Wno-unused-function
    -Wno-register              # ARM GCC旧版本警告屏蔽
)

# ========== 9. 链接依赖（ARM核心适配） ==========
target_link_libraries(cc_icp_exec PRIVATE
    CCCoreLib                  # 直接链接静态库（ARM推荐）
    ${PCL_LIBRARIES}
    pthread
    z
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
    dl                         # ARM动态链接库
    rt                         # ARM实时库
)

# ========== 10. 调试信息（ARM增强版） ==========
message(STATUS "===== ARM Build Configuration Summary =====")
message(STATUS "CCCoreLib Root: ${CCCORELIB_ROOT}")
message(STATUS "CCCoreLib Compile Options: ${CCCORELIB_COMPILE_OPTIONS}")
message(STATUS "PCL Libraries: ${PCL_LIBRARIES}")
message(STATUS "Executable Output: ${CMAKE_CURRENT_BINARY_DIR}/bin/cc_icp")
message(STATUS "Target Architecture: ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "ARM Extra Libs: ${ARM_EXTRA_LIBS}")
message(STATUS "CMake Version: ${CMAKE_VERSION}")

# 验证 CCCoreLib 目标是否存在
if(TARGET CCCoreLib)
    message(STATUS "✅ CCCoreLib target is available (ARM compatible)")
else()
    message(FATAL_ERROR "❌ CCCoreLib target not found!")
endif()