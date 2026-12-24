cmake_minimum_required(VERSION 3.20)
project(sun_earth_moon LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# GLFW 解压目录：应同时包含 include/GLFW/glfw3.h 与 lib-mingw-w64/libglfw3.a
set(GLFW_ROOT "" CACHE PATH "Directory containing the GLFW headers and libraries")
find_path(GLFW_INCLUDE_DIR GLFW/glfw3.h HINTS "${GLFW_ROOT}/include" REQUIRED)
find_library(GLFW_LIBRARY glfw3 HINTS "${GLFW_ROOT}/lib-mingw-w64" REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(sun_earth_moon main.c)

target_include_directories(sun_earth_moon PRIVATE "${GLFW_INCLUDE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}")

if(MINGW)
    target_link_libraries(sun_earth_moon PRIVATE "${GLFW_LIBRARY}" OpenGL::GL gdi32)
else()
    target_link_libraries(sun_earth_moon PRIVATE "${GLFW_LIBRARY}" OpenGL::GL m)
endif()

# 构建后把 assets 复制到可执行文件旁，程序从 exe 同目录加载纹理与着色器
add_custom_command(TARGET sun_earth_moon POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:sun_earth_moon>/assets"
)
