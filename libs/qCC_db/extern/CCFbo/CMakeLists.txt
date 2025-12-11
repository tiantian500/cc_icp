# qcc_db/extern/CCFbo/CMakeLists.txt
cmake_minimum_required(VERSION 3.10)
project(CC_FBO_LIB)

# 继承上层的 Qt5 配置（无需重复 find_package）
if(NOT Qt5_FOUND)
    find_package(Qt5 REQUIRED COMPONENTS Core OpenGL OpenGLExtensions)
endif()

# 构建 CCFbo 动态库（保持 CC 原生）
add_library(${PROJECT_NAME} SHARED)
add_subdirectory(include)
add_subdirectory(src)

# 头文件路径：设为 PUBLIC，让 qcc_db 继承
target_include_directories(${PROJECT_NAME}
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 链接 Qt5（设为 PUBLIC，传递给 qcc_db）
target_link_libraries(${PROJECT_NAME}
    PUBLIC
    Qt5::Core
    # Qt5::Gui
    Qt5::OpenGL
    Qt5::OpenGLExtensions
)

# 编译属性（复刻 CC）
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    DEBUG_POSTFIX "d"
)