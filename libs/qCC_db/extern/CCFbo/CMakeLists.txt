cmake_minimum_required(VERSION 3.10)
project(CC_FBO_LIB)

# ====================== AArch64 (ARM64) 核心适配 ======================
# 1. 识别 AArch64 架构并设置编译选项
if (CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
    message(STATUS "Configuring CC_FBO_LIB for AArch64 (ARM64) platform")
    # AArch64 专属编译选项（ARMv8-A 指令集，OpenGL 兼容）
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv8-a -mtune=cortex-a53 -fPIC")
    # 修复 GCC 7.5 兼容性警告（ARM64 架构相关）
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-psabi -Wno-deprecated-declarations")
    # ARM64 OpenGL 适配（禁用无效指令集，适配 Mali/Adreno GPU）
    add_definitions(-DGL_GLEXT_PROTOTYPES -DNDEBUG)
endif()

# 2. 强制设置链接语言为 C++（解决 ARM64 下链接语言识别失败）
set(CMAKE_LINKER_LANGUAGE CXX)

# ====================== Qt5 配置适配 ======================
# 继承上层的 Qt5 配置（无需重复 find_package）
if(NOT Qt5_FOUND)
    # AArch64 下强制查找 64 位 Qt5 库
    find_package(Qt5 REQUIRED COMPONENTS 
        Core 
        OpenGL 
        OpenGLExtensions
        Gui  # 补充 Gui 模块（FBO 依赖 Qt5::Gui，原注释掉易导致链接失败）
    )
endif()

# ====================== 库编译配置 ======================
# 构建 CCFbo 动态库（保持 CC 原生）
add_library(${PROJECT_NAME} SHARED)

# 加载源码（确保 src/include 目录有有效代码）
add_subdirectory(include)
add_subdirectory(src)

# 校验源码是否加载成功（ARM64 防呆，避免空库编译）
get_target_property(CC_FBO_LIB_SOURCES ${PROJECT_NAME} SOURCES)
if (NOT CC_FBO_LIB_SOURCES)
    message(FATAL_ERROR "CC_FBO_LIB 未加载到任何源文件！请检查 src/include 目录是否存在")
endif()

# 头文件路径：设为 PUBLIC，让 qcc_db 继承
target_include_directories(${PROJECT_NAME}
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    # AArch64 下补充 OpenGL 头文件路径（适配系统差异）
    $ENV{QT_DIR}/include/QtOpenGL
    /usr/include/GLES2
    /usr/include/EGL
)

# ====================== 链接配置（ARM64 关键适配） ======================
# 链接 Qt5（设为 PUBLIC，传递给 qcc_db）
target_link_libraries(${PROJECT_NAME}
    PUBLIC
    Qt5::Core
    Qt5::Gui          # 恢复 Gui 模块（FBO 依赖 QOpenGLFunctions，必须链接）
    Qt5::OpenGL
    Qt5::OpenGLExtensions
    # AArch64 下补充 OpenGL/EGL 系统库（适配 Mali/Adreno GPU）
    GL
    EGL
    GLESv2
    pthread
    dl
)

# ====================== 编译属性（复刻 CC + ARM64 适配） ======================
set_target_properties(${PROJECT_NAME} PROPERTIES
    # 基础属性
    CXX_VISIBILITY_PRESET hidden
    DEBUG_POSTFIX "d"
    # ARM64 关键修复
    LINKER_LANGUAGE CXX                # 强制指定链接语言
    CXX_EXTENSIONS OFF                 # 禁用 C++ 扩展，保证跨平台
    POSITION_INDEPENDENT_CODE ON       # 启用 PIC（ARM64 共享库必需）
    # ARM64 共享库版本控制
    VERSION 1.0
    SOVERSION 1
    # Qt 相关属性（禁用自动 moc/rcc/uic，避免 ARM64 路径问题）
    AUTOMOC OFF
    AUTORCC OFF
    AUTOUIC OFF
)

# ====================== 编译特性（适配 AArch64 C++14） ======================
# 适配 Ubuntu 18.04 GCC 7.5 的 C++14 支持
target_compile_features(${PROJECT_NAME}
    PRIVATE
    cxx_std_14
)

# ARM64 下修复 Qt 符号可见性
target_compile_definitions(${PROJECT_NAME}
    PRIVATE
    QT_NO_VERSION_TAGGING
    QT_OPENGL_ES_2
    # 调试用（可选）
    $<$<CONFIG:DEBUG>:CC_FBO_DEBUG>
)