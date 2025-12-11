# SPDX-License-Identifier: MIT
# Copyright © Andy Maloney <asmaloney@gmail.com>
# 适配 AArch64 (ARM64/ARMv8-A) Ubuntu 18.04 版本 (CMake 3.10+, GCC 7.5)
cmake_minimum_required( VERSION 3.10 )

project( CCCoreLib
	DESCRIPTION
		"Core CloudCompare data structures & algorithms for handling point clouds"
	LANGUAGES
		CXX
	VERSION
		1.0
)

# ====================== AArch64 (ARM64) 核心适配 ======================
# 1. 识别 AArch64 架构并设置编译选项
if (CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
    message(STATUS "Configuring for AArch64 (ARM64) platform: ${CMAKE_SYSTEM_PROCESSOR}")
    # AArch64 专属编译选项（ARMv8-A 指令集，NEON 内置无需显式指定）
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv8-a -mtune=cortex-a53 -fPIC")
    # 修复 GCC 7.5 兼容性警告
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-psabi -Wno-deprecated-declarations")
    # AArch64 无需浮点ABI设置（硬浮点默认开启）
endif()

# 2. 强制设置链接语言为 C++ (解决 ARM64 下链接语言识别失败)
set(CMAKE_LINKER_LANGUAGE CXX)

# 3. 确保导出头文件目录存在 (旧版 CMake 不会自动创建)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/exports)

# ====================== 原有选项适配 ======================
option( CCCORELIB_USE_CGAL
	"Compile CCCoreLib with CGAL (to enable Delaunay 2.5D triangulation with a GPL-compliant licence)"
	OFF
)
option( CCCORELIB_USE_TBB
	"Compile CCCoreLib with Intel Threading Building Blocks lib (enables some parallel processing )"
	OFF
)
option( CCCORELIB_USE_QT_CONCURRENT
	"Compile CCCoreLib with QtConcurrent (to enable parallel processing)"
	ON
)
option( CCCORELIB_SHARED
	"Compile CCCoreLib as a shared library"
	OFF
)
option( CCCORELIB_SCALAR_DOUBLE
	"Define ScalarType as double (instead of float)"
	OFF
)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ====================== 库编译配置 ======================
if ( CCCORELIB_SHARED )
	add_library( CCCoreLib SHARED )

	set_target_properties( CCCoreLib
		PROPERTIES
			CXX_VISIBILITY_PRESET hidden
			VISIBILITY_INLINES_HIDDEN 1
			# AArch64 共享库版本控制
			VERSION ${PROJECT_VERSION}
			SOVERSION ${PROJECT_VERSION_MAJOR}
	)
else()
	add_library( CCCoreLib STATIC )

	target_compile_definitions( CCCoreLib
		PRIVATE
			CC_CORE_LIB_STATIC_DEFINE
	)
endif()

set_target_properties( CCCoreLib
	PROPERTIES
		DEBUG_POSTFIX d
		# 强制指定链接语言 (AArch64 关键修复)
		LINKER_LANGUAGE CXX
		# 禁用 C++ 扩展，保证跨平台
		CXX_EXTENSIONS OFF
)

add_library( CCCoreLib::CCCoreLib ALIAS CCCoreLib )

# ====================== 导出头文件生成 ======================
include( GenerateExportHeader )

generate_export_header( CCCoreLib
	EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/exports/CCCoreLibExport.h
	EXPORT_MACRO_NAME CC_CORE_LIB_API
	# AArch64 静态库宏定义
	STATIC_DEFINE CC_CORE_LIB_STATIC_DEFINE
)

# 关键修复：移除头文件作为源文件的错误引用
install(
	FILES
		${CMAKE_CURRENT_BINARY_DIR}/exports/CCCoreLibExport.h
	DESTINATION
		include/CCCoreLib
)

target_include_directories( CCCoreLib
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/exports>
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
		$<INSTALL_INTERFACE:include/CCCoreLib>
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ====================== ccache 适配 ======================
find_program( CCACHE_PROGRAM ccache )
if ( CCACHE_PROGRAM )
	set_target_properties( CCCoreLib
		PROPERTIES
			CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}"
			C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}"
	)
endif()

# ====================== 源码与编译特性 ======================
add_subdirectory( include )
add_subdirectory( src )

# 校验源码是否加载成功
get_target_property( CCCoreLib_SOURCES CCCoreLib SOURCES )
if (NOT CCCoreLib_SOURCES)
    message(FATAL_ERROR "CCCoreLib 未加载到任何源文件！请检查 src/include 目录是否存在")
endif()

# AArch64 适配 C++14 (GCC 7.5 支持)
target_compile_features( CCCoreLib
	PRIVATE
		cxx_std_14
)

target_compile_definitions( CCCoreLib
	PRIVATE
		"$<$<CONFIG:DEBUG>:CC_DEBUG>"
		# AArch64 线程安全定义
		_REENTRANT
)

if ( CCCORELIB_SCALAR_DOUBLE )
	target_compile_definitions( CCCoreLib
		PUBLIC
			CC_CORE_LIB_USES_DOUBLE
	)
else()
	target_compile_definitions( CCCoreLib
		PUBLIC
			CC_CORE_LIB_USES_FLOAT
	)
endif()

# ====================== 第三方库适配 ======================
# Nanoflann (AArch64 兼容)
option(NANOFLANN_BUILD_BENCHMARKS "" OFF)
option(NANOFLANN_BUILD_EXAMPLES "" OFF)
option(NANOFLANN_BUILD_TESTS "" OFF)
add_subdirectory( extern/nanoflann EXCLUDE_FROM_ALL )
target_link_libraries( CCCoreLib PUBLIC nanoflann::nanoflann )

# Windows 选项跳过 (AArch64 无此需求)
if ( WIN32 )
	option( CCCORELIB_USE_VISUAL_LEAK_DETECTOR OFF )
	target_compile_definitions( CCCoreLib
		PRIVATE
			"$<$<CONFIG:RELEASE>:_SECURE_SCL=0>"
			_CRT_SECURE_NO_WARNINGS
			__STDC_LIMIT_MACROS
			NOMINMAX
	)
endif()

# TBB (AArch64 通常无预装，自动禁用)
if ( CCCORELIB_USE_TBB )
	find_package( TBB COMPONENTS tbb CONFIG )
	if ( TBB_FOUND )
		target_link_libraries( CCCoreLib PUBLIC TBB::tbb )
		target_compile_definitions( CCCoreLib PUBLIC CC_CORE_LIB_USES_TBB TBB_VERSION="${TBB_VERSION}" )
	else()
		message(WARNING "TBB not found on AArch64, disabling TBB support")
		set(CCCORELIB_USE_TBB OFF)
	endif()
endif()

# CGAL (可选，AArch64 需手动安装依赖)
if ( CCCORELIB_USE_CGAL )
	find_package( CGAL REQUIRED )
	if ( CCCORELIB_USE_TBB AND TBB_FOUND )
		target_compile_definitions( CCCoreLib PRIVATE CGAL_LINKED_WITH_TBB NOMINMAX )
	else()
		message( WARNING "CGAL cannot compile with TBB (TBB not found)" )
	endif()
	target_link_libraries( CCCoreLib PUBLIC CGAL::CGAL )
	target_compile_definitions( CCCoreLib PUBLIC CC_CORE_LIB_USES_CGAL_LIB )
endif()

# Qt Concurrent (AArch64 需安装 Qt5 64位库)
if ( CCCORELIB_USE_QT_CONCURRENT )
	find_package( Qt5 COMPONENTS Concurrent REQUIRED )
    set_target_properties( CCCoreLib PROPERTIES AUTOMOC OFF AUTORCC OFF AUTOUIC OFF )
	target_link_libraries( CCCoreLib PUBLIC Qt5::Concurrent )
	target_compile_definitions( CCCoreLib PUBLIC CC_CORE_LIB_USES_QT_CONCURRENT )
endif()

# ====================== 安装配置 ======================
install(
	TARGETS CCCoreLib
	EXPORT CCCoreLib-targets
	LIBRARY DESTINATION lib
	ARCHIVE DESTINATION lib
	RUNTIME DESTINATION bin
	INCLUDES DESTINATION include
)

install(
	EXPORT CCCoreLib-targets
	FILE CCCoreLibTargets.cmake
	NAMESPACE CCCoreLib::
	DESTINATION lib/cmake/CCCoreLib
)

# CMake 包配置
include( CMakePackageConfigHelpers )
configure_package_config_file(
	${CMAKE_CURRENT_LIST_DIR}/cmake/${PROJECT_NAME}Config.cmake.in
	${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
	INSTALL_DESTINATION lib/cmake/${PROJECT_NAME}
	NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

set(PACKAGE_VERSION ${PROJECT_VERSION})
write_basic_package_version_file(
	CCCoreLibConfigVersion.cmake
	VERSION ${PACKAGE_VERSION}
	COMPATIBILITY AnyNewerVersion
)

install(
	FILES
		"${CMAKE_CURRENT_BINARY_DIR}/CCCoreLibConfigVersion.cmake"
		"${CMAKE_CURRENT_BINARY_DIR}/CCCoreLibConfig.cmake"
	DESTINATION lib/cmake/CCCoreLib
)

export(
	TARGETS CCCoreLib
	NAMESPACE CCCoreLib::
	FILE CCCoreLibTargets.cmake
)