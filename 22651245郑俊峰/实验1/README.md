# 实验一 · 三维图形绘制与交互

郑俊峰 · 22651245

## 构建

使用 Windows x64、Visual Studio 2026 的 C++ 桌面开发工具、Windows SDK 和 CMake。OpenGL 由 Windows 提供。请在 Developer PowerShell 中进入本目录，执行：

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
.\build\Release\demo1.exe
.\build\Release\demo2.exe
```

## 运行

- **Demo 1** 在 640 × 480 的初始客户区内绘制白色正方形。拖动窗口边缘可检查图形是否保持居中和等比。
- **Demo 2** 显示由四层六边形轮廓和一个顶点构成的六棱信标。

| 操作 | 效果 |
| --- | --- |
| 左键拖动 | 水平拖动改变偏航角，垂直拖动改变俯仰角 |
| 滚轮 | 调整观察距离 |
| W | 切换可见的面片边线 |
| R | 恢复初始视角、距离和实心显示 |
| Esc | 关闭当前窗口 |

[实验报告](实验报告.pdf)包含网格构造、投影处理和运行结果。
