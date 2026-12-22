cmake_minimum_required(VERSION 3.16)

project(color_tetrahedron LANGUAGES C)

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)

add_executable(color_tetrahedron main.c)
target_compile_features(color_tetrahedron PRIVATE c_std_11)
target_link_libraries(color_tetrahedron PRIVATE glfw OpenGL::GL)

if(UNIX)
    target_link_libraries(color_tetrahedron PRIVATE m)
endif()
