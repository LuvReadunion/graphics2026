cmake_minimum_required(VERSION 3.15)
project(OpenGL_HW2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(OpenGL_HW2
    src/main.cpp
    src/glad.c
)

target_include_directories(OpenGL_HW2 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/include
)

target_link_directories(OpenGL_HW2 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/lib
)

if(MSVC)
    target_compile_options(OpenGL_HW2 PRIVATE /utf-8)
endif()

# Windows 下链接 GLFW 与系统自带的 OpenGL 库
if(MINGW)
    target_link_libraries(OpenGL_HW2 PRIVATE glfw3 opengl32 gdi32)
else()
    target_link_libraries(OpenGL_HW2 PRIVATE glfw3 opengl32)
endif()
