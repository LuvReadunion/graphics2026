# 实验 2：太阳光照 + 图片纹理 + 鼠标选择

基于 GLFW + GLEW + OpenGL 3.3 Core + GLM 的第二次作业实现，视觉效果对应课件截图：
红色球体在太阳光下产生明暗与高光，右侧小球使用图片纹理映射，
地面为绿色网格。点击不同球体会高亮并显示名称。

默认启用的自定义着色器 [main.vert](src/shader/vertex/main.vert) / [main.frag](src/shader/fragment/main.frag)
实现**动漫化渲染（赛璐璐风格）**：三段式硬边明暗、量化硬边高光、受光侧轮廓光、
墨线描边与赛璐璐风格选中环。`src/shader/base/` 保留写实 Blinn-Phong 默认管线，任一 `main` 槽位为空时自动回退。

![动漫化渲染效果](docs/images/01_default.png)

按渲染顺序组织、以头文件为入口的详细代码讲解见 [代码运行逻辑.md](代码运行逻辑.md)。

## 功能对照

| 作业要求 | 实现位置 |
| --- | --- |
| 必选 1：光照，太阳为光源 | `src/lighting/`、`src/shader/base/base.frag`、`src/shader/fragment/main.frag` |
| 必选 2：使用图片进行纹理映射 | `src/texture/`、`assets/checker.png`、`assets/grid.png` |
| 可选 3：顶点/片段着色器自行实现光照 | `src/shader/base/base.vert`、`base.frag`（Blinn-Phong）与 `vertex/main.vert`、`fragment/main.frag`（动漫化赛璐璐渲染） |
| 可选 4：鼠标选择，点击不同球体显示不同名称 | `src/interaction/`、`src/main.cpp`、`src/ui/` |
| 动漫化渲染效果 | `src/shader/vertex/main.vert`、`src/shader/fragment/main.frag`（赛璐璐分色 + 硬边高光 + 轮廓光 + 墨线 + 选中环） |

## 构建与运行

依赖（Ubuntu / WSL）：

```bash
sudo apt install cmake g++ libglfw3-dev libglew-dev libglm-dev zlib1g-dev libgl1-mesa-dev
```

在 `demo1` 目录下构建，`build/` 与 `src/` 同级：

```bash
cmake -S . -B build
cmake --build build -j
./build/main
```

CMake 每次构建都会把 `src/shader` 和 `assets` 同步到 `build/`（`sync_resources` 目标），
因此只修改着色器后直接重新构建即可生效，从 `demo1` 或 `build/` 目录运行都能找到最新资源；
编译期也写入了源码目录的绝对路径作为兜底。

> WSLg 下启动时出现 `libEGL warning`、`ZINK: failed to choose pdev` 属于正常现象，
> 程序会回退到 llvmpipe 软件渲染。GLEW 可能报告 `NO_GLX_DISPLAY`，核心 GL 函数仍然
> 可用，程序已兼容该情况。

## 操作方式

| 操作 | 效果 |
| --- | --- |
| 按住左键拖动 | 环绕旋转相机 |
| 滚轮 | 推拉相机（缩放） |
| 左键单击球体 | 选中并显示名称（HUD + 球体上方标签 + 蓝色高亮环） |
| 左键单击空白处 | 取消选中，显示 `NONE` |
| `R` | 重置视角 |
| `Esc` | 退出 |

## 目录结构

```
demo1/
├── CMakeLists.txt
├── assets/                  # 运行时贴图（由 tools/gen_textures.py 生成）
│   ├── checker.png          # 球体棋盘格纹理
│   └── grid.png             # 地面绿色网格纹理
├── src/
│   ├── main.cpp             # 统一窗口、主循环、事件分发与交互编排
│   ├── interaction/         # 鼠标交互：环绕相机、拖拽/点击判定、射线拾取
│   ├── lighting/            # 太阳平行光参数与 uniform 上传
│   ├── texture/             # PNG 解码（zlib）与 OpenGL 纹理封装
│   ├── shader/              # GLSL 编译、着色器槽位回退
│   │   ├── base/            # 默认写实渲染管线（base.vert / base.frag）
│   │   ├── vertex/main.vert # 自定义顶点着色器：动漫化渲染
│   │   └── fragment/main.frag # 自定义片段着色器：赛璐璐分色 / 硬边高光 / 墨线
│   ├── scene/               # UV 球体 / 地面网格与场景物体
│   ├── render/              # 3D 绘制流程
│   └── ui/                  # 5x7 点阵字体 HUD 与名称标签
├── tools/gen_textures.py    # 纯 Python 生成贴图（无第三方依赖）
└── build/                   # cmake 生成（与 src 同级）
```

模块之间通过头文件暴露的小接口通信：`main.cpp` 负责把窗口事件分发给 `MouseController`，
把场景、光照、相机交给 `Renderer`；拾取只依赖 `Scene::pickTargets()` 返回的球体包围体，
UI 只依赖 `TextRenderer`，各模块不互相监听 GLFW 事件。

## 着色器替换机制

`src/shader/vertex/main.vert` 与 `src/shader/fragment/main.frag` 是替换渲染管线的槽位：

* **当前状态**：两个文件均已填写，实现动漫化赛璐璐渲染；启动日志会显示“自定义”，实际渲染走 `main` 管线；
* **文件不存在 / 内容为空 / 只有空白字符**：对应阶段自动使用 `src/shader/base/` 下的写实 Blinn-Phong 默认实现；
* **逐阶段独立判断**：例如只填写 `main.frag`，顶点阶段仍使用 `base.vert`；
* 两个槽位都为空时，整个程序就是 `base` 目录中的默认渲染管线。

启动日志会打印每个阶段实际使用的文件，便于确认。

### 着色器接口约定

默认管线与自定义动漫管线使用完全相同的接口（因此任一侧可以单独替换）：

**顶点属性**

| location | 名称 | 类型 |
| --- | --- | --- |
| 0 | `aPos` | `vec3` 模型空间位置 |
| 1 | `aNormal` | `vec3` 模型空间法线 |
| 2 | `aTexCoord` | `vec2` 纹理坐标 |

**uniform**

| 名称 | 类型 | 含义 |
| --- | --- | --- |
| `uModel` / `uView` / `uProjection` | `mat4` | 模型 / 观察 / 投影矩阵 |
| `uNormalMatrix` | `mat3` | 法线矩阵 |
| `uLightDir` | `vec3` | 太阳光**传播方向**（着色器内取反得到指向光源方向） |
| `uLightColor` | `vec3` | 太阳光颜色 |
| `uAmbient` | `vec3` | 环境光 |
| `uViewPos` | `vec3` | 相机世界坐标 |
| `uSpecularStrength` | `float` | 镜面高光强度 |
| `uBaseColor` | `vec3` | 无贴图时的物体颜色 |
| `uTexture` | `sampler2D` | 图片纹理（纹理单元 0） |
| `uUseTexture` | `bool` | 是否采样贴图 |
| `uHighlight` | `float` | 选中高亮强度（0/1） |

自定义着色器只要保持属性位置、uniform 名称和输出语义一致，即可无缝替换。
例如在 `main.frag` 中写自己的光照，可直接复用 `base.frag` 的 uniform 接口。

## 实现要点

* **动漫化渲染（main 管线）**：`main.frag` 在片段阶段完成赛璐璐着色：
  - 三段式硬边明暗（深阴影 / 阴影 / 受光，受光区再分顶部提亮），用 `fwidth(N·L)` 做抗锯齿过渡；
  - 硬边高光：`pow(max(N·H, 0), 72)` 量化成清晰的白色亮斑，仍受 `uSpecularStrength` 控制；
  - 墨线与轮廓光：用 `N·V` 划分轮廓带，再用 `fwidth(N)` 判定曲面，只在球体轮廓绘制深色墨线，不压黑平面地面；
  - 选中高亮：在墨线内侧绘制赛璐璐风格的蓝色环，由 `uHighlight` 控制；
  - 颜色在线性空间计算，输出交由 sRGB 帧缓冲转换。
* **写实默认管线（base）**：太阳作为无限远平行光，片段着色器计算
  `ambient + diffuse * max(N·L, 0) + specular * pow(max(N·H, 0), 48)`，
  背光面不产生高光；暗部叠加轻微天空色补光。
* **纹理**：`ImageLoader` 使用 zlib 自行解码 8 位 PNG（RGB/RGBA/灰度），
  `Texture` 负责上传、mipmap、重复/钳制环绕与各向异性过滤；纹理按 sRGB 上传，
  配合 `GL_FRAMEBUFFER_SRGB` 得到正确的亮度。
* **拾取**：点击时把窗口坐标反投影成世界射线，解析求解射线与球体交点，取最近命中；
  拖拽与点击用 4 像素阈值区分，避免旋转视角时误选。
* **名称显示**：内置 5x7 点阵字体图集，屏幕空间 HUD 显示操作说明与选中名称，
  并在选中球体上方投影绘制名称标签。

## 贴图生成

`assets/` 下的 PNG 由脚本生成，可重新执行：

```bash
python3 tools/gen_textures.py
```

脚本仅使用 Python 标准库（`zlib`、`struct`），生成 512x512 棋盘格球体贴图与
256x256 绿色网格地面贴图。

## 调试选项

```bash
# 渲染 4 帧后截图退出（便于检查画面）
./build/main --screenshot out.png

# 指定启动时选中的球体：0=红球，1=纹理球，-1=无
./build/main --select 1

# 模拟一次窗口坐标点击，走完整的鼠标拾取流程（可配合截图）
./build/main --click 494 380 --screenshot red.png
```
