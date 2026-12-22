cmake_minimum_required(VERSION 3.20)
project(SunEarthMoon LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)

add_executable(solar main.cpp)
target_link_libraries(solar PRIVATE OpenGL::GL glfw GLEW::GLEW)
if(MSVC)
    target_compile_options(solar PRIVATE /utf-8)
endif()

# 着色器或贴图修改后，即使没改 main.cpp 也会更新。
add_custom_target(copy_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:solar>/assets"
    VERBATIM)
add_dependencies(solar copy_assets)
