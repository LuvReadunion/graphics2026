cmake_minimum_required(VERSION 3.16)
project(solar LANGUAGES C)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(solar main.c)
set_target_properties(solar PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
target_compile_options(solar PRIVATE -Wall -Wextra)
target_link_libraries(solar PRIVATE OpenGL::GL GLUT::GLUT)
target_link_libraries(solar PRIVATE "-framework CoreText" "-framework ImageIO" "-framework CoreGraphics" "-framework CoreFoundation")
foreach(asset body.vert body.frag textures/sun.jpg textures/earth_daymap.jpg textures/earth_nightmap.jpg textures/moon.jpg)
    configure_file(${asset} ${asset} COPYONLY)
endforeach()
