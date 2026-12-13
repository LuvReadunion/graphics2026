cmake_minimum_required(VERSION 3.10)
project(Advanced3D_Ex2)

set(CMAKE_CXX_STANDARD 17)

find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)

add_executable(Advanced3D_Ex2 main.cpp)

target_link_libraries(Advanced3D_Ex2 
    glfw 
    OpenGL::GL 
    GLEW::GLEW 
    glm::glm
)