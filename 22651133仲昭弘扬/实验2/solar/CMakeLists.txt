cmake_minimum_required(VERSION 3.20)
project(solar LANGUAGES C)

set(GLFW_ROOT "" CACHE PATH "GLFW directory")
find_path(GLFW_INCLUDE_DIR GLFW/glfw3.h HINTS "${GLFW_ROOT}/include" REQUIRED)
find_library(GLFW_LIBRARY glfw3 HINTS "${GLFW_ROOT}/lib-mingw-w64" REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(solar main.c)
target_include_directories(solar PRIVATE "${GLFW_INCLUDE_DIR}")
target_link_libraries(solar PRIVATE "${GLFW_LIBRARY}" OpenGL::GL OpenGL::GLU gdi32)
foreach(body sun earth moon bands jupiter)
    configure_file(textures/${body}.bmp textures/${body}.bmp COPYONLY)
endforeach()
