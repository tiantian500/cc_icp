# SPDX-License-Identifier: MIT
# Copyright © Andy Maloney <asmaloney@gmail.com>

cmake_minimum_required( VERSION 3.10 )

project( CCCoreLib
	DESCRIPTION
		"Core CloudCompare data structures & algorithms for handling point clouds"
	LANGUAGES
		CXX
	VERSION
		1.0
)

# ========== 修复1：关闭Qt依赖（避免编译失败） + 改为静态库（简化导出逻辑） ==========
option( CCCORELIB_USE_CGAL OFF )
option( CCCORELIB_USE_TBB OFF )
option( CCCORELIB_USE_QT_CONCURRENT OFF )  # 关键：关闭Qt，aarch64大概率无Qt5
option( CCCORELIB_SHARED OFF )  # 关键：改为静态库，无需导出头文件编译
option( CCCORELIB_SCALAR_DOUBLE OFF )

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ========== 修复2：强制指定全局链接语言（最优先） ==========
set(CMAKE_LINKER_LANGUAGE CXX)

# Add the library (shared or static)
if ( CCCORELIB_SHARED )
	add_library( CCCoreLib SHARED )

	set_target_properties( CCCoreLib
		PROPERTIES
			CXX_VISIBILITY_PRESET hidden
			VISIBILITY_INLINES_HIDDEN 1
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
		LINKER_LANGUAGE CXX  # 修复3：库级别强制指定链接语言
)

add_library( CCCoreLib::CCCoreLib ALIAS CCCoreLib )

# Generate the export header file
include( GenerateExportHeader )

# ========== 修复4：提前创建导出目录（确保文件能生成） ==========
set(CCCORELIB_EXPORT_DIR "${CMAKE_CURRENT_BINARY_DIR}/exports")
file(MAKE_DIRECTORY ${CCCORELIB_EXPORT_DIR})

generate_export_header( CCCoreLib
	EXPORT_FILE_NAME ${CCCORELIB_EXPORT_DIR}/CCCoreLibExport.h
	EXPORT_MACRO_NAME CC_CORE_LIB_API
)

# ========== 修复5：删除头文件从target_sources（核心！） ==========
# 注释这几行：.h文件无需加入编译源码列表
# target_sources( CCCoreLib
# 	PRIVATE
# 		${CCCORELIB_EXPORT_DIR}/CCCoreLibExport.h
# )

install(
	FILES
		${CCCORELIB_EXPORT_DIR}/CCCoreLibExport.h
	DESTINATION
		include/CCCoreLib
)

# ========== 修复6：替换生成器表达式为绝对路径（CMake 3.10.2兼容） ==========
target_include_directories( CCCoreLib
	PUBLIC
		${CCCORELIB_EXPORT_DIR}  # 关键：直接用绝对路径，替代$<BUILD_INTERFACE:>
		$<INSTALL_INTERFACE:include/CCCoreLib>
)

# ccache（保留）
find_program( CCACHE_PROGRAM ccache )
if ( CCACHE_PROGRAM )
	set_target_properties( CCCoreLib
		PROPERTIES
			CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}"
			C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}"
	)
endif()

# Main sources and includes（保留，src目录含实际.cpp源码）
add_subdirectory( include )
add_subdirectory( src )

# Compiler & definitions（保留）
target_compile_features( CCCoreLib
	PRIVATE
		cxx_std_14
)
set_target_properties( CCCoreLib PROPERTIES CXX_EXTENSIONS OFF )
target_compile_definitions( CCCoreLib PRIVATE "$<$<CONFIG:DEBUG>:CC_DEBUG>" )

if ( CCCORELIB_SCALAR_DOUBLE )
	target_compile_definitions( CCCoreLib PUBLIC CC_CORE_LIB_USES_DOUBLE )
else()
	target_compile_definitions( CCCoreLib PUBLIC CC_CORE_LIB_USES_FLOAT )
endif()

# Nanoflann（保留）
option(NANOFLANN_BUILD_BENCHMARKS "" OFF)
option(NANOFLANN_BUILD_EXAMPLES "" OFF)
option(NANOFLANN_BUILD_TESTS "" OFF)
add_subdirectory( extern/nanoflann EXCLUDE_FROM_ALL )
target_link_libraries( CCCoreLib PUBLIC nanoflann::nanoflann )

# Windows-specific flags（保留）
if ( WIN32 )
	option( CCCORELIB_USE_VISUAL_LEAK_DETECTOR OFF )
	if ( CCCORELIB_USE_VISUAL_LEAK_DETECTOR )
		target_compile_definitions( CCCoreLib PRIVATE CC_CORE_LIB_USES_VLD )
	endif()
	target_compile_definitions( CCCoreLib PRIVATE "$<$<CONFIG:RELEASE>:_SECURE_SCL=0>" )
	target_compile_definitions( CCCoreLib PRIVATE _CRT_SECURE_NO_WARNINGS __STDC_LIMIT_MACROS NOMINMAX )
endif()

# TBB/CGAL（保留，已关闭）
if ( CCCORELIB_USE_TBB )
	find_package( TBB COMPONENTS tbb CONFIG )
	if ( TBB_FOUND )
		if ( ${TBB_VERSION} VERSION_GREATER 2021.0.0 )
			target_link_libraries( CCCoreLib PUBLIC TBB::tbb )
		else()
			target_link_libraries( CCCoreLib PUBLIC ${TBB_IMPORTED_TARGETS} )
		endif()
		target_compile_definitions( CCCoreLib PUBLIC CC_CORE_LIB_USES_TBB TBB_VERSION="${TBB_VERSION}" )
	endif()
endif()
if ( CCCORELIB_USE_CGAL )
	find_package( CGAL REQUIRED )
	if( WIN32 )
		set (GMP_LIBRARIES ${GMP_LIBRARIES} PARENT_SCOPE) 
		set (MPFR_LIBRARIES ${MPFR_LIBRARIES} PARENT_SCOPE) 
	endif()
	if ( CCCORELIB_USE_TBB AND TBB_FOUND )
		target_compile_definitions( CCCoreLib PRIVATE CGAL_LINKED_WITH_TBB NOMINMAX )
	else()
		message( WARNING "CGAL cannot compile with TBB (TBB not found)" )
	endif()
	target_link_libraries( CCCoreLib PUBLIC CGAL::CGAL )
	target_compile_definitions( CCCoreLib PUBLIC CC_CORE_LIB_USES_CGAL_LIB )
endif()

# QT（已关闭，无需修改）
if ( CCCORELIB_USE_QT_CONCURRENT )
	find_package( Qt5 COMPONENTS Concurrent REQUIRED )
	set_target_properties( CCCoreLib PROPERTIES AUTOMOC OFF AUTORCC OFF AUTOUIC OFF )
	target_link_libraries( CCCoreLib PUBLIC Qt5::Concurrent )
	target_compile_definitions( CCCoreLib PUBLIC CC_CORE_LIB_USES_QT_CONCURRENT )
endif()

# Install（保留）
install(
	TARGETS CCCoreLib EXPORT CCCoreLib-targets
	LIBRARY DESTINATION lib ARCHIVE DESTINATION lib
	INCLUDES DESTINATION include
)
install(
	EXPORT CCCoreLib-targets FILE CCCoreLibTargets.cmake
	NAMESPACE CCCoreLib:: DESTINATION lib/cmake/CCCoreLib
)

# ========== 修复7：替换未定义的PACKAGE_VERSION为PROJECT_VERSION ==========
include( CMakePackageConfigHelpers )
configure_package_config_file(${CMAKE_CURRENT_LIST_DIR}/cmake/${PROJECT_NAME}Config.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
  INSTALL_DESTINATION lib/cmake/${PROJECT_NAME}
  NO_CHECK_REQUIRED_COMPONENTS_MACRO
)
write_basic_package_version_file( CCCoreLibConfigVersion.cmake
	VERSION ${PROJECT_VERSION}  # 关键：替换PACKAGE_VERSION为PROJECT_VERSION
	COMPATIBILITY AnyNewerVersion
)
install(
	FILES "${CMAKE_CURRENT_BINARY_DIR}/CCCoreLibConfigVersion.cmake"
		  "${CMAKE_CURRENT_BINARY_DIR}/CCCoreLibConfig.cmake"
	DESTINATION lib/cmake/CCCoreLib
)

# Export（保留）
export(
	TARGETS CCCoreLib NAMESPACE CCCoreLib::
	FILE CCCoreLibTargets.cmake
)