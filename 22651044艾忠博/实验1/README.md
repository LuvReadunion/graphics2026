# 实验一 · OpenGL 图形绘制与交互

两个 demo 可以分别构建。以下命令从本目录（实验1）执行，适用于装有 Clang 和 CMake 3.16 或更高版本的 macOS，使用系统自带的 OpenGL 和 GLUT 框架。

## Demo 1 · 实心正方形

```sh
cmake -S demo1 -B demo1/build
cmake --build demo1/build
./demo1/build/demo1
```

初始窗口为 640 × 480，中央显示白色实心正方形。调整窗口大小时，正方形保持居中且等比。

## Demo 2 · 三维交互风车

```sh
cmake -S demo2 -B demo2/build
cmake --build demo2/build
./demo2/build/demo2
```

按住鼠标左键左右拖动可环绕观察，上下拖动可调整俯仰角。按空格启动叶片，再按一次暂停。
