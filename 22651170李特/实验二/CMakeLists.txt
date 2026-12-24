cmake_minimum_required(VERSION 3.16)
project(GraphicsLab2 LANGUAGES CXX)

set(GLFW_ROOT "" CACHE PATH "Optional path to the GLFW MinGW binary package")
find_package(OpenGL REQUIRED)

if(GLFW_ROOT AND WIN32 AND MINGW)
    find_path(GLFW_HEADERS GLFW/glfw3.h HINTS "${GLFW_ROOT}/include"
              NO_DEFAULT_PATH)
    find_file(GLFW_ARCHIVE libglfw3.a
              HINTS "${GLFW_ROOT}/lib" "${GLFW_ROOT}/lib-mingw-w64"
              NO_DEFAULT_PATH)
    if(NOT GLFW_HEADERS OR NOT GLFW_ARCHIVE)
        message(FATAL_ERROR "GLFW_ROOT must point to an extracted GLFW MinGW package.")
    endif()
    add_library(glfw STATIC IMPORTED)
    set_target_properties(glfw PROPERTIES
        IMPORTED_LOCATION "${GLFW_ARCHIVE}"
        INTERFACE_INCLUDE_DIRECTORIES "${GLFW_HEADERS}"
        INTERFACE_LINK_LIBRARIES gdi32)
else()
    find_package(glfw3 3.3 CONFIG REQUIRED)
endif()

add_executable(graphics_lab2 main.cpp)
target_compile_features(graphics_lab2 PRIVATE cxx_std_17)
target_link_libraries(graphics_lab2 PRIVATE glfw OpenGL::GL)
if(MINGW)
    target_link_options(graphics_lab2 PRIVATE -static-libgcc -static-libstdc++)
endif()

if(WIN32)
    add_custom_command(TARGET graphics_lab2 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/body.vert" "${CMAKE_CURRENT_SOURCE_DIR}/body.frag"
            "$<TARGET_FILE_DIR:graphics_lab2>"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/textures" "$<TARGET_FILE_DIR:graphics_lab2>/textures")
endif()
