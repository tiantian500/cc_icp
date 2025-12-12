cmake_minimum_required(VERSION 3.13)  # 强制要求3.13+（CMP0079最低支持版本）
project(cc_icp)

# ========== 核心：强制开启 CMP0079 策略（跨目录修改目标必需） ==========
cmake_policy(SET CMP0079 NEW)
message(STATUS "✅ CMP0079 policy enabled (required for cross-target modification)")

# ========== 全局基础配置 ==========
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

# ========== 核心：ARM架构专属编译优化（强制适配） ==========
set(CCCORELIB_COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS "")

# 精准检测ARM架构（覆盖ARMv7/ARMv8/AArch64/armhf）
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm|aarch64|armv7|armv8|armhf|aarch64-linux-gnu|arm-linux-gnueabihf")
    message(STATUS "===== Detected ARM Architecture: ${CMAKE_SYSTEM_PROCESSOR} =====")
    # ARM核心编译选项（硬浮点+NEON+架构优化，跨目录修改时传递给CCCoreLib）
    list(APPEND CCCORELIB_COMPILE_OPTIONS
        -march=native
        -mtune=native
        -mfloat-abi=hard          # ARM硬浮点ABI（必须，否则浮点性能极差）
        -mfpu=neon-vfpv4          # 兼容ARMv7/ARMv8的NEON指令集
        -ffast-math               # 浮点运算优化
        -funroll-loops            # 循环展开优化
        -fno-math-errno           # 禁用数学库错误处理（提速）
        -Wno-psabi                # 屏蔽ARM ABI兼容性警告
        -Wno-maybe-uninitialized  # ARM编译器常见警告屏蔽
        -Wno-unused-but-set-variable
    )
    list(FILTER CCCORELIB_COMPILE_OPTIONS EXCLUDE REGEX "^$")
    set(ARM_EXTRA_LIBS m dl rt)  # ARM必须链接的系统库（数学/动态链接/实时库）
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
# OpenMP（ARM可选，兼容跨目录传递）
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND CCCORELIB_COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
    set(OPENMP_LIBS OpenMP::OpenMP_CXX)
    message(STATUS "✅ OpenMP enabled for ARM")
else()
    set(OPENMP_LIBS "")
    message(WARNING "⚠️ OpenMP not found on ARM, disable OpenMP optimization")
endif()

# PCL（ARM核心依赖，强制检查）
find_package(PCL REQUIRED COMPONENTS io common visualization)
include_directories(${PCL_INCLUDE_DIRS})
link_directories(${PCL_LIBRARY_DIRS})
add_definitions(${PCL_DEFINITIONS})
message(STATUS "✅ PCL found for ARM: ${PCL_VERSION}")

# ========== 3. 配置 CCCoreLib 路径（跨目录修改基础） ==========
set(CCCORELIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/CCCoreLib")

if(NOT EXISTS ${CCCORELIB_ROOT})
    message(FATAL_ERROR "CCCoreLib path not found! Path: ${CCCORELIB_ROOT}")
endif()
if(NOT EXISTS ${CCCORELIB_ROOT}/CMakeLists.txt)
    message(FATAL_ERROR "CCCoreLib CMakeLists.txt not found! Path: ${CCCORELIB_ROOT}/CMakeLists.txt")
endif()

# ========== 4. 编译 CCCoreLib（跨目录修改前置配置） ==========
# 强制关闭CCCoreLib可选依赖（ARM编译减负，避免跨目录冲突）
set(CCCORELIB_USE_QT_CONCURRENT OFF CACHE BOOL "Force disable QtConcurrent (ARM)" FORCE)
set(CCCORELIB_SHARED OFF CACHE BOOL "Force static library (ARM)" FORCE)
set(CCCORELIB_SCALAR_DOUBLE OFF CACHE BOOL "Force float scalar type (ARM)" FORCE)
set(CCCORELIB_USE_CGAL OFF CACHE BOOL "Force disable CGAL (ARM)" FORCE)
set(CCCORELIB_USE_TBB OFF CACHE BOOL "Force disable TBB (ARM)" FORCE)

# 禁用CCCoreLib的install/export（避免跨目录导出集冲突）
set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/dummy_install" CACHE PATH "" FORCE)
set(CMAKE_EXPORT_NO_PACKAGE_REGISTRY ON CACHE BOOL "" FORCE)

# 编译CCCoreLib（EXCLUDE_FROM_ALL，仅按需编译）
add_subdirectory(${CCCORELIB_ROOT} EXCLUDE_FROM_ALL)

# ========== 5. 跨目录修改CCCoreLib（核心：CMP0079生效点） ==========
if(TARGET CCCoreLib)
    message(STATUS "✅ CCCoreLib target found, apply cross-target modification (ARM)")
    
    # 跨目录修改CCCoreLib编译选项（ARM专属）
    target_compile_options(CCCoreLib PRIVATE
        ${CCCORELIB_COMPILE_OPTIONS}
        -Wall
        -Wextra
        -Wno-unused-parameter
        -Wno-sign-compare
        $<$<CONFIG:RELEASE>:-O3>
        $<$<CONFIG:DEBUG>:-g -O0>
    )

    # 跨目录链接ARM系统库（核心：CMP0079允许此操作）
    target_link_libraries(CCCoreLib PRIVATE
        pthread
        ${OPENMP_LIBS}
        ${ARM_EXTRA_LIBS}  # ARM数学库/动态库/实时库
    )
else()
    message(FATAL_ERROR "❌ CCCoreLib target not found! CMP0079 is useless")
endif()

# ========== 6. 全局头文件路径（ARM兜底） ==========
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include
    ${CCCORELIB_ROOT}/include/CCCoreLib  # ARM直接指向核心头文件
    ${PCL_INCLUDE_DIRS}
)

# ========== 7. 编译ICP可执行文件（ARM命名+路径优化） ==========
add_executable(cc_icp_exec src/icp_cc.cpp)
set_target_properties(cc_icp_exec PROPERTIES
    OUTPUT_NAME "cc_icp"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
    # ARM链接优化：解决跨目录库路径问题
    LINK_FLAGS "-Wl,-rpath-link,${PCL_LIBRARY_DIRS} -Wl,--no-as-needed"
)

# ========== 8. 强制依赖CCCoreLib（确保跨目录编译顺序） ==========
add_dependencies(cc_icp_exec CCCoreLib)

# ========== 9. 可执行文件配置（ARM专属） ==========
target_compile_definitions(cc_icp_exec PRIVATE
    CC_CORE_LIB_USES_FLOAT
    PCL_NO_PRECOMPILE          # ARM PCL编译优化
    __ARM_NEON__               # 显式声明NEON支持
)

target_compile_options(cc_icp_exec PRIVATE
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wno-unused-variable
)

# ========== 10. 链接依赖（跨目录链接CCCoreLib） ==========
target_link_libraries(cc_icp_exec PRIVATE
    CCCoreLib                  # 跨目录链接（CMP0079允许）
    ${PCL_LIBRARIES}
    pthread
    z
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
)

# ========== 11. 调试信息（ARM增强版） ==========
message(STATUS "===== ARM + CMP0079 Build Configuration Summary =====")
message(STATUS "CCCoreLib Root: ${CCCORELIB_ROOT}")
message(STATUS "CCCoreLib Compile Options: ${CCCORELIB_COMPILE_OPTIONS}")
message(STATUS "PCL Libraries: ${PCL_LIBRARIES}")
message(STATUS "Executable Output: ${CMAKE_CURRENT_BINARY_DIR}/bin/cc_icp")
message(STATUS "Target Architecture: ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "CMake Version: ${CMAKE_VERSION} (CMP0079 supported: YES)")
message(STATUS "ARM Extra Libs: ${ARM_EXTRA_LIBS}")

# 最终验证：CMP0079是否真正生效
get_target_property(CCCoreLib_COMPILE_OPTIONS CCCoreLib COMPILE_OPTIONS)
message(STATUS "✅ CCCoreLib cross-target compile options applied: ${CCCoreLib_COMPILE_OPTIONS}")