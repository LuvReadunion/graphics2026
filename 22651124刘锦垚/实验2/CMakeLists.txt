cmake_minimum_required(VERSION 3.16)
project(solar_system C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)

find_package(glfw3 3.3 QUIET)
if(NOT TARGET glfw)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW REQUIRED IMPORTED_TARGET glfw3)
endif()

add_executable(solar_system main.c)

if(TARGET glfw)
    target_link_libraries(solar_system PRIVATE glfw OpenGL::GL)
else()
    target_link_libraries(solar_system PRIVATE PkgConfig::GLFW OpenGL::GL)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(solar_system PRIVATE m)
endif()
