cmake_minimum_required(VERSION 3.20)
project(Watch LANGUAGES C CXX)
find_package(OpenGL REQUIRED)
include(FetchContent)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
set(FREEGLUT_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(FREEGLUT_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(FREEGLUT_BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
FetchContent_Declare(fg
  URL https://codeload.github.com/freeglut/freeglut/zip/refs/tags/v3.6.0
  URL_HASH SHA256=a0021f0cd0feba3b2ccdb566f40430a318fda8d5a42ca249c571284801186af3)
FetchContent_Declare(glew_src
  URL https://codeload.github.com/Perlmint/glew-cmake/zip/refs/tags/glew-cmake-2.2.0
  URL_HASH SHA256=47a6c6b5c624a07f6178783daebdc273345b359d45e983fcdd844d327bd6e65b
  SOURCE_SUBDIR include)
FetchContent_MakeAvailable(fg glew_src)
target_include_directories(freeglut_static PRIVATE "${fg_BINARY_DIR}/src")
add_library(glew_local STATIC "${glew_src_SOURCE_DIR}/src/glew.c")
target_compile_definitions(glew_local PUBLIC GLEW_STATIC)
target_link_libraries(glew_local PUBLIC OpenGL::GL)
target_include_directories(glew_local PUBLIC "${glew_src_SOURCE_DIR}/include")

add_executable(${PROJECT_NAME} main.cpp)
target_include_directories(${PROJECT_NAME} PRIVATE "${fg_SOURCE_DIR}/include")
target_compile_definitions(${PROJECT_NAME} PRIVATE FREEGLUT_LIB_PRAGMAS=0)
target_link_libraries(${PROJECT_NAME} PRIVATE freeglut_static glew_local OpenGL::GL)
if(WIN32)
  target_link_libraries(${PROJECT_NAME} PRIVATE glu32 winmm gdi32 shell32 comdlg32 imm32)
elseif(UNIX)
  target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GLU m)
endif()

# Keep runtime paths the same in the build tree and the portable folder.
add_custom_target(watch_assets ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:Watch>/assets"
  VERBATIM)
add_dependencies(Watch watch_assets)
