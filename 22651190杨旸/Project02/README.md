# Project02 — 三维太阳系模拟

姓名：杨旸  
学号：22651190

## 一、项目介绍

本项目使用 C++ 和 OpenGL 实现太阳、地球和月球的三维运动模拟，支持天体自转与公转、纹理映射、光照计算、鼠标拾取及摄像机控制。

## 二、运行效果

### 整体场景

![整体场景](screenshots/overview.png)

### 鼠标拾取与天体信息展示

![选中效果](screenshots/selection.png)

### 球体网格结构

![线框模式](screenshots/wireframe.png)

## 三、功能实现

- 通过经纬度参数生成三维球体网格。
- 使用 UV 纹理映射绘制天体表面。
- 使用 GLSL 顶点着色器和片段着色器实现光照计算。
- 以太阳为光源，实现环境光和漫反射效果。
- 通过时间变量控制天体自转与公转。
- 通过射线与球体相交检测实现鼠标拾取。
- 支持摄像机旋转、缩放和视角重置。
- 实现星空背景、太阳光晕和公转轨道。
- 实现选中高亮、浮动标签及天体信息面板。

## 四、开发环境

- macOS 26.4 (arm64)
- C++17
- OpenGL
- CMake 4.5.1
- GLFW 3.5.1
- GLAD 2
- GLM 1.0.1
- stb_image
- stb_easy_font
- CLion

## 五、编译与运行

在 Project02 目录下执行以下命令：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
cd build
./Project02
```

项目已包含所需第三方库源码及纹理资源，
并在 macOS 环境下完成独立构建测试。

## 六、操作说明

| 操作 | 功能 |
| --- | --- |
| 鼠标左键 | 选中天体或取消选中 |
| 鼠标右键拖动 | 旋转观察视角 |
| 鼠标滚轮 | 放大或缩小场景 |
| 方向键 | 调整观察视角 |
| 空格键 | 暂停或恢复动画 |
| R | 重置摄像机 |
| 1 | 线框模式 |
| 2 | 实体模式 |
| ESC | 退出程序 |

## 七、资源来源

- [GLFW](https://github.com/glfw/glfw)
- [GLAD](https://github.com/Dav1dde/glad)
- [GLM](https://github.com/g-truc/glm)
- [stb](https://github.com/nothings/stb)

天体纹理来源于 [Solar System Scope](https://www.solarsystemscope.com/textures/)，
采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 许可。

## 八、补充说明

为方便观察，项目中的天体大小、轨道半径和运动速度均经过适当调整，与真实天文比例存在差异。