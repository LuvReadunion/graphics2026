cmake_minimum_required(VERSION 3.10)
project(hw1_demo2 C)

set(CMAKE_C_STANDARD 11)

add_executable(demo2 WIN32 main.c)

if(WIN32)
    target_link_libraries(demo2 PRIVATE opengl32 glu32 gdi32 user32)
endif()
