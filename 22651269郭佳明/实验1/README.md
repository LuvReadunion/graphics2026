# 实验一：OpenGL 基础图形与鼠标交互

## 目录说明

- `rectangle/`：基础程序 —— 基于 GLFW 创建 640×480 窗口，在正交投影下按逆时针顶点顺序居中绘制蓝色实心方块。使用正方形视口，窗口缩放时方块不会被拉扁；叠加 X/Y 参考轴与中心十字标记，`+` / `-` 调整边长，`R` 复位。
- `triangle/`：交互程序 —— 绘制顶点为红 / 绿 / 蓝三色的渐变三角形，三个顶点之和为 `(0, 0)`，重心与窗口中心重合。按住鼠标左键拖动可让三角形绕重心旋转，`T` 显示红色顶点的运动轨迹，`R` 复位。
- `实验报告.pdf`：完整实验报告（环境说明、实现原理与运行截图）。

## 构建与运行

`CMakeLists.txt` 通过缓存变量 `GLFW_ROOT` 定位 GLFW 解压目录（需同时包含 `include/GLFW/glfw3.h` 与 `lib-mingw-w64/libglfw3.a`）。

### Windows (MinGW-w64 / MSYS2 UCRT64)

```cmd
rem 配置并编译居中方块（triangle 同理，替换目录名）
cmake -S rectangle -B build\rectangle -G Ninja -DCMAKE_C_COMPILER=gcc ^
    "-DGLFW_ROOT=D:\tools\glfw-3.5.1.bin.WIN64"
cmake --build build\rectangle
build\rectangle\rectangle.exe
```

### Linux / WSL2 (Ubuntu)

先安装依赖，然后直接使用系统 GLFW：

```bash
sudo apt-get install -y build-essential cmake libglfw3-dev libgl1-mesa-dev
cd rectangle && mkdir -p build && cd build && cmake .. && make && ./rectangle
```

## 交互操作说明

| 程序 | 操作 | 功能 |
| --- | --- | --- |
| `rectangle` | `+` / `-` | 增大 / 减小方块边长，标题栏实时显示像素尺寸 |
| `rectangle` | `R` | 恢复默认边长 |
| `triangle` | 鼠标左键拖拽 | 绕重心旋转三角形，标题栏显示累计角度 |
| `triangle` | `T` | 显示 / 隐藏红色顶点的旋转轨迹 |
| `triangle` | `R` | 角度复位到 0° |
| 两个程序 | `ESC` | 退出 |