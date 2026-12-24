# 实验二：三维太阳系场景与着色器交互

## 目录说明

- `main.c`：基于 GLFW 的 3D 太阳 / 地球 / 月球场景。三个球体加载 24 位 BMP 纹理，使用 GLSL 1.20 顶点 / 片元着色器做 Blinn-Phong 光照，太阳自发光；地球绕太阳、月球绕地球公转，天体会持续运动。
- `font_atlas.h`、`assets/font.bmp`：自绘科幻字体图集（Agency FB Bold 渲染成白字黑底 24 位 BMP + 每字符的图集偏移 / 宽度 / 步进表），浮层 UI 用它绘制蓝色荧光字体。
- `CMakeLists.txt`：通过缓存变量 `GLFW_ROOT` 定位 GLFW，构建后把 `assets/` 复制到可执行文件旁边。
- `assets/`：`sphere.vert`、`sphere.frag` 着色器，`sun.bmp`、`earth.bmp`、`moon.bmp` 等距柱状投影纹理，`font.bmp` 字体图集。
- `实验报告.pdf`：完整实验报告（环境说明、实现原理、交互与运行截图）。

## 交互操作说明

| 操作 | 功能 |
| --- | --- |
| 鼠标左键单击球体 / 左侧 `>> TARGETS` 列表 | 选中对应天体，列表中该行高亮、地面出现青色选中圆环、球体叠加青色轮廓光，再次点击空白处取消 |
| 鼠标左键拖动 | 绕场景中心旋转视角（水平改变偏航角，垂直改变俯仰角） |
| 鼠标滚轮 | 拉近 / 拉远相机 |
| `L` | 切换光照 / 仅显示纹理 |
| `SPACE` | 暂停 / 继续天体公转（副标题在 `SYS.ORBITAL // PAUSED` 与着色模式间切换） |
| `R` | 视角、选中状态、光照、轨道相位全部复位并恢复运行 |
| `ESC` | 退出 |

## 天体参数

| 天体 | 半径 | 公转轨道半径 | 公转角速度 (rad/s) | 说明 |
| --- | --- | --- | --- | --- |
| 太阳 Sun | 1.40 | — | — | 位于原点，自发光，作为点光源 |
| 地球 Earth | 0.42 | 3.30 | 0.30 | 绕太阳在 XZ 平面公转 |
| 月球 Moon | 0.16 | 1.10 | 1.20 | 绕地球公转，轨道中心随地球移动 |

## 构建与运行

`CMakeLists.txt` 通过缓存变量 `GLFW_ROOT` 定位 GLFW 解压目录（需同时包含 `include/GLFW/glfw3.h` 与 `lib-mingw-w64/libglfw3.a`）。程序会先按当前工作目录、再按可执行文件所在目录查找 `assets/`，因此两种启动方式均可。

### Windows (MinGW-w64 / MSYS2 UCRT64)

```cmd
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=gcc ^
    "-DGLFW_ROOT=D:\tools\glfw-3.5.1.bin.WIN64"
cmake --build build
build\sun_earth_moon.exe
```

### Linux / WSL2 (Ubuntu)

先安装依赖，然后直接使用系统 GLFW：

```bash
sudo apt-get install -y build-essential cmake libglfw3-dev libgl1-mesa-dev
mkdir -p build && cd build && cmake .. && make && ./sun_earth_moon
```
