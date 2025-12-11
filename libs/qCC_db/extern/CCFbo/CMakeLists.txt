cmake_minimum_required(VERSION 3.10)
project(CC_FBO_LIB)

# ====================== AArch64 核心配置 ======================
if (CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
    message(STATUS "Configuring CC_FBO_LIB for AArch64 (ARM64) platform")
    # AArch64 编译选项
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv8-a -mtune=cortex-a53 -fPIC")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-psabi -Wno-deprecated-declarations")
    # 强制启用 OpenGL ES 2.0（关键）
    set(QT_OPENGL_ES_2 ON CACHE BOOL "Force Qt to use OpenGL ES 2.0")
    add_definitions(
        -DQT_OPENGL_ES_2          # 禁用 QOpenGLFunctions_2_1，启用 ES 2.0
        -DGL_ES_VERSION_2_0       # 声明 GLES 2.0 版本
        -DQT_NO_OPENGL_ES_1       # 禁用 ES 1.0，避免冲突
        # FBO 扩展宏定义（解决 EXT/ARB 宏冲突）
        -DGL_FRAMEBUFFER=GL_FRAMEBUFFER_ARB
        -DGL_COLOR_ATTACHMENT0=GL_COLOR_ATTACHMENT0_ARB
        -DGL_DEPTH_ATTACHMENT=GL_DEPTH_ATTACHMENT_ARB
        -DGL_FRAMEBUFFER_EXT=GL_FRAMEBUFFER_ARB
        -DGL_COLOR_ATTACHMENT0_EXT=GL_COLOR_ATTACHMENT0_ARB
        -DGL_DEPTH_ATTACHMENT_EXT=GL_DEPTH_ATTACHMENT_ARB
        # 屏蔽 GLES3 头文件，避免类型冲突
        -DGL31_H
        -DGL3_H
        -DGL_GLEXT_PROTOTYPES
    )
endif()

# 强制指定 Qt5 路径（避免 CMake 找错）
set(CMAKE_PREFIX_PATH "/usr/lib/qt5" ${CMAKE_PREFIX_PATH})
set(CMAKE_LINKER_LANGUAGE CXX)

# ====================== Qt5 配置 ======================
if(NOT Qt5_FOUND)
    find_package(Qt5 REQUIRED COMPONENTS 
        Core 
        Gui         # FBO 必需依赖
        OpenGL 
        OpenGLExtensions
    )
endif()

# ====================== 库编译（核心：先创建目标，再配置属性） ======================
# 1. 先创建库目标（必须在 target_include_directories 之前）
add_library(${PROJECT_NAME} SHARED)

# 2. 手动指定源码文件（解决 add_subdirectory 未找到源码的问题）
# 替换为你的实际源码路径（确认 src/include 下有对应文件）
target_sources(${PROJECT_NAME}
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ccFrameBufferObject.cpp
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ccFrameBufferObject.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/CCFbo.h
)

# 3. 配置头文件路径（现在目标已创建，可正常配置）
target_include_directories(${PROJECT_NAME}
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    /usr/include/GLES2          # 优先 GLES2
    /usr/include/EGL
    /usr/lib/qt5/include/QtOpenGL
    # 屏蔽 GLES3 路径
    -isystem /usr/include/GLES3
)

# 4. 链接依赖（AArch64 GLES 系统库）

target_link_libraries(${PROJECT_NAME}
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::OpenGL
    Qt5::OpenGLExtensions
    # AArch64 必需的库
    GLESv2
    EGL
    pthread
    dl  # 新增：加载动态库函数（dlsym/dlopen）
)

# 5. 目标属性配置
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    DEBUG_POSTFIX "d"
    LINKER_LANGUAGE CXX
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
    VERSION 1.0
    SOVERSION 1
    AUTOMOC OFF
    AUTORCC OFF
    AUTOUIC OFF
)

# 6. 编译特性
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_14)

# 7. 校验源码（可选，用于调试）
get_target_property(CC_FBO_LIB_SOURCES ${PROJECT_NAME} SOURCES)
if (NOT CC_FBO_LIB_SOURCES)
    message(FATAL_ERROR "CC_FBO_LIB 无源码文件！请检查以下路径是否存在：
    - ${CMAKE_CURRENT_SOURCE_DIR}/src/ccFrameBufferObject.cpp
    - ${CMAKE_CURRENT_SOURCE_DIR}/include/ccFrameBufferObject.h")
endif()