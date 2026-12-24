# 实验二 · 日地月系统

Windows / MinGW C++17 / GLFW / OpenGL 2.1 兼容上下文。双击 build.cmd 编译，运行 build/graphics_lab2.exe。默认沿用相邻 graphics2026-tutorial 的 GLFW，也可以设置 GLFW_ROOT 指向包含 include 和 lib/libglfw3.a 的目录。保留源码目录的两个着色器和 textures 文件夹。

左键选择，点空白取消。右键拖动旋转，滚轮缩放。空格暂停，L 切换光照，T 切换纹理，O 切换轨道，R 重置时间和视角，H 隐藏提示，Esc 退出。尺寸、速度和距离为演示比例。

图片来源：[Earth](https://github.com/mrdoob/three.js/blob/dev/examples/textures/planets/earth_atmos_2048.jpg) 和 [Moon](https://github.com/mrdoob/three.js/blob/dev/examples/textures/planets/moon_1024.jpg)。太阳使用三维噪声。图片解码使用 [stb_image](https://github.com/nothings/stb/blob/master/stb_image.h)，许可见头文件。
