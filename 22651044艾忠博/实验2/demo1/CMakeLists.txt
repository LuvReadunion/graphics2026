cmake_minimum_required(VERSION 3.16)
project(demo1 LANGUAGES C)

find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(demo1 main.c)
set_target_properties(demo1 PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
target_compile_options(demo1 PRIVATE -Wall -Wextra)
target_link_libraries(demo1 PRIVATE OpenGL::GL GLUT::GLUT)
target_link_libraries(demo1 PRIVATE "-framework ImageIO" "-framework CoreGraphics" "-framework CoreFoundation")
foreach(asset body.vert body.frag textures/sun.jpg textures/earth_daymap.jpg textures/moon.jpg)
    configure_file(${asset} ${asset} COPYONLY)
endforeach()
