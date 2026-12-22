# 实验二：太阳系光照、纹理映射、自定义着色器与鼠标拾取

学号姓名：`22651180 秦翎峰`

## 目录说明

- `main.c`：主程序（基于 C11 + GLFW + OpenGL 3.3 Core，内置轻量 GL 函数加载器、球体/网格/轨道网格生成、24 位 BMP 图片纹理加载、射线-球体鼠标拾取与 2D HUD 名称显示）。
- `shaders/solar.vert` & `shaders/solar.frag`：自定义 GLSL 330 Core 顶点着色器与片段着色器，实现以太阳为点光源的 Blinn-Phong 光照模型、距离衰减、太阳自发光日冕与选中边缘高亮。
- `textures/`：三张 512×256 球面等距柱状投影 BMP 纹理图片（`sun.bmp`、`earth.bmp`、`moon.bmp`）。
- `CMakeLists.txt`：跨平台 CMake 构建配置。
- `实验报告.pdf`：实验报告（含实现说明与真实渲染截图）。

## 构建与运行

### Linux / WSL2 (Ubuntu)

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake pkg-config libglfw3-dev libgl1-mesa-dev
mkdir -p build && cd build
cmake ..
make
./solar_system
```

### Windows (MSYS2 UCRT64)

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-glfw
cmake -B build -G "MinGW Makefiles"
cmake --build build
./build/solar_system.exe
```

*(程序支持自动向上查找 `shaders/` 与 `textures/` 目录，在项目根目录或 `build/` 目录下运行均可直接加载资源。)*

## 交互操作说明

| 操作 | 功能 |
| --- | --- |
| 鼠标左键单击球体 | 射线拾取 `Sun` / `Earth` / `Moon`，在窗口左上角 HUD、窗口标题及终端同步显示名称并高亮选中光环 |
| 鼠标左键拖拽 | 围绕场景自由旋转观察视角 |
| 鼠标滚轮 | 缩放相机观察距离 |
| `Space` 键 | 暂停 / 继续天体公转与自转 |
| `L` 键 | 切换着色器光照模式（完整 Blinn-Phong / 仅漫反射 / 纯纹理无光照） |
| `G` 键 | 显示 / 隐藏地面参考网格与轨道线 |
| `R` 键 | 重置视角与选中状态 |
| `ESC` 键 | 退出程序 |
