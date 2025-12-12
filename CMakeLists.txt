cmake_minimum_required(VERSION 3.10)  # 匹配aarch64的CMake 3.10.2
project(cc_icp)

# ========== 全局基础配置（移除CMP0079，兼容CMake 3.10.2） ==========
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

# ========== aarch64 专属编译优化（核心适配） ==========
set(CCCORELIB_COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS "")

# 精准匹配aarch64架构（ARMv8/AArch64）
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|armv8|armv8-a")
    message(STATUS "===== Detected AArch64 Architecture =====")
    # aarch64编译选项（无硬浮点/软浮点区分，直接启用ASIMD/NEON）
    list(APPEND CCCORELIB_COMPILE_OPTIONS
        -march=armv8-a               # 适配aarch64核心架构
        -mtune=cortex-a53            # 通用aarch64调优（可改为cortex-a72/ampere等）
        -ffast-math                  # 浮点优化
        -funroll-loops               # 循环展开
        -fno-math-errno              # 提速
        -Wno-psabi                   # 屏蔽ABI警告
        -Wno-unused-parameter        # 屏蔽无关警告
    )
    list(FILTER CCCORELIB_COMPILE_OPTIONS EXCLUDE REGEX "^$")
    set(ARM_EXTRA_LIBS m dl rt)  # aarch64必需系统库（数学/动态链接/实时库）
else()
    message(STATUS "===== Detected x86_64 Architecture =====")
endif()

# ========== 1. 查找系统依赖（aarch64适配） ==========
# OpenMP（aarch64可选）
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND CCCORELIB_COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
    set(OPENMP_LIBS OpenMP::OpenMP_CXX)
else()
    set(OPENMP_LIBS "")
    message(WARNING "⚠️ OpenMP not found on aarch64, disable optimization")
endif()

# PCL（aarch64核心依赖）
find_package(PCL REQUIRED COMPONENTS io common visualization)
include_directories(${PCL_INCLUDE_DIRS})
link_directories(${PCL_LIBRARY_DIRS})
add_definitions(${PCL_DEFINITIONS})

# ========== 2. 配置CCCoreLib（绕过CMP0079的跨目录修改方案） ==========
set(CCCORELIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/CCCoreLib")

if(NOT EXISTS ${CCCORELIB_ROOT})
    message(FATAL_ERROR "CCCoreLib path not found! Path: ${CCCORELIB_ROOT}")
endif()

# 关键：通过CACHE变量向CCCoreLib子目录传递编译选项（替代CMP0079）
set(CCCORELIB_COMPILE_OPTIONS ${CCCORELIB_COMPILE_OPTIONS} CACHE STRING "aarch64 compile options" FORCE)
set(CCCORELIB_LINK_LIBS "${ARM_EXTRA_LIBS};${OPENMP_LIBS};pthread" CACHE STRING "aarch64 link libs" FORCE)

# 强制关闭CCCoreLib可选依赖（aarch64编译减负）
set(CCCORELIB_USE_QT_CONCURRENT OFF CACHE BOOL FORCE)
set(CCCORELIB_SHARED OFF CACHE BOOL FORCE)
set(CCCORELIB_SCALAR_DOUBLE OFF CACHE BOOL FORCE)
set(CCCORELIB_USE_CGAL OFF CACHE BOOL FORCE)
set(CCCORELIB_USE_TBB OFF CACHE BOOL FORCE)

# 禁用install/export（避免冲突）
set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/dummy_install" CACHE PATH "" FORCE)

# 编译CCCoreLib（EXCLUDE_FROM_ALL）
add_subdirectory(${CCCORELIB_ROOT} EXCLUDE_FROM_ALL)

# ========== 3. 全局头文件路径（aarch64兜底） ==========
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include
    ${CCCORELIB_ROOT}/include/CCCoreLib
    ${PCL_INCLUDE_DIRS}
)

# ========== 4. 编译ICP可执行文件（aarch64适配） ==========
add_executable(cc_icp_exec src/icp_cc.cpp)
set_target_properties(cc_icp_exec PROPERTIES
    OUTPUT_NAME "cc_icp"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
    # aarch64链接优化
    LINK_FLAGS "-Wl,-rpath-link,${PCL_LIBRARY_DIRS} -Wl,--no-as-needed"
)

# 强制依赖CCCoreLib（确保编译顺序）
add_dependencies(cc_icp_exec CCCoreLib)

# ========== 5. 可执行文件配置（aarch64专属） ==========
target_compile_definitions(cc_icp_exec PRIVATE
    CC_CORE_LIB_USES_FLOAT
    PCL_NO_PRECOMPILE
    __ARM_NEON__               # aarch64 ASIMD（NEON）支持
)

target_compile_options(cc_icp_exec PRIVATE
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wno-unused-variable
)

# ========== 6. 链接依赖（核心：直接链接CCCoreLib + aarch64系统库） ==========
target_link_libraries(cc_icp_exec PRIVATE
    CCCoreLib
    ${PCL_LIBRARIES}
    pthread
    z
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
)

# ========== 7. 调试信息（aarch64增强） ==========
message(STATUS "===== AArch64 + CMake 3.10.2 Build Summary =====")
message(STATUS "CCCoreLib Root: ${CCCORELIB_ROOT}")
message(STATUS "AArch64 Compile Options: ${CCCORELIB_COMPILE_OPTIONS}")
message(STATUS "AArch64 Extra Libs: ${ARM_EXTRA_LIBS}")
message(STATUS "PCL Libraries: ${PCL_LIBRARIES}")
message(STATUS "CMake Version: ${CMAKE_VERSION} (compatible with aarch64)")
message(STATUS "Target Architecture: ${CMAKE_SYSTEM_PROCESSOR}")

# 验证CCCoreLib是否编译成功
if(TARGET CCCoreLib)
    message(STATUS "✅ CCCoreLib target is available (aarch64 compatible)")
else()
    message(FATAL_ERROR "❌ CCCoreLib target not found!")
endif()