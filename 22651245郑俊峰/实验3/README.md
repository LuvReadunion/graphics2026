# 实验三 · 复杂三维模型显示

郑俊峰 · 22651245

程序使用 C11、Win32/WGL、OpenGL 和 GLSL。启动时从磁盘读取三层楼阁“望江阁”，包含 42,424 个位置顶点、32,510 个原始面和 70,452 个三角形。示例模型及配套材质为本实验制作。

## 运行

本机已编译的版本可双击 `build/Release/viewer.exe` 运行。移动程序时请保留与它同级的 `models` 和 `shaders` 目录。源码构建方法见下文。

| 操作 | 模型浏览 | 自由漫游 |
| --- | --- | --- |
| 鼠标左键拖动 | 绕模型中心旋转 | 原地环视 |
| 鼠标右键拖动 | 沿屏幕水平和竖直方向平移 | — |
| 滚轮 | 拉近或拉远 | 沿视线前进或后退 |
| Tab | 从当前视点进入漫游 | 返回进入前的模型视角 |
| W / S、A / D | — | 前进或后退、左右平移 |
| Q / E、Shift | — | 下降或上升、按住加速 |

- 按 `1`、`2`、`3` 分别开关暖色主光、冷色补光和后方点光源，右上角圆点表示当前状态。
- 按 `G` 切入示例楼阁的入口视角。拖动左键将视线放平，按 `W` 走近门廊，再向侧面环视。漫游采用自由相机，可穿过几何体。
- 按 `F` 叠加三角网格，按 `R` 恢复当前模型的默认视角和灯光，按 `Esc` 退出。
- 按 `O` 选择其他 OBJ，或将一个 OBJ 拖进窗口。加载失败时保留当前模型。

## 从源码构建

使用 Windows x64、Visual Studio 2026 的 C++ 桌面开发组件、Windows SDK、CMake 和支持 OpenGL 3.0 兼容功能的驱动。使用 Windows 自带库，启动和构建均可离线完成。

在 Developer PowerShell 中进入本目录运行。以下命令将构建输出放在独立目录，兼容中文源码路径。

```powershell
$src = (Get-Location).Path
$out = Join-Path $env:LOCALAPPDATA 'Graphics2026Lab3/build'
Push-Location $env:USERPROFILE
try {
    cmake -S $src -B $out -G "Visual Studio 18 2026" -A x64
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed' }
    cmake --build $out --config Release
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    & "$out\Release\viewer.exe"
} finally {
    Pop-Location
}
```

## 文件与格式

- `main.c` 管理窗口、WGL 上下文、键盘鼠标、文件选择和拖放。
- `obj.c` 按行解析 Wavefront OBJ。支持三角形、凸多边形、正负索引以及 `v`、`v/vt`、`v//vn`、`v/vt/vn` 面顶点写法。缺少法线时计算面法线。凹多边形请在导出前先三角化。
- `models/pavilion.obj` 和 `models/pavilion.mtl` 为示例资产。加载器读取同目录、文件名无空格的 MTL，使用 `Kd` 作为底色、`Ke` 估算自发光强度。纹理坐标仅校验索引，外部图片贴图不参与着色。无材质时使用默认灰蓝色。
- `scene.c` 负责相机、光栅化调用和线框显示。`shader.c` 管理 GLSL 与阴影贴图，`shaders/model.vert` 和 `shaders/model.frag` 完成空间变换和光照合成。`hud.c` 绘制中文标注，`viewer.h` 定义模块接口。
- 本目录的 `.gitignore` 为示例模型设置跟踪例外，避免仓库的 `*.obj` 编译文件规则漏掉模型。原理、运行截图和对照数据见[实验报告](实验报告.pdf)。
