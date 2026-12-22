cmake_minimum_required(VERSION 3.16)
project(Graphics2026HW01 LANGUAGES C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

add_executable(hello_window hello_window.c)
add_executable(square square.c)
add_executable(gyroscope gyroscope.c)

foreach(demo hello_window square gyroscope)
    target_link_libraries(${demo} PRIVATE glfw OpenGL::GL)
endforeach()
if(UNIX)
    target_link_libraries(gyroscope PRIVATE m)
endif()
