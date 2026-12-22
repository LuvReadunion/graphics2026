cmake_minimum_required(VERSION 3.20)

project(Project01 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# GLFW 配置
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

# 使用本地 GLFW
add_subdirectory(third_party/glfw)

# 使用本地 GLAD 2
add_library(glad STATIC
    external/glad/src/gl.c
)

target_include_directories(glad PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include
)

# 查找 macOS OpenGL
find_package(OpenGL REQUIRED)

# 创建 OpenGL 可执行程序
add_executable(Project01
    src/main.cpp
)

# 链接图形库
target_link_libraries(Project01 PRIVATE
    glfw
    glad
    OpenGL::GL
)

# 将 Shader 文件复制到构建目录
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
