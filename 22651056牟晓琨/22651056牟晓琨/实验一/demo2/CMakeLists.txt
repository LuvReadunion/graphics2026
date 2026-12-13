cmake_minimum_required(VERSION 3.10)
project(Advanced3D)

set(CMAKE_CXX_STANDARD 17)

# 查找 MSYS2 安装的库
find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)

add_executable(Advanced3D main.cpp)

target_link_libraries(Advanced3D 
    glfw 
    OpenGL::GL 
    GLEW::GLEW 
    glm::glm
)