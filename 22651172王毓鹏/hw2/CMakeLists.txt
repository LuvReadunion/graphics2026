cmake_minimum_required(VERSION 3.10)
project(HW02 C)

set(CMAKE_C_STANDARD 11)

add_executable(hw02 WIN32 main.c)

if(WIN32)
    target_link_libraries(hw02 PRIVATE opengl32 glu32 gdi32 user32)
endif()
