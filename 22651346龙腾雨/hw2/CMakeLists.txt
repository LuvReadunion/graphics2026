cmake_minimum_required(VERSION 3.16)
project(SolarSystem3D LANGUAGES C CXX)

# macOS 编译内置 GLFW 的 Cocoa/NSGL (.m) 源码需要启用 Objective-C
if(APPLE)
    enable_language(OBJC)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ==============================================================================
# 1. 配置 GLFW（直接编译内置的 third_party/glfw，无需手动配置系统库）
# ==============================================================================
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/glfw)

# ==============================================================================
# 2. 编译 GLAD (OpenGL 3.3 Core Profile) 与 Dear ImGui 静态库
# ==============================================================================
add_library(glad STATIC third_party/glad/src/glad.c)
target_include_directories(glad PUBLIC third_party/glad/include)

add_library(imgui STATIC
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/backends/imgui_impl_glfw.cpp
    third_party/imgui/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
    third_party/imgui
    third_party/imgui/backends
)
target_link_libraries(imgui PUBLIC glfw)

# ==============================================================================
# 3. 编译主程序 SolarSystem3D
# ==============================================================================
add_executable(SolarSystem3D
    src/main.cpp
    src/Shader.h
    src/Texture.h
    src/Sphere.h
    src/Camera.h
    src/Picking.h
    src/SolarSystem.h
    src/SceneHelpers.h
)

target_include_directories(SolarSystem3D PRIVATE
    src
    third_party/glm
    third_party/stb
)

find_package(OpenGL REQUIRED)
target_link_libraries(SolarSystem3D PRIVATE
    glad
    imgui
    OpenGL::GL
)

# 统一源码与运行字符集为 UTF-8，并适配 MSVC / MinGW GCC / macOS AppleClang
if(MSVC)
    target_compile_options(SolarSystem3D PRIVATE /utf-8 /W4)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(SolarSystem3D PRIVATE -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8)
else()
    # AppleClang / Clang 原生默认 UTF-8，不支持 -fexec-charset 参数
    target_compile_options(SolarSystem3D PRIVATE -Wall -Wextra)
endif()

# macOS 屏蔽系统头文件中的 OpenGL 废弃提示
if(APPLE)
    target_compile_definitions(SolarSystem3D PRIVATE GL_SILENCE_DEPRECATION)
    target_compile_definitions(imgui PRIVATE GL_SILENCE_DEPRECATION)
endif()

# Visual Studio 调试工作目录设为项目根目录
set_target_properties(SolarSystem3D PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

# 构建后自动将 shaders/ 与 textures/ 复制到可执行文件同级目录，确保任意位置启动均能找到资源
add_custom_command(TARGET SolarSystem3D POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/shaders"  "$<TARGET_FILE_DIR:SolarSystem3D>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/textures" "$<TARGET_FILE_DIR:SolarSystem3D>/textures"
)
