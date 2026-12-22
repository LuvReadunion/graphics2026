# 实验二 · 日月食观测台

浙江大学软件学院《计算机动画与人机交互》 · 沈鑫顺 22651165

在同一套日地月模型中观察太阳照射、天体运动和遮挡。按 **2** 暂停在日食位置，再按 **S** 比较地表月影。按 **3** 切换到月食位置，使用左右方向键逐步移动月球。实现与运行截图见 [实验报告](实验报告.pdf)。

## 构建与运行

依赖 C99 编译器、CMake 3.16 或以上版本、GLFW 3.3 或以上版本、支持 OpenGL 2.1 兼容功能和 GLSL 1.20 的显卡驱动。运行下列命令前，请先进入本目录。

### Windows · MSYS2 UCRT64

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-glfw
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/eclipse.exe
```

### Ubuntu

```sh
sudo apt install build-essential cmake libglfw3-dev libgl1-mesa-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/eclipse
```

如果 GLFW 安装在自定义路径，可在配置命令末尾添加 `-DCMAKE_PREFIX_PATH=安装前缀`。默认构建会复制 `assets` 和 `shaders` 到可执行文件旁，移动程序时请一并保留这两个目录。

## 操作

| 操作 | 作用 |
| --- | --- |
| 鼠标左键单击 | 选择太阳、地球或月球，左上角显示中英文名称，青色圆环标记当前选择 |
| 左键拖动 / 滚轮 | 旋转视角 / 调整缩放 |
| 1 / R | 恢复初始轨道和运行状态 |
| 2 / 3 | 暂停在日食 / 月食的对齐位置并切到近景 |
| 空格 | 暂停或播放 |
| ← / → | 暂停并将月球沿轨道移动 2° |
| F | 切换全景和选中天体的跟随视角 |
| L / T / S | 切换光照 / 图片纹理 / 遮挡阴影。青色表示已开启，阴影依赖光照 |
| Esc | 退出 |

## 实现

- `main.c` 生成经纬球面网格，计算公转、自转和正交相机变换。拾取时，将鼠标位置映射到观察空间，再比较与各球体前表面的交点深度。
- `resources.c` 和 `resources.h` 读取 24 位 BMP，加载 OpenGL 函数并编译、链接着色器。
- `shaders/sphere.vert` 计算观察空间位置、法线与纹理坐标。`shaders/sphere.frag` 以太阳球心为光源，计算漫反射、地表高光、夜灯、云层和遮挡。
- 将光源和遮挡球的视半径与两者中心的夹角比较，近似计算半影过渡。月食期间用暖色模拟暗红外观。轨道共面，天体尺寸、距离和速度按演示需求缩放，模型仅用于说明遮挡关系。

## 资源与说明

天体图片来自 [Solar System Scope](https://www.solarsystemscope.com/textures/)，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 使用。原图 `2k_sun.jpg`、`2k_earth_daymap.jpg`、`2k_moon.jpg`、`2k_earth_nightmap.jpg` 和 `2k_earth_clouds.jpg` 经缩小、转码后分别保存为 `sun.bmp`、`earth.bmp`、`moon.bmp`、`night.bmp` 和 `clouds.bmp`。`labels.bmp` 是本程序的界面文字图集。

本实验使用 Codex 辅助编写程序、整理报告和执行本地测试。实测平台为 Windows x64、Zig 0.15.2（Clang 20.1.2）、CMake 4.2.0、GLFW 3.4 和 AMD Radeon Graphics。
