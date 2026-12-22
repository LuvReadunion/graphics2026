cmake_minimum_required(VERSION 3.20)
project(GraphicsLab2 LANGUAGES C)

if(NOT WIN32)
    message(FATAL_ERROR "This demo uses Win32, WGL and Windows Imaging Component.")
endif()

add_executable(solar WIN32 main.c scene.c resources.c hud.c)
target_compile_features(solar PRIVATE c_std_11)
target_compile_definitions(solar PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(solar PRIVATE opengl32 gdi32 user32 ole32 windowscodecs uuid)
if(MSVC)
    target_compile_options(solar PRIVATE /W4 /utf-8)
endif()

# Keep the assets next to the executable, even when only a shader has changed.
add_custom_target(solar_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/textures" "$<TARGET_FILE_DIR:solar>/textures"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:solar>/shaders"
    VERBATIM)
add_dependencies(solar solar_assets)
