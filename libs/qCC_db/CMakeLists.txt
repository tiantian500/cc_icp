project( QCC_DB_LIB )

add_library( ${PROJECT_NAME} SHARED )
set(CMAKE_AUTOMOC ON)

add_subdirectory( include )
add_subdirectory( src )

add_subdirectory( extern/CCCoreLib EXCLUDE_FROM_ALL )
# add_subdirectory( extern/CCFbo EXCLUDE_FROM_ALL )

find_package( Qt5
    COMPONENTS
        Core
        Gui
        OpenGL
        OpenGLExtensions
    REQUIRED
)
target_link_libraries( ${PROJECT_NAME}
    CCCoreLib
    # CC_FBO_LIB
)

target_compile_definitions( ${PROJECT_NAME} PRIVATE QCC_DB_LIBRARY_BUILD QT_NO_KEYWORDS )

target_link_libraries( ${PROJECT_NAME}
    Qt5::Core
	Qt5::OpenGL
	Qt5::OpenGLExtensions
    Qt5::Gui
)

set_target_properties( ${PROJECT_NAME} PROPERTIES
	CXX_VISIBILITY_PRESET hidden
)
include( cmake/Install.cmake )
InstallSharedLibrary( TARGET CCCoreLib )
InstallSharedLibrary( TARGET ${PROJECT_NAME} )

include( cmake/InstallCGALDependencies.cmake )

