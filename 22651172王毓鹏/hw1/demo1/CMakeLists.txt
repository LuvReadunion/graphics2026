cmake_minimum_required(VERSION 3.10)
project(hw1_demo1 C)

set(CMAKE_C_STANDARD 11)

add_executable(demo1 WIN32 main.c)

if(WIN32)
    target_link_libraries(demo1 PRIVATE opengl32 gdi32 user32)
endif()
