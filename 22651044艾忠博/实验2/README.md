# 实验二 · 日地月运动与光照

在 macOS 上使用 Clang、C11 和 CMake 3.16 或更高版本。OpenGL 和 GLUT 负责绘制与交互，ImageIO 和 CoreGraphics 解码 JPEG，均使用系统框架。以下命令从本目录（实验2）执行。

## Demo 1 · 日地月系统

```sh
cmake -S demo1 -B demo1/build
cmake --build demo1/build
./demo1/build/demo1
```

构建时 CMake 将着色器和 textures 目录复制到构建目录。程序按可执行文件所在路径加载资源。若未安装 CMake，可在实验2目录直接用系统 Clang 构建并运行。

```sh
cd demo1
mkdir -p build
cp body.vert body.frag build/
cp -R textures build/
clang -std=c11 -Wall -Wextra main.c -framework OpenGL -framework GLUT \
  -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o build/demo1
./build/demo1
```

| 操作 | 效果 |
| --- | --- |
| 单击天体 / 空白处 | 显示英文名称 / 取消选择 |
| 左键拖动 | 环绕太阳观察，调整俯仰角 |
| 空格 | 暂停或继续，暂停时仍可选取和旋转视角 |
| + / − | 放大或缩小 |
| L / T | 分别切换光照、图片纹理 |
| R / Esc | 恢复初始状态 / 退出 |

地球绕太阳一周用时 40 秒，月球绕地球一周用时 8 秒。半径、距离与周期均为演示值。太阳自发光，地球和月球按太阳点光源计算明暗，未模拟日食、月食。

## 纹理来源

三幅图片取自 [Solar System Scope](https://www.solarsystemscope.com/textures/)，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 授权使用。原图未修改，仅简化文件名。太阳的色调和地球边缘的蓝色由片段着色器实时计算。

- [太阳](https://www.solarsystemscope.com/textures/download/2k_sun.jpg) → textures/sun.jpg
- [地球](https://www.solarsystemscope.com/textures/download/2k_earth_daymap.jpg) → textures/earth_daymap.jpg
- [月球](https://www.solarsystemscope.com/textures/download/2k_moon.jpg) → textures/moon.jpg
