#include "texture/ImageLoader.h"

#include <zlib.h>

#include <cstdio>
#include <cstring>
#include <fstream>

namespace {

unsigned int readBigEndian32(const unsigned char* p) {
    return (static_cast<unsigned int>(p[0]) << 24) |
           (static_cast<unsigned int>(p[1]) << 16) |
           (static_cast<unsigned int>(p[2]) << 8) |
           static_cast<unsigned int>(p[3]);
}

int paethPredictor(int left, int up, int upLeft) {
    int p = left + up - upLeft;
    int pa = p > left ? p - left : left - p;
    int pb = p > up ? p - up : up - p;
    int pc = p > upLeft ? p - upLeft : upLeft - p;
    if (pa <= pb && pa <= pc) {
        return left;
    }
    return pb <= pc ? up : upLeft;
}

// 把 PNG 的扫描线反滤波为连续像素。
bool unfilter(const std::vector<unsigned char>& raw, int width, int height, int bpp,
              std::vector<unsigned char>& decoded, std::string& error) {
    const size_t stride = static_cast<size_t>(width) * bpp;
    decoded.assign(stride * height, 0);

    for (int y = 0; y < height; ++y) {
        const unsigned char* in = raw.data() + static_cast<size_t>(y) * (stride + 1);
        const int filter = *in++;
        unsigned char* row = decoded.data() + static_cast<size_t>(y) * stride;
        const unsigned char* prev = y > 0 ? decoded.data() + static_cast<size_t>(y - 1) * stride : nullptr;

        for (size_t x = 0; x < stride; ++x) {
            const int left = x >= static_cast<size_t>(bpp) ? row[x - bpp] : 0;
            const int up = prev ? prev[x] : 0;
            const int upLeft = (prev && x >= static_cast<size_t>(bpp)) ? prev[x - bpp] : 0;

            int value = 0;
            switch (filter) {
                case 0: value = in[x]; break;
                case 1: value = in[x] + left; break;
                case 2: value = in[x] + up; break;
                case 3: value = in[x] + ((left + up) >> 1); break;
                case 4: value = in[x] + paethPredictor(left, up, upLeft); break;
                default:
                    error = "PNG 使用了不支持的滤波类型: " + std::to_string(filter);
                    return false;
            }
            row[x] = static_cast<unsigned char>(value & 0xFF);
        }
    }
    return true;
}

void appendBigEndian32(std::vector<unsigned char>& buffer, unsigned int value) {
    buffer.push_back(static_cast<unsigned char>((value >> 24) & 0xFF));
    buffer.push_back(static_cast<unsigned char>((value >> 16) & 0xFF));
    buffer.push_back(static_cast<unsigned char>((value >> 8) & 0xFF));
    buffer.push_back(static_cast<unsigned char>(value & 0xFF));
}

void writeChunk(std::vector<unsigned char>& out, const char type[4],
                const std::vector<unsigned char>& data) {
    appendBigEndian32(out, static_cast<unsigned int>(data.size()));
    std::vector<unsigned char> body;
    body.insert(body.end(), type, type + 4);
    body.insert(body.end(), data.begin(), data.end());
    out.insert(out.end(), body.begin(), body.end());
    unsigned int crc = static_cast<unsigned int>(
        crc32(0L, reinterpret_cast<const Bytef*>(body.data()), static_cast<uInt>(body.size())));
    appendBigEndian32(out, crc);
}

}  // namespace

namespace ImageLoader {

bool loadPNG(const std::string& path, Image& out, std::string& error) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        error = "无法打开纹理图片: " + path;
        return false;
    }
    std::vector<unsigned char> fileData((std::istreambuf_iterator<char>(file)),
                                        std::istreambuf_iterator<char>());

    static const unsigned char signature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (fileData.size() < 8 || std::memcmp(fileData.data(), signature, 8) != 0) {
        error = "不是有效的 PNG 文件: " + path;
        return false;
    }

    int width = 0;
    int height = 0;
    int bitDepth = 0;
    int colorType = 0;
    int interlace = 0;
    std::vector<unsigned char> idat;

    size_t offset = 8;
    while (offset + 12 <= fileData.size()) {
        const unsigned int length = readBigEndian32(fileData.data() + offset);
        const unsigned char* typePtr = fileData.data() + offset + 4;
        const unsigned char* dataPtr = fileData.data() + offset + 8;
        if (offset + 12 + length > fileData.size()) {
            error = "PNG 数据块越界: " + path;
            return false;
        }

        if (std::memcmp(typePtr, "IHDR", 4) == 0 && length >= 13) {
            width = static_cast<int>(readBigEndian32(dataPtr));
            height = static_cast<int>(readBigEndian32(dataPtr + 4));
            bitDepth = dataPtr[8];
            colorType = dataPtr[9];
            interlace = dataPtr[12];
        } else if (std::memcmp(typePtr, "IDAT", 4) == 0) {
            idat.insert(idat.end(), dataPtr, dataPtr + length);
        } else if (std::memcmp(typePtr, "IEND", 4) == 0) {
            break;
        }
        offset += 12 + length;
    }

    if (width <= 0 || height <= 0 || idat.empty()) {
        error = "PNG 缺少 IHDR/IDAT 数据: " + path;
        return false;
    }
    if (bitDepth != 8) {
        error = "仅支持 8 位 PNG: " + path;
        return false;
    }
    if (interlace != 0) {
        error = "不支持交错 PNG: " + path;
        return false;
    }

    int srcChannels = 0;
    switch (colorType) {
        case 0: srcChannels = 1; break;  // 灰度
        case 2: srcChannels = 3; break;  // RGB
        case 4: srcChannels = 2; break;  // 灰度 + Alpha
        case 6: srcChannels = 4; break;  // RGBA
        default:
            error = "不支持的 PNG 颜色类型: " + std::to_string(colorType);
            return false;
    }

    const size_t expected = static_cast<size_t>(height) * (1 + static_cast<size_t>(width) * srcChannels);
    std::vector<unsigned char> raw(expected);
    uLongf destLen = static_cast<uLongf>(expected);
    const int zresult = uncompress(raw.data(), &destLen, idat.data(), static_cast<uLong>(idat.size()));
    if (zresult != Z_OK || destLen != expected) {
        error = "PNG 解压失败: " + path;
        return false;
    }

    std::vector<unsigned char> decoded;
    if (!unfilter(raw, width, height, srcChannels, decoded, error)) {
        return false;
    }

    // 统一转换成 RGBA，纹理上传时无需再分支。
    out.width = width;
    out.height = height;
    out.channels = 4;
    out.pixels.assign(static_cast<size_t>(width) * height * 4, 255);
    for (int y = 0; y < height; ++y) {
        const unsigned char* src = decoded.data() + static_cast<size_t>(y) * width * srcChannels;
        unsigned char* dst = out.pixels.data() + static_cast<size_t>(y) * width * 4;
        for (int x = 0; x < width; ++x) {
            const unsigned char* s = src + static_cast<size_t>(x) * srcChannels;
            unsigned char* d = dst + static_cast<size_t>(x) * 4;
            switch (srcChannels) {
                case 1:
                    d[0] = d[1] = d[2] = s[0];
                    d[3] = 255;
                    break;
                case 2:
                    d[0] = d[1] = d[2] = s[0];
                    d[3] = s[1];
                    break;
                case 3:
                    d[0] = s[0];
                    d[1] = s[1];
                    d[2] = s[2];
                    d[3] = 255;
                    break;
                case 4:
                    d[0] = s[0];
                    d[1] = s[1];
                    d[2] = s[2];
                    d[3] = s[3];
                    break;
            }
        }
    }
    return true;
}

bool savePNG(const std::string& path, int width, int height, int channels,
             const unsigned char* pixels, std::string& error) {
    if (width <= 0 || height <= 0 || (channels != 3 && channels != 4) || pixels == nullptr) {
        error = "savePNG 参数无效";
        return false;
    }

    // filter=0 的原始扫描线
    std::vector<unsigned char> raw;
    raw.reserve(static_cast<size_t>(height) * (1 + static_cast<size_t>(width) * channels));
    for (int y = 0; y < height; ++y) {
        raw.push_back(0);
        const unsigned char* row = pixels + static_cast<size_t>(y) * width * channels;
        raw.insert(raw.end(), row, row + static_cast<size_t>(width) * channels);
    }

    uLongf compressedSize = compressBound(static_cast<uLong>(raw.size()));
    std::vector<unsigned char> compressed(compressedSize);
    if (compress2(compressed.data(), &compressedSize, raw.data(), static_cast<uLong>(raw.size()), 6) != Z_OK) {
        error = "PNG 压缩失败: " + path;
        return false;
    }
    compressed.resize(compressedSize);

    std::vector<unsigned char> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};

    std::vector<unsigned char> ihdr;
    appendBigEndian32(ihdr, static_cast<unsigned int>(width));
    appendBigEndian32(ihdr, static_cast<unsigned int>(height));
    ihdr.push_back(8);                                   // bit depth
    ihdr.push_back(channels == 4 ? 6 : 2);               // color type
    ihdr.push_back(0);                                   // compression
    ihdr.push_back(0);                                   // filter
    ihdr.push_back(0);                                   // interlace
    writeChunk(png, "IHDR", ihdr);
    writeChunk(png, "IDAT", compressed);
    writeChunk(png, "IEND", {});

    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        error = "无法写入文件: " + path;
        return false;
    }
    file.write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
    if (!file) {
        error = "写入 PNG 失败: " + path;
        return false;
    }
    return true;
}

}  // namespace ImageLoader
