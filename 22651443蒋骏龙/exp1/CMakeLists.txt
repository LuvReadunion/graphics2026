cmake_minimum_required(VERSION 3.16)

project(test_square LANGUAGES C)

set(CMAKE_C_STANDARD 11)

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

add_executable(test_square main.c)

target_link_libraries(test_square PRIVATE glfw OpenGL::GL)