cmake_minimum_required(VERSION 3.16)
project(demo1 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)

find_package(glfw3 3.3 QUIET)
if(NOT TARGET glfw)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW REQUIRED IMPORTED_TARGET glfw3)
endif()

add_executable(hello_window hello_window.c)
add_executable(square square.c)

if(TARGET glfw)
    target_link_libraries(hello_window PRIVATE glfw OpenGL::GL)
    target_link_libraries(square PRIVATE glfw OpenGL::GL)
else()
    target_link_libraries(hello_window PRIVATE PkgConfig::GLFW OpenGL::GL)
    target_link_libraries(square PRIVATE PkgConfig::GLFW OpenGL::GL)
endif()
