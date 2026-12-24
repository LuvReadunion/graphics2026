# 计算机动画与人机交互 · 实验一、二

刘明易　22651095　｜　[查看实验报告 PDF](实验报告.pdf)

## 编译与运行

在 Windows x64 上安装 MinGW-w64，将其 `bin` 目录加入 PATH。测试使用 GCC 12.2.0、C11 和支持 OpenGL 2.1 兼容模式及 GLSL 1.20 的显卡驱动。

在仓库根目录打开 PowerShell，先进入个人目录。两份程序可以独立编译，图片已嵌入实验二源码，无需下载纹理包。

```powershell
cd .\22651095刘明易
gcc --version
```

### 实验一 · 正方形与四旋翼

[Lab1.c](Lab1/Lab1.c) 启动后先显示正方形，**按 Tab 切换到四旋翼**。

```powershell
gcc -std=c11 -O2 .\Lab1\Lab1.c -o Lab1.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32
.\Lab1.exe
```

![四旋翼悬停、旋翼转动和视角变化](Lab1/rotor.gif)

| 操作 | 效果 |
| --- | --- |
| Tab | 在正方形和四旋翼之间切换 |
| 空格 | 正方形界面切换 Hello World，四旋翼界面暂停或继续 |
| F | 固定或恢复旋翼，机身仍可起伏 |
| 左键拖动、滚轮 | 旋转视角、缩放 |
| R、Esc | 复位当前演示、退出程序 |

![正方形与 Hello World 切换](Lab1/square.gif)

### 实验二 · 日地月系统

[Lab2.c](Lab2/Lab2.c) 使用太阳中心作为点光源。可以先按空格暂停，再逐个单击天体查看名称。

```powershell
gcc -std=c11 -O2 .\Lab2\Lab2.c -o Lab2.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32 -lole32 -luuid -lwindowscodecs -lshlwapi -lcrypt32
.\Lab2.exe
```

![日地月点选、公转、日食和月食演示](Lab2/orbit.gif)

| 操作 | 效果 |
| --- | --- |
| 单击球体、单击空白 | 显示天体名称、取消选择 |
| E | 依次切换日食、月食和正常运行 |
| 空格 | 暂停或继续 |
| 左键拖动、滚轮 | 旋转视角、缩放 |
| R、Esc | 恢复初始状态、退出程序 |

如果 PowerShell 找不到 `gcc`，检查 PATH 后重新打开终端。如果实验二提示缺少 OpenGL 函数，请检查显卡驱动。两条编译命令的链接库参数要保留在源文件之后。

太阳纹理由噪声生成。地球日景、夜景及月球纹理取自 [Three.js 示例贴图](https://github.com/mrdoob/three.js/tree/dev/examples/textures/planets)，缩小并转成 JPEG 后嵌入源码。
