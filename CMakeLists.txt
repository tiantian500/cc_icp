cmake_minimum_required(VERSION 3.10)
project(cc_icp VERSION 1.0 LANGUAGES CXX)

# 策略配置：允许跨目录目标修改（CMake 3.13+ 完全支持，3.10 部分支持）
cmake_policy(SET CMP0079 NEW)

# 全局编译配置
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/" ${CMAKE_MODULE_PATH})

# 默认构建类型为Release（支持用户通过-D覆盖）
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# 架构相关编译选项
set(CCCORELIB_COMPILE_OPTIONS "")
set(ARM_EXTRA_LIBS "")

if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm|aarch64|armv7|armv8|armhf")
    message(STATUS "Detected ARM Architecture: ${CMAKE_SYSTEM_PROCESSOR}")
    list(APPEND CCCORELIB_COMPILE_OPTIONS
        -march=native
        -mtune=native
        -mfloat-abi=hard
    )
    # aarch64架构不适用-mfpu=neon
    if(NOT CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
        list(APPEND CCCORELIB_COMPILE_OPTIONS -mfpu=neon)
    endif()
    set(ARM_EXTRA_LIBS m)  # 链接数学库
else()
    message(STATUS "Detected x86_64 Architecture")
endif()

# 过滤空选项
list(FILTER CCCORELIB_COMPILE_OPTIONS EXCLUDE REGEX "^$")

# 导入自定义安装脚本（可选）
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake)
else()
    message(WARNING "Optional install script not found: cmake/Install.cmake")
endif()

# 查找系统依赖
## OpenMP
find_package(OpenMP)
if(OpenMP_FOUND)
    list(APPEND CCCORELIB_COMPILE_OPTIONS ${OpenMP_CXX_FLAGS})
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

# 配置CCCoreLib
set(CCCORELIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/CCCoreLib")
if(NOT EXISTS ${CCCORELIB_ROOT})
    message(FATAL_ERROR "CCCoreLib source not found at: ${CCCORELIB_ROOT}")
endif()
if(NOT EXISTS ${CCCORELIB_ROOT}/CMakeLists.txt)
    message(FATAL_ERROR "CCCoreLib CMakeLists.txt missing at: ${CCCORELIB_ROOT}")
endif()

# 配置CCCoreLib编译选项（通过缓存变量传递给子目录）
set(CCCORELIB_USE_QT_CONCURRENT ON CACHE BOOL "Use QtConcurrent for parallelism" FORCE)
set(CCCORELIB_SHARED OFF CACHE BOOL "Build as static library" FORCE)
set(CCCORELIB_SCALAR_DOUBLE OFF CACHE BOOL "Use float for ScalarType" FORCE)
set(CCCORELIB_USE_CGAL OFF CACHE BOOL "Disable CGAL dependency" FORCE)
set(CCCORELIB_USE_TBB OFF CACHE BOOL "Disable TBB dependency" FORCE)

# 关键：通过缓存变量传递额外编译选项和链接库给CCCoreLib
set(CCCORELIB_EXTRA_COMPILE_OPTIONS
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wextra
    -Wno-unused-parameter
    -Wno-sign-compare
    $<$<CONFIG:RELEASE>:-O3>
    $<$<CONFIG:DEBUG>:-g -O0>
    CACHE INTERNAL "Extra compile options for CCCoreLib"
)
set(CCCORELIB_EXTRA_LIBS
    pthread
    ${OPENMP_LIBS}
    $<$<BOOL:${ARM_EXTRA_LIBS}>:${ARM_EXTRA_LIBS}>
    CACHE INTERNAL "Extra libraries for CCCoreLib"
)

# 禁用CCCoreLib的安装和导出（避免冲突）
set(_OLD_INSTALL_PREFIX ${CMAKE_INSTALL_PREFIX})
set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/cccorelib_dummy_install" CACHE PATH "" FORCE)
set(CMAKE_EXPORT_NO_PACKAGE_REGISTRY ON CACHE BOOL "" FORCE)

# 添加CCCoreLib子目录（不纳入默认构建目标）
add_subdirectory(${CCCORELIB_ROOT} ${CMAKE_CURRENT_BINARY_DIR}/libs/CCCoreLib EXCLUDE_FROM_ALL)

# 恢复安装前缀
set(CMAKE_INSTALL_PREFIX ${_OLD_INSTALL_PREFIX} CACHE PATH "" FORCE)

# 全局头文件路径
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CCCORELIB_ROOT}/include
    ${CCCORELIB_ROOT}/extern  # 外部依赖头文件（如nanoflann）
    ${PCL_INCLUDE_DIRS}
)

# 编译ICP可执行文件
add_executable(cc_icp_exec
    src/icp_cc.cpp
    # 在这里添加其他源文件（如果有）
    # src/xxx.cpp
)

# 可执行文件属性
set_target_properties(cc_icp_exec PROPERTIES
    OUTPUT_NAME "cc_icp"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
    DEBUG_POSTFIX "_d"
)

# 确保CCCoreLib先于可执行文件编译
add_dependencies(cc_icp_exec CCCoreLib)

# 可执行文件编译配置
target_compile_definitions(cc_icp_exec PRIVATE
    CC_CORE_LIB_USES_FLOAT
    PCL_NO_PRECOMPILE
)

target_compile_options(cc_icp_exec PRIVATE
    ${CCCORELIB_COMPILE_OPTIONS}
    -Wall
    -Wno-unused-variable
)

# 链接依赖库
target_link_libraries(cc_icp_exec PRIVATE
    CCCoreLib
    ${PCL_LIBRARIES}
    pthread
    z
    ${ARM_EXTRA_LIBS}
    ${OPENMP_LIBS}
)

# 安装配置（可选）
install(TARGETS cc_icp_exec
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# 构建信息汇总
message(STATUS "\n===== Build Configuration Summary =====")
message(STATUS "Project: ${PROJECT_NAME} v${PROJECT_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Architecture: ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "CCCoreLib Path: ${CCCORELIB_ROOT}")
message(STATUS "Compile Options: ${CCCORELIB_COMPILE_OPTIONS}")
message(STATUS "Output Executable: ${CMAKE_CURRENT_BINARY_DIR}/bin/$<IF:$<CONFIG:DEBUG>,cc_icp_d,cc_icp>")
message(STATUS "=======================================\n")

# 验证关键目标
if(NOT TARGET CCCoreLib)
    message(FATAL_ERROR "CCCoreLib target not created - build cannot proceed")
endif()