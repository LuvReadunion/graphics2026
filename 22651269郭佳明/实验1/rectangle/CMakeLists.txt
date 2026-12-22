cmake_minimum_required(VERSION 3.20)
project(rectangle LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# GLFW 解压目录：应同时包含 include/GLFW/glfw3.h 与 lib-mingw-w64/libglfw3.a
set(GLFW_ROOT "" CACHE PATH "Directory containing the GLFW headers and libraries")
find_path(GLFW_INCLUDE_DIR GLFW/glfw3.h HINTS "${GLFW_ROOT}/include" REQUIRED)
find_library(GLFW_LIBRARY glfw3 HINTS "${GLFW_ROOT}/lib-mingw-w64" REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(rectangle main.c)
target_include_directories(rectangle PRIVATE "${GLFW_INCLUDE_DIR}")

if(MINGW)
    target_link_libraries(rectangle PRIVATE "${GLFW_LIBRARY}" OpenGL::GL gdi32)
else()
    target_link_libraries(rectangle PRIVATE "${GLFW_LIBRARY}" OpenGL::GL)
endif()