# 实验一：OpenGL 三维钻石

王鹏 · 22651047

## 环境与依赖

使用 C++、GLFW、OpenGL 和 CMake，在 Ubuntu / WSL 中运行。WSL 需要 WSLg 等图形显示环境。

安装依赖：

```bash
sudo apt update
sudo apt install build-essential cmake libglfw3-dev libgl1-mesa-dev
```

## 编译与启动

在本 README 所在的 `实验1` 目录打开终端，执行：

```bash
bash run.sh
```

脚本自动完成配置、编译和启动；修改代码后重新执行即可。

已安装系统依赖时，也可以手动构建：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
./build/opengl_lab1
```

## 操作

| 操作 | 功能 |
| --- | --- |
| 左键拖动 / 滚轮 | 旋转 / 缩放钻石 |
| `Space` | 暂停或开启自动旋转 |
| `W` | 切换切面边线强度 |
| `R` | 重置视角与缩放，并暂停旋转 |
| `1` / `2` | 三角形 / 钻石（默认） |
| `Esc` 或关闭窗口 | 退出 |

实现说明与运行截图见 [实验报告.pdf](实验报告.pdf)。
