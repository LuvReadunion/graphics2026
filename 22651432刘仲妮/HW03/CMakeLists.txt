cmake_minimum_required(VERSION 3.22...3.30)
project(ModelViewer LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG QUIET)

# 没有装 Assimp 时，用工程附带的源码，只编译这三种格式。
if(NOT assimp_FOUND)
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF)
    set(ASSIMP_INSTALL OFF)
    set(ASSIMP_BUILD_TESTS OFF)
    set(ASSIMP_WARNINGS_AS_ERRORS OFF)
    set(ASSIMP_NO_EXPORT ON)
    set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF)
    set(ASSIMP_BUILD_OBJ_IMPORTER ON)
    set(ASSIMP_BUILD_3DS_IMPORTER ON)
    set(ASSIMP_BUILD_STL_IMPORTER ON)
    FetchContent_Declare(assimp
        URL "${CMAKE_CURRENT_SOURCE_DIR}/lib/assimp-5.4.3.tar.gz"
        URL_HASH SHA256=f800518810c2960f333fe9ac2841ced262b7962c800a19c34d117c47fe577329)
    FetchContent_MakeAvailable(assimp)
endif()

add_executable(viewer main.cpp model.cpp model.h camera.h)
target_link_libraries(viewer PRIVATE OpenGL::GL glfw GLEW::GLEW glm::glm assimp::assimp)
target_compile_definitions(viewer PRIVATE GL_SILENCE_DEPRECATION
    DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_compile_definitions(viewer PRIVATE NOMINMAX)
endif()
if(MSVC)
    target_compile_options(viewer PRIVATE /utf-8)
endif()
