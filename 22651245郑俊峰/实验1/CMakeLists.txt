cmake_minimum_required(VERSION 3.20)
project(GraphicsLab1 LANGUAGES C)

if(NOT WIN32)
    message(FATAL_ERROR "This project uses Win32 and WGL. Build on Windows.")
endif()

add_library(lab_window STATIC window.c)
target_compile_features(lab_window PUBLIC c_std_11)
target_compile_definitions(lab_window PUBLIC UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(lab_window PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(lab_window PUBLIC opengl32 gdi32 user32)

add_executable(demo1 demo1/main.c)
add_executable(demo2 demo2/main.c)
target_link_libraries(demo1 PRIVATE lab_window)
target_link_libraries(demo2 PRIVATE lab_window)

if(MSVC)
    foreach(target IN ITEMS lab_window demo1 demo2)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    endforeach()
endif()
