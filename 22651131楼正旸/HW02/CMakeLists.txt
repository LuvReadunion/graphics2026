cmake_minimum_required(VERSION 3.16)
project(OrbitLab LANGUAGES CXX)

if(NOT APPLE)
    message(FATAL_ERROR "本工程使用 macOS 的 simd、ImageIO 和 CoreText，请在 macOS 上编译。")
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 3.2 REQUIRED)

add_executable(OrbitLab src/main.cpp src/graphics.cpp src/hud.cpp)
target_compile_features(OrbitLab PRIVATE cxx_std_17)
target_compile_options(OrbitLab PRIVATE -Wall -Wextra)
# 从源码目录加载资源，允许在任意目录启动生成的程序。
target_compile_definitions(OrbitLab PRIVATE
    GL_SILENCE_DEPRECATION GLFW_INCLUDE_GLCOREARB
    RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
target_link_libraries(OrbitLab PRIVATE
    OpenGL::GL glfw
    "-framework CoreText" "-framework CoreGraphics"
    "-framework ImageIO"  "-framework CoreFoundation"
)
