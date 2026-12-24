cmake_minimum_required(VERSION 3.16)

project(demo1, LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

add_executable(demo1 main.cpp)

target_link_libraries(demo1 PRIVATE
    OpenGL::GL
    glfw
)