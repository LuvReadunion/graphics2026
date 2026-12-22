# 实验一 · 三维动画基础编程

浙江大学软件学院《计算机动画与人机交互》

沈鑫顺 · 22651165

| 程序 | 内容 |
| --- | --- |
| `hello_window` | 创建 640 × 480 的 Hello World 窗口，验证 GLFW 和 OpenGL 上下文。 |
| `square` | 在 640 × 480 的初始窗口中绘制居中的白色实心正方形，窗口缩放时保持等比。 |
| `gyroscope` | 三维机械陀螺。可控制转子启停和转速，切换组装与爆炸视图，并拖动观察各零件。 |

几何、动画和验证结果见 [实验报告](实验报告.pdf)。

## 构建

依赖 C99 编译器、CMake 3.16+、GLFW 3.3+ 和系统 OpenGL。以下命令从本目录执行。

Windows 的 MSYS2 UCRT64 终端可通过以下命令安装依赖并构建：

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-glfw
cmake -S . -B build -G Ninja
cmake --build build
./build/hello_window.exe
./build/square.exe
./build/gyroscope.exe
```

在 Ubuntu 上，先安装依赖，再用 CMake 构建：

```sh
sudo apt install build-essential cmake libglfw3-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build
./build/hello_window
./build/square
./build/gyroscope
```

## 陀螺操作

| 操作 | 效果 |
| --- | --- |
| 左键拖动 | 水平环绕和俯仰观察 |
| 滚轮 | 调整观察距离 |
| Space | 暂停或继续转子 |
| ↑ / ↓ | 增加或降低转速，每步 5 RPM |
| E | 切换爆炸视图，沿水平方向平滑分离或收拢零件 |
| R | 恢复初始视角、距离、转子状态和组装状态 |
| Esc | 退出 |

窗口标题显示转子状态、设定转速和当前视图。陀螺的环和轴由代码生成，转速用于演示动画。
