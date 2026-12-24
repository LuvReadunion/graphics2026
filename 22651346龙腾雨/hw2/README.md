# 太阳系 3D 模型（Modern OpenGL 3.3 Core + GLFW）

本项目基于 **C++17 + Modern OpenGL 3.3 Core Profile + GLFW + GLAD + GLM + `stb_image.h` + Dear ImGui** 构建，覆盖所有必选特性与可选加分项。

---

## 一、实现特性总览

| 模块 | 实现细节 |
| :--- | :--- |
| **参数方程 3D 球体** | [Sphere.h](src/Sphere.h) 按球面参数方程生成 `48×64` 顶点网格（位置、单位法向量、无接缝无颠倒 UV），并额外构建土星圆环网格 |
| **多体层级天体运动** | [SolarSystem.h](src/SolarSystem.h) 包含完整八大行星 + 太阳 + 月球（**太阳、水星、金星、地球、月球、火星、木星、土星含光环、天王星、海王星**），支持各自转轴倾角、自转、行星绕日公转与月球绕地球公转 |
| **太阳点光源与自发光** | 太阳中心 `(0,0,0)` 作为点光源照亮所有行星与月球，呈现清晰的向阳面与背阳面明暗对比；太阳本体使用独立 [sun.frag](shaders/sun.frag) 自发光渲染 |
| **自定义 GLSL 光照** | [planet.vert](shaders/planet.vert) / [planet.frag](shaders/planet.frag) 完整手写 **Blinn-Phong 光照模型**（环境光 Ambient + Lambert 漫反射 Diffuse + 半程向量高光 Specular + 二次距离衰减 + 选中菲涅尔边缘高亮）；土星环着色器 [ring.frag](shaders/ring.frag) 含解析射线-球体本影阴影 |
| **本地贴图纹理映射** | [Texture.h](src/Texture.h) 使用 `stb_image.h` 加载 `textures/*.jpg` / `*.png`，自动垂直翻转并配置 `GL_REPEAT`（经度）+ `GL_CLAMP_TO_EDGE`（纬度）+ Mipmap；文件缺失时输出明确错误提示并启用防崩溃回退纹理 |
| **鼠标射线拾取天体** | [Picking.h](src/Picking.h) 实现**屏幕坐标反投影 → 世界空间射线 → Ray-Sphere 解析求交**（兼容高 DPI 窗口坐标），按最近距离命中天体并同步反馈：**GLFW 窗口标题栏 + 控制台打印 + Dear ImGui HUD 信息卡/底部横幅 + 3D 选中高亮光环** |
| **参考场景与视角交互** | 深空黑色宇宙背景 + 星空点阵 + **底部绿色参考网格平面** + 公转轨道线；支持 WASD/方向键移动、Q/E 升降、鼠标拖拽旋转、滚轮推拉缩放、天体聚焦与追踪 |

---

## 二、项目目录结构

```text
.
├── CMakeLists.txt                # 跨平台 CMake 构建脚本（macOS / Windows / Linux）
├── build_and_run.sh              # macOS / Linux 一键编译并运行脚本
├── README.md                     # 项目说明文档
├── images/                       # 运行效果截图（供 README 展示）
│   ├── overview.png              # 太阳系全景渲染效果
│   └── selected_earth.png        # 鼠标射线拾取地球与 HUD 高亮反馈效果
├── shaders/
│   ├── planet.vert               # 行星/卫星顶点着色器
│   ├── planet.frag               # 行星/卫星自定义 Blinn-Phong 点光源片段着色器
│   ├── sun.vert / sun.frag       # 太阳自发光着色器
│   ├── ring.vert / ring.frag     # 土星光环半透明光照与本影着色器
│   ├── line.vert / line.frag     # 底部绿色参考网格、轨道线与 3D 选中指示圈着色器
│   └── star.vert / star.frag     # 深空星空点精灵着色器
├── src/
│   ├── main.cpp                  # 主入口、GLFW 窗口回调、渲染主循环与 ImGui HUD
│   ├── Shader.h                  # 着色器读取、编译链接与 Uniform 封装
│   ├── Texture.h                 # stb_image.h 纹理加载与错误处理
│   ├── Sphere.h                  # 参数方程球体与圆环网格生成器
│   ├── Camera.h                  # 自由/聚焦 3D 交互相机
│   ├── Picking.h                 # 屏幕反投影与 Ray-Sphere 射线求交拾取
│   ├── SolarSystem.h             # 天体数据与层级公转/自转运动学
│   └── SceneHelpers.h            # 绿色底部参考网格、轨道圆环、选中指示圈、背景星空
├── textures/                     # 开源 2K 真实行星贴图（Solar System Scope, CC BY 4.0）
│   ├── sun.jpg
│   ├── mercury.jpg
│   ├── venus.jpg
│   ├── earth.jpg
│   ├── moon.jpg
│   ├── mars.jpg
│   ├── jupiter.jpg
│   ├── saturn.jpg
│   ├── uranus.jpg
│   ├── neptune.jpg
│   └── saturn_ring.png
└── third_party/                  # 已完整内置第三方库（开箱即编）
    ├── glad/                     # OpenGL 3.3 Core Profile 加载器
    ├── glfw/                     # GLFW 3.4 源码
    ├── glm/                      # GLM 1.0.1 头文件数学库
    ├── imgui/                    # Dear ImGui 1.91.5（用于 HUD 天体信息与控制面板）
    └── stb/                      # stb_image.h 图片加载单头文件
```

---

## 三、编译与运行方法

所有必需第三方库（GLFW 3.4、GLAD 3.3 Core、GLM 1.0.1、`stb_image.h`、Dear ImGui 1.91.5）已预置在 `third_party/` 目录，无需手工配置路径即可编译运行。

### macOS（Apple Silicon / Intel）
确保已安装 Xcode Command Line Tools（`xcode-select --install`）与 CMake（`brew install cmake`），可直接运行一键脚本：
```bash
chmod +x build_and_run.sh
./build_and_run.sh
```
或手动使用 CMake 编译运行：
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(sysctl -n hw.ncpu)"
./build/SolarSystem3D
```
> 提示：请在终端中运行可执行文件，避免在访达（Finder）中直接双击导致工作目录变化而找不到 `shaders/` 与 `textures/`。

### Windows（Visual Studio 2022 / CLion / MinGW + CMake）
```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\SolarSystem3D.exe
```
- **Visual Studio 2022 / CLion**：直接「打开本地文件夹」选中本项目目录，IDE 会自动识别 `CMakeLists.txt` 并生成 `SolarSystem3D.exe`（已自动配置 `/utf-8` 与资源目录复制）。

### Linux（X11 / Wayland + CMake）
编译内置 GLFW 前请先安装基础 OpenGL 与窗口开发库（以 Ubuntu/Debian 为例）：
```bash
sudo apt install build-essential cmake libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
chmod +x build_and_run.sh
./build_and_run.sh
```

### 第三方库官方来源（供参考或自行更新）
- **GLFW**: https://www.glfw.org/ （`glfw/glfw`）
- **GLAD (OpenGL 3.3 Core)**: https://glad.dav1d.de/ （选择 API `gl 3.3`, Profile `Core`）
- **GLM**: https://github.com/g-truc/glm
- **stb_image.h**: https://github.com/nothings/stb/blob/master/stb_image.h
- **Dear ImGui**（附加 HUD 库）: https://github.com/ocornut/imgui

---

## 四、贴图命名规范与自定义替换说明

程序启动时按以下固定文件名从 `textures/` 目录加载贴图（需为 **等距圆柱投影 Equirectangular**，宽高比 2:1）：

| 文件路径 | 对应天体 | 格式说明 |
| :--- | :--- | :--- |
| `textures/sun.jpg` | 太阳 | JPG/PNG (RGB) |
| `textures/mercury.jpg` | 水星 | JPG/PNG (RGB) |
| `textures/venus.jpg` | 金星 | JPG/PNG (RGB) |
| `textures/earth.jpg` | 地球 | JPG/PNG (RGB) |
| `textures/moon.jpg` | 月球 | JPG/PNG (RGB) |
| `textures/mars.jpg` | 火星 | JPG/PNG (RGB) |
| `textures/jupiter.jpg` | 木星 | JPG/PNG (RGB) |
| `textures/saturn.jpg` | 土星 | JPG/PNG (RGB) |
| `textures/uranus.jpg` | 天王星 | JPG/PNG (RGB) |
| `textures/neptune.jpg` | 海王星 | JPG/PNG (RGB) |
| `textures/saturn_ring.png` | 土星环 | PNG (带 Alpha 透明通道) |

> **纹理来源与许可声明**：当前 `textures/` 目录内置的全部 2K 行星与土星环贴图来自 [Solar System Scope Textures](https://www.solarsystemscope.com/textures/)（基于 NASA/ESA 探测数据制作，采用 **CC BY 4.0** 开源免费许可）。若某文件丢失，控制台会打印清晰的 `[Texture Error]` 报错路径并使用棋盘格回退纹理防止黑屏或崩溃。

---

## 五、交互快捷键一览

| 操作 | 功能 |
| :--- | :--- |
| **鼠标左键单击星球** | **Ray-Sphere 射线拾取**：高亮该星球，并在窗口标题栏、控制台与 HUD 同步显示中英文名称与天体参数 |
| **鼠标左键/右键拖动** | 自由旋转相机视角 |
| **鼠标滚轮** | 沿视线平滑推进/拉远视角 |
| `W / A / S / D` 或 方向键 | 相机前后左右平移（按住 `Shift` 加速） |
| `E / Q` 或 `PageUp / PageDown` | 相机垂直上升 / 下降 |
| `Space` | 暂停 / 继续天体公转与自转动画 |
| `[` / `]` | 减慢 / 加快模拟时间倍速 |
| `0` ~ `9` | 快捷选中对应天体（0太阳；1~9按轨道由内到外：1水星、2金星、3地球、4月球、5火星、6木星、7土星、8天王星、9海王星） |
| `F` | 视角一键聚焦到当前选中的天体 |
| `R` | 重置相机到默认全景俯视视角 |
| `G` / `O` / `B` / `H` | 分别开关：底部绿色网格 / 公转轨道线 / 深空星空 / HUD 控制面板 |
| `ESC` | 退出程序 |

---

## 六、运行效果展示

### 太阳系 3D 全景视图
![太阳系 3D 全景效果](images/overview.png)

### 鼠标射线拾取天体（选中地球）
![鼠标射线拾取地球效果](images/selected_earth.png)
