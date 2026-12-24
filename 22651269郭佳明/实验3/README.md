# 实验三：三维 OBJ 模型浏览器与三光源着色交互

## 目录说明

- `main.c`：基于 GLFW 的 OBJ 模型浏览器。自行解析 OBJ / MTL（顶点、法线、UV、材质、四种面顶点写法、负索引、扇形三角化），归一化后以客户端顶点数组和 GLSL 1.20 着色器渲染；支持三光源 Blinn-Phong 着色、线框叠加、轨道 / 自由漫游双相机以及文件对话框 / 拖放 / 命令行加载模型。
- `assets/model.vert`、`assets/model.frag`：模型着色器。眼空间三点布光（KEY / FILL / RIM）、半球环境光、自发光脉动与菲涅耳增强、软肩色调压缩、曝光；线框模式输出青色半透明线。
- `assets/aether_beacon.obj`、`assets/aether_beacon.mtl`：原创示例模型 **Aether Beacon**（信标塔），12082 顶点 / 22044 三角形 / 7 种材质。
- `assets/font.bmp`、`font_atlas.h`：Agency FB Bold 渲染的科幻字体图集与字符表，浮层 HUD 用它绘制蓝色荧光字体。
- `tools/gen_model.py`：示例模型的程序化生成脚本（车削、圆环、球体、长方体、晶体、碟形天线），重新运行即可还原 `assets/aether_beacon.*`。
- `CMakeLists.txt`：通过缓存变量 `GLFW_ROOT` 定位 GLFW，构建后把 `assets/` 复制到可执行文件旁边。
- `实验报告.pdf`：完整实验报告（环境说明、OBJ/MTL 解析、着色器、相机交互与运行截图）。

## 交互操作说明

| 操作 | 功能 |
| --- | --- |
| 左键拖动（轨道相机） | 绕目标点旋转视角（水平改偏航、垂直改俯仰）；位移超过 3 像素才判定为拖动 |
| 右键拖动（轨道相机） | 沿相机右 / 上方向平移目标点 |
| 滚轮 | 以 0.90 倍率拉近 / 拉远，按模型包围球半径限幅 |
| `TAB` | 在轨道相机与自由漫游相机之间切换（漫游时左键拖动转头） |
| `W` `A` `S` `D` / `Q` `E` | 自由漫游：水平前后左右 / 下降上升；`Shift` 加速 2 倍，`Ctrl` 减速 |
| `F` | 线框叠加开关（青色加色混合，叠加在实体之上） |
| `1` `2` `3` | 分别开关 KEY / FILL / RIM 三盏灯，右上灯光面板同步显示 ON / OFF |
| `O` | 弹出文件对话框打开其他 `.obj` 模型 |
| 拖放 `.obj` 到窗口 / 命令行参数 | 启动或运行时加载指定 OBJ 模型 |
| `R` | 复位：关闭线框、三灯全开、回到默认轨道相机 |
| `ESC` | 退出 |

## 示例模型 Aether Beacon

| 项目 | 数值 |
| --- | --- |
| 顶点数 / 三角形数 | 12082 / 22044（所有面按 `v/vt/vn` 三角形写出） |
| 材质数 | 7：steel、graphite、brass、copper、panel、reactor（自发光）、beacon（自发光） |
| 归一化后尺寸 | 最长轴缩放到 4.4，XZ 居中，底面位于 `y = 0` |
| 结构 | 阶梯底座与 6 个扶壁脚、锥形塔身（3 道反应堆冷却环 + 8 根铜肋）、中层平台与黄铜护栏、上层鼓座、反应堆球核心与笼架、左右倾斜的碟形天线、顶部桅杆与八面体信标晶体、4 片外侧天线鳍、3 只压力罐 |

重新生成模型：`python tools/gen_model.py`（需要 Python 3，无第三方依赖）。

## 构建与运行

`CMakeLists.txt` 通过缓存变量 `GLFW_ROOT` 定位 GLFW 解压目录（需同时包含 `include/GLFW/glfw3.h` 与 `lib-mingw-w64/libglfw3.a`）。窗口标题为 `Aether Beacon | OBJ Viewer | Experiment 3`（1120×700，OpenGL 2.1 兼容上下文，4× 多重采样）。着色器、字体与默认模型会先按当前工作目录、再按可执行文件所在目录查找。

### Windows (MinGW-w64 / MSYS2 UCRT64)

```cmd
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=gcc ^
    "-DGLFW_ROOT=D:\tools\glfw-3.5.1.bin.WIN64"
cmake --build build
build\obj_viewer.exe
build\obj_viewer.exe path\to\another\model.obj
```

链接库：`glfw3`、`OpenGL::GL`、`gdi32`、`comdlg32`（文件打开对话框）。

### Linux / WSL2 (Ubuntu)

```bash
sudo apt-get install -y build-essential cmake libglfw3-dev libgl1-mesa-dev
mkdir -p build && cd build && cmake .. && make && ./obj_viewer
```

Linux 下不编译 `O` 文件对话框（`GetOpenFileNameA` 仅在 Windows 可用），其余键盘、鼠标、拖放与命令行加载均可用。
