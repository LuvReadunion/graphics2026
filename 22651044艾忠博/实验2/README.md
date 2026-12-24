# 实验二 · 日地月运动与光照

在 macOS 上使用 Clang、C11 和 CMake 3.16 或更高版本。OpenGL 和 GLUT 负责绘制与交互，ImageIO 和 CoreGraphics 解码 JPEG，CoreText 绘制中英文标签，均使用系统框架。以下命令从本目录（实验2）执行。

## solar · 日地月系统

```sh
cmake -S solar -B solar/build
cmake --build solar/build
./solar/build/solar
```

构建时 CMake 将着色器和 textures 目录复制到构建目录。程序按可执行文件所在路径加载资源。若未安装 CMake，可在实验2目录直接用系统 Clang 构建并运行。

```sh
cd solar
mkdir -p build
cp body.vert body.frag build/
cp -R textures build/
clang -std=c11 -Wall -Wextra main.c -framework OpenGL -framework GLUT \
  -framework CoreText -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o build/solar
./build/solar
```

| 操作 | 效果 |
| --- | --- |
| 单击天体 / 空白处 | 显示金色轮廓和中英文名称 / 取消选择并退出跟踪 |
| 左键拖动 | 环绕太阳观察，调整俯仰角 |
| 空格 | 暂停或继续，暂停时仍可选取和旋转视角 |
| + / − | 放大或缩小 |
| L / T | 分别切换光照、图片纹理 |
| F | 选中后切换跟踪特写与全景，缩放倍数复位 |
| N | 切换地球夜景灯光，需开启光照与纹理 |
| R / Esc | 恢复初始状态 / 退出 |

地球绕太阳一周用时 40 秒，月球绕地球一周用时 8 秒。半径、距离与周期均为演示值。太阳自发光，地球和月球按太阳点光源计算明暗，未模拟日食、月食。

## 观察光照与交互

按 R 复位后按空格暂停，单击地球并按 F。此时转动视角能看到受光面上的高光和背光面的城市灯光。按 N 对比城市灯光，按 L 对比光照与原始贴图。再次按 F 返回全景。

- body.vert 将顶点和法线变换到观察空间。body.frag 采样球面纹理，使用 Blinn-Phong 模型计算光照。地球的高光系数为 0.32，月球为 0.045。距离衰减 1/(1 + 0.032d²) 仅作用于漫反射和高光。
- 昼夜贴图使用相同的经纬度坐标。通过法线与光线方向的点积平滑控制夜景强度，城市灯光在向阳面消失。
- 正交投影下求鼠标射线与各球体的最近交点。跟踪时平移投影窗口，不改变光源位置。金色轮廓与球面相隔 4 像素，保留深度测试。

## 纹理来源

四幅图片取自 [Solar System Scope](https://www.solarsystemscope.com/textures/)，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 授权使用。原图未修改，仅简化文件名。太阳的色调和地球边缘的蓝色由片段着色器实时计算。

- [太阳](https://www.solarsystemscope.com/textures/download/2k_sun.jpg) → textures/sun.jpg
- [地球](https://www.solarsystemscope.com/textures/download/2k_earth_daymap.jpg) → textures/earth_daymap.jpg
- [地球夜景](https://www.solarsystemscope.com/textures/download/2k_earth_nightmap.jpg) → textures/earth_nightmap.jpg
- [月球](https://www.solarsystemscope.com/textures/download/2k_moon.jpg) → textures/moon.jpg
