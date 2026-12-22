cmake_minimum_required(VERSION 3.16)
project(opengl_lab1 LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

add_executable(opengl_lab1 main.cpp)
target_compile_features(opengl_lab1 PRIVATE cxx_std_11)
set_target_properties(opengl_lab1 PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(opengl_lab1 PRIVATE glfw OpenGL::GL)

if(MSVC)
    target_compile_options(opengl_lab1 PRIVATE /W4 /utf-8)
else()
    target_compile_options(opengl_lab1 PRIVATE -Wall -Wextra -Wpedantic)
endif()
