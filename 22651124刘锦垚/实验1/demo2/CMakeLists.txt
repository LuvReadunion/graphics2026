cmake_minimum_required(VERSION 3.16)
project(demo2 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)

find_package(glfw3 3.3 QUIET)
if(NOT TARGET glfw)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW REQUIRED IMPORTED_TARGET glfw3)
endif()

add_executable(demo2 main.c)

if(TARGET glfw)
    target_link_libraries(demo2 PRIVATE glfw OpenGL::GL)
else()
    target_link_libraries(demo2 PRIVATE PkgConfig::GLFW OpenGL::GL)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(demo2 PRIVATE m)
endif()
