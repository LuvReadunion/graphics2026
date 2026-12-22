# Project01 — OpenGL 基础图形环境搭建

## 1. 项目简介

本项目基于 C++ 和 OpenGL 搭建基础图形开发环境，使用 CMake 管理项目构建，通过 GLFW 创建窗口，使用 GLAD 加载 OpenGL 函数，并利用顶点着色器和片段着色器实现 RGB 渐变三角形的绘制。

## 2. 开发环境

| 项目 | 配置 |
|---|---|
| 操作系统 | macOS 26.4 |
| 硬件平台 | Apple M5（ARM64） |
| 编程语言 | C++17 |
| 开发工具 | CLion |
| 编译器 | Apple Clang 21.0.0 |
| 构建工具 | CMake 4.5.1 |
| 窗口管理库 | GLFW 3.5.1 |
| 函数加载库 | GLAD 2 |
| 图形接口 | OpenGL 3.3 Core |

## 3. 项目结构

```text
Project01/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── src/
├── shaders/
├── external/glad/
├── third_party/glfw/
└── screenshots/
```

GLFW 和 GLAD 源码保存在项目目录中，构建时无需重新联网下载。

## 4. 编译与运行

在 Project01 目录下执行：

```bash
cmake -S . -B build
cmake --build build
cd build
./Project01
```

也可以使用 CLion 打开 Project01 目录，加载 CMake 工程后直接运行。

## 5. 运行结果

程序成功创建 OpenGL 窗口，通过三个具有不同颜色属性的顶点绘制渐变三角形。实际运行时获取的 OpenGL 上下文版本为 4.1。

![运行结果](screenshots/图像2026-12-9%2011.00.png)

## 6. 第三方依赖

- [GLFW](https://github.com/glfw/glfw)
- [GLAD](https://github.com/Dav1dde/glad)
