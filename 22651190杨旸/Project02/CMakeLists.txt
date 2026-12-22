
cmake_minimum_required(VERSION 3.20)

project(Project02 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# GLFW
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/glfw)

# GLAD
add_library(glad STATIC
        external/glad/src/gl.c
)

target_include_directories(glad PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include
)

# GLM
add_library(glm INTERFACE)

target_include_directories(glm INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm
)

# OpenGL
find_package(OpenGL REQUIRED)

# Main program
add_executable(Project02
        src/main.cpp
        src/sphere.cpp
        src/texture.cpp
        src/label.cpp
        src/orbit.cpp
        src/starfield.cpp
        src/halo.cpp
        src/selection.cpp
        src/hud.cpp
)

target_include_directories(Project02 PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
)

target_link_libraries(Project02 PRIVATE
        glfw
        glad
        glm
        OpenGL::GL
)

# Resources
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/textures"
        DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
