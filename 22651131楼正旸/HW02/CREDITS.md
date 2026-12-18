# 资源与署名

## 天体图片

来自 [Solar System Scope · Solar Textures](https://www.solarsystemscope.com/textures/)（INOVE），采用 [Creative Commons Attribution 4.0 International](https://creativecommons.org/licenses/by/4.0/) 许可。工程使用原始 2K 图片，文件名去掉了 `2k_` 前缀。运行时由着色器进行色调调整、图层混合、光照和背景星点叠加。

| 文件 | 用途 |
| --- | --- |
| [sun.jpg](https://www.solarsystemscope.com/textures/download/2k_sun.jpg) | 太阳表面 |
| [earth_daymap.jpg](https://www.solarsystemscope.com/textures/download/2k_earth_daymap.jpg) | 地球底色 |
| [earth_nightmap.jpg](https://www.solarsystemscope.com/textures/download/2k_earth_nightmap.jpg) | 夜间灯光 |
| [earth_clouds.jpg](https://www.solarsystemscope.com/textures/download/2k_earth_clouds.jpg) | 云层 |
| [earth_specular_map.tif](https://www.solarsystemscope.com/textures/download/2k_earth_specular_map.tif) | 海面反光掩码 |
| [moon.jpg](https://www.solarsystemscope.com/textures/download/2k_moon.jpg) | 月面 |
| [stars_milky_way.jpg](https://www.solarsystemscope.com/textures/download/2k_stars_milky_way.jpg) | 星空背景 |

## 运行库

[GLFW](https://www.glfw.org/) 提供窗口、输入与 OpenGL 上下文。构建时链接本机安装的 GLFW。图像解码、文字和向量运算使用 macOS 系统框架。
