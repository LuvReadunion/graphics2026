#pragma once

#include <string>
#include <vector>

// 8 位 RGBA 图像数据（行优先，自上而下）。
struct Image {
    int width = 0;
    int height = 0;
    int channels = 4;
    std::vector<unsigned char> pixels;

    bool valid() const { return width > 0 && height > 0 && !pixels.empty(); }
};

// 轻量图像读写：只依赖 zlib，省去额外图像库的安装步骤。
// 支持 PNG（8 位灰度/RGB/灰度+Alpha/RGBA，非交错），保存时写 RGB/RGBA。
namespace ImageLoader {

bool loadPNG(const std::string& path, Image& out, std::string& error);

// 保存 PNG；channels 取 3(RGB) 或 4(RGBA)。用于把截图写入磁盘。
bool savePNG(const std::string& path, int width, int height, int channels,
             const unsigned char* pixels, std::string& error);

}  // namespace ImageLoader
