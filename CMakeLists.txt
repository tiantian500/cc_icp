cmake_minimum_required(VERSION 3.10)
project(cc_icp)  # 工程名可统一为 cc_icp

# ========== 全局基础配置 ==========
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)
set( CMAKE_AUTOMOC ON )
set(CMAKE_POSITION_INDEPENDENT_CODE ON)  # 动态库编译必需
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

# ========== 1. 导入自定义脚本（如 Install.cmake） ==========
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Install.cmake)

# ========== 2. 统一查找 Qt5 依赖（所有模块共享） ==========
# set(Qt5_DIR "/usr/lib/x86_64-linux-gnu/cmake/Qt5")  # 替换为你的 Qt5 实际路径
find_package(Qt5 REQUIRED COMPONENTS 
  Core 
  Widgets 
  Concurrent 
  OpenGL 
  OpenGLExtensions
)

# ========== 3. 查找其他系统依赖 ==========
find_package(OpenMP REQUIRED)
find_package(PCL REQUIRED COMPONENTS io common visualization)

# ========== 4. 编译 qCC_db 模块（核心：路径改为 libs/qCC_db） ==========
# EXCLUDE_FROM_ALL：仅在根工程编译时编译 qCC_db，不生成独立安装目标
add_subdirectory(libs/qCC_db EXCLUDE_FROM_ALL)

# ========== 5. 全局头文件路径（适配新路径） ==========
include_directories(
  # qCC_db 头文件（新路径）
  ${CMAKE_CURRENT_SOURCE_DIR}/libs/qCC_db/include
  ${CMAKE_CURRENT_SOURCE_DIR}/libs/qCC_db/extern/CCCoreLib/include
  ${CMAKE_CURRENT_SOURCE_DIR}/libs/qCC_db/extern/CCFbo/include
  # Qt5 头文件
  ${Qt5Core_INCLUDE_DIRS}
  ${Qt5Gui_INCLUDE_DIRS}
  ${Qt5OpenGL_INCLUDE_DIRS}
  # PCL 头文件
  ${PCL_INCLUDE_DIRS}
  # 主程序源码头文件
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ========== 6. 编译 cc_icp 可执行文件 ==========
add_executable(cc_icp src/icp_cc.cpp)  # 可执行文件名统一为 cc_icp

# ========== 7. 编译宏（与 qCC_db 保持一致） ==========
target_compile_definitions(cc_icp PRIVATE
  CC_CORE_LIB_USES_FLOAT  # 匹配 CCCoreLib 浮点类型
  QT_NO_KEYWORDS          # 避免 Qt 关键字冲突
  PCL_NO_PRECOMPILE       # PCL 兼容宏（可选）
)

# ========== 8. 链接依赖（核心：直接链接 qCC_db 目标） ==========
target_link_libraries(cc_icp PRIVATE
  # 编译好的 qCC_db 目标（CMake 自动识别）
  QCC_DB_LIB
  # 手动补充系统依赖
  OpenMP::OpenMP_CXX
  ${PCL_LIBRARIES}
  pthread
  z
)

# ========== 9. 运行时配置（适配 qCC_db 新编译路径） ==========
set_target_properties(cc_icp PROPERTIES
  # 运行时查找 qCC_db 等库的路径（新路径：build/libs/qCC_db）
  INSTALL_RPATH "${CMAKE_CURRENT_BINARY_DIR}/libs/qCC_db:${PCL_LIBRARY_DIRS}"
  BUILD_WITH_INSTALL_RPATH ON
  # 可执行文件输出路径（可选，默认在 build 根目录）
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
)

# ========== 可选：安装配置（如需） ==========
# InstallSharedLibrary(TARGET QCC_DB_LIB)
# InstallSharedLibrary(TARGET cc_icp)