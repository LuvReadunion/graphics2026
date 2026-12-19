cmake_minimum_required(VERSION 3.20)
project(GraphicsLab3 LANGUAGES C)

if(NOT WIN32)
    message(FATAL_ERROR "This viewer uses Win32 and WGL.")
endif()

add_executable(viewer WIN32 main.c obj.c scene.c shader.c hud.c)
target_compile_features(viewer PRIVATE c_std_11)
target_compile_definitions(viewer PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(viewer PRIVATE opengl32 gdi32 user32 comdlg32 shell32)
if(MSVC)
    target_compile_options(viewer PRIVATE /W4 /utf-8)
endif()

add_custom_target(viewer_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/models" "$<TARGET_FILE_DIR:viewer>/models"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:viewer>/shaders"
    VERBATIM)
add_dependencies(viewer viewer_assets)
