cmake_minimum_required(VERSION 3.16)

project(experiment2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 生成 compile_commands.json，方便 IDE 跳转与诊断。
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- 依赖 ----
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(ZLIB REQUIRED)   # 纹理模块用它解码 PNG

# ---- 源文件 ----
add_executable(main
    src/main.cpp

    src/shader/Shader.cpp

    src/lighting/Lighting.cpp

    src/texture/ImageLoader.cpp
    src/texture/Texture.cpp

    src/interaction/Camera.cpp
    src/interaction/MouseController.cpp
    src/interaction/Picking.cpp

    src/scene/Mesh.cpp
    src/scene/Scene.cpp

    src/render/Renderer.cpp
    src/ui/TextRenderer.cpp
)

target_include_directories(main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(main PRIVATE
    glfw
    OpenGL::GL
    GLEW::GLEW
    ZLIB::ZLIB
)

# 着色器和贴图的总目录：编译期写死为源码树中的绝对路径，
# 这样从任意工作目录运行 build/main 都能找到资源。
target_compile_definitions(main PRIVATE
    EXPERIMENT_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src/shader"
    EXPERIMENT_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

# 每次构建都把运行时的着色器和贴图同步到 build/ 下：
# 这样只修改 main.vert/main.frag 后直接 build 也能生效，
# 从 build/ 目录启动时不会读到旧着色器。
add_custom_target(sync_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/src/shader ${CMAKE_CURRENT_BINARY_DIR}/shader
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets ${CMAKE_CURRENT_BINARY_DIR}/assets
    COMMENT "Syncing shaders and textures to build directory"
)
add_dependencies(main sync_resources)
