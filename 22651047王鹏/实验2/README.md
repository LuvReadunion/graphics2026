# 实验二：日—地—月系统

王鹏 · 22651047

## 环境与依赖

C++17、GLFW 3.3+、OpenGL 3.3+、CMake 3.16+。在 Ubuntu / WSL 中运行，WSL 需要 WSLg 图形环境。

```bash
sudo apt update
sudo apt install build-essential cmake libglfw3-dev libgl1-mesa-dev
```

## 启动

在本 README 所在的 `实验2` 目录执行：

```bash
bash run.sh
```

脚本自动配置、编译和启动。也可手动构建：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/solar_lab2
```

移动程序时请一并保留 `shaders/` 和 `textures/`。

## 操作

| 操作 | 功能 |
| --- | --- |
| 左键点击天体 / 空白处 | 在窗口标题栏显示名称并高亮天体 / 取消选择 |
| 左键拖动 / 滚轮 | 旋转视角 / 缩放 |
| `Space` | 暂停或继续动画 |
| `R` | 重置场景与视角，并暂停 |
| `L` / `T` / `O` | 开关光照 / 纹理 / 轨道 |
| `Esc` 或关闭窗口 | 退出 |

实现与截图见 [实验报告.pdf](实验报告.pdf)。
