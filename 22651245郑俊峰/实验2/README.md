# 实验二 · 日地月系统

郑俊峰 · 22651245

用 C11、Win32/WGL、OpenGL 和 GLSL 绘制太阳、地球和月球。太阳球心为点光源，地球白昼、夜灯和云层分别采样。程序从本地文件读取图片和着色器。天体半径、轨道距离与运动速度按演示需要缩放。

## 编译运行

Windows x64，安装 Visual Studio 2026 的 C++ 桌面开发工具、Windows SDK、CMake 和支持 OpenGL 3.0 兼容功能的显卡驱动。项目使用 Windows Imaging Component 解码 JPEG。

在 Visual Studio 的 Developer PowerShell 中进入本目录，执行以下命令。使用独立的英文构建路径，避开部分 Visual Studio 自带 CMake 在中文工作目录下提前退出的问题。

```powershell
$src = (Get-Location).Path
$out = Join-Path $env:LOCALAPPDATA 'Graphics2026Lab2/build'
Push-Location $env:USERPROFILE
try {
    cmake -S $src -B $out -G "Visual Studio 18 2026" -A x64
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed' }
    cmake --build $out --config Release
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    & "$out\Release\solar.exe"
} finally {
    Pop-Location
}
```

CMake 会将 `shaders` 和 `textures` 复制到可执行文件旁。移动程序时请一起复制这两个文件夹。

## 演示

默认暂停，地球上方显示当前选中的名称。按 `L` 对比地球昼夜，再按 `L` 恢复。按 `T` 切换为纯色材质，仍能观察朝向太阳的一侧更亮。用鼠标依次单击太阳、地球和月球，检查中文标注随选取目标移动。

| 操作 | 效果 |
| --- | --- |
| 单击球体 | 选中最近的可见球面，显示天体名称 |
| 左键拖动、滚轮 | 旋转视角、缩放画面 |
| 空格 | 播放或暂停自转和公转 |
| L / T / O | 分别切换光照、图片纹理、轨道辅助线 |
| R / Esc | 恢复初始状态、退出程序 |

## 源码与资源

- `main.c` 创建 Win32 窗口和 WGL 上下文，处理输入和动画计时。
- `scene.c` 生成经纬球网格，更新天体位置，绘制场景并处理射线拾取。
- `resources.c` 通过 WIC 读取 JPEG，编译链接 GLSL，绑定纹理和光照参数。
- `shaders/sphere.vert` 与 `shaders/sphere.frag` 实现顶点变换和逐片元光照。
- `hud.c` 和 `solar.h` 提供中文标注与模块接口。运行结果见[实验报告](实验报告.pdf)。

## 图片署名

五张 2048 × 1024 等距圆柱投影贴图来自 [Solar System Scope / INOVE](https://www.solarsystemscope.com/textures/)，采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 授权。原始 JPEG 文件仅去掉文件名中的 `2k_` 前缀。程序在渲染时对颜色、光照与云层进行合成。

[太阳](https://www.solarsystemscope.com/textures/download/2k_sun.jpg) · [地球日间](https://www.solarsystemscope.com/textures/download/2k_earth_daymap.jpg) · [地球夜间](https://www.solarsystemscope.com/textures/download/2k_earth_nightmap.jpg) · [地球云层](https://www.solarsystemscope.com/textures/download/2k_earth_clouds.jpg) · [月球](https://www.solarsystemscope.com/textures/download/2k_moon.jpg)
