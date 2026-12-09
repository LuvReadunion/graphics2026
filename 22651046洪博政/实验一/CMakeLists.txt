cmake_minimum_required(VERSION 3.15)
project(OpenGL_HW1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(OpenGL_HW1
    src/main.cpp
    src/glad.c
)

target_include_directories(OpenGL_HW1 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/include
)

target_link_directories(OpenGL_HW1 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/lib
)

# Windows 下链接 GLFW 与系统自带的 OpenGL 库
if(MINGW)
    target_link_libraries(OpenGL_HW1 PRIVATE glfw3 opengl32 gdi32)
else()
    target_link_libraries(OpenGL_HW1 PRIVATE glfw3 opengl32)
endif()