cmake_minimum_required(VERSION 3.16)
project(demo2 LANGUAGES C)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(demo2 main.c)
set_target_properties(demo2 PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
target_compile_options(demo2 PRIVATE -Wall -Wextra)
target_link_libraries(demo2 PRIVATE OpenGL::GL GLUT::GLUT)
