cmake_minimum_required(VERSION 3.16)
project(solar_lab2 LANGUAGES CXX)
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
add_executable(solar_lab2 main.cpp)
target_compile_features(solar_lab2 PRIVATE cxx_std_17)
set_target_properties(solar_lab2 PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(solar_lab2 PRIVATE glfw OpenGL::GL)
target_compile_definitions(solar_lab2 PRIVATE SOLAR_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(solar_lab2 PRIVATE /W4 /utf-8)
else()
    target_compile_options(solar_lab2 PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_custom_target(solar_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "${CMAKE_CURRENT_BINARY_DIR}/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/textures" "${CMAKE_CURRENT_BINARY_DIR}/textures")

add_dependencies(solar_lab2 solar_assets)
