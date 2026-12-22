# 实验一　OpenGL 图形绘制与交互

`demo1` 绘制居中的白色正方形。`demo2` 绘制由 6 个正八边形和 8 个等边三角形组成的截角立方体。运行效果见[实验报告](./实验报告.pdf)。

## 构建与运行

本机环境为 macOS 26.6.2（arm64）、Apple Clang 21.0.0、CMake 4.5.1 和 GLFW 3.5.1。两个项目均使用 C++17，并链接 GLFW 与系统 OpenGL 框架。

在 `HW01` 目录打开终端，执行以下命令。

```sh
BUILD_DIR="$(mktemp -d)"
cmake -S demo1 -B "$BUILD_DIR/demo1"
cmake --build "$BUILD_DIR/demo1" --target demo1
cmake -S demo2 -B "$BUILD_DIR/demo2"
cmake --build "$BUILD_DIR/demo2" --target demo2
```

在同一个终端执行 `"$BUILD_DIR/demo1/demo1"` 启动正方形窗口，关闭窗口后执行 `"$BUILD_DIR/demo2/demo2"` 启动截角立方体窗口。

## Demo2 操作

| 操作 | 效果 |
| --- | --- |
| 按住鼠标左键拖动 | 旋转模型 |
| 滚动滚轮 | 放大或缩小模型 |
| W | 切换实体和线框 |
| R | 恢复初始角度、缩放和实体模式 |
| Esc | 关闭窗口 |
