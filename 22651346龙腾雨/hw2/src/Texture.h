#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <stb_image.h>

#include "Shader.h"

#include <iostream>
#include <string>
#include <vector>

/**
 * 纹理加载工具（基于 stb_image.h）
 * - 自动启用垂直翻转，使图片顶部对应球体北极 (v=1)，避免贴图上下颠倒
 * - 经度方向使用 GL_REPEAT 实现无缝拼接，纬度方向使用 GL_CLAMP_TO_EDGE 防止极点渗色
 * - 加载失败时输出清晰错误提示并生成棋盘格回退纹理，确保程序稳健运行
 */
inline GLuint createFallbackTexture(const glm::vec3& fallbackColor)
{
    constexpr int W = 64;
    constexpr int H = 64;
    std::vector<unsigned char> pixels(W * H * 3);
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            bool checker = (((x / 8) + (y / 8)) % 2) == 0;
            float scale = checker ? 1.0f : 0.45f;
            int idx = (y * W + x) * 3;
            pixels[idx + 0] = static_cast<unsigned char>(glm::clamp(fallbackColor.r * scale, 0.0f, 1.0f) * 255.0f);
            pixels[idx + 1] = static_cast<unsigned char>(glm::clamp(fallbackColor.g * scale, 0.0f, 1.0f) * 255.0f);
            pixels[idx + 2] = static_cast<unsigned char>(glm::clamp(fallbackColor.b * scale, 0.0f, 1.0f) * 255.0f);
        }
    }

    GLuint texID = 0;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texID;
}

inline GLuint loadTexture2D(const std::string& relativePath,
                            const glm::vec3& fallbackColor = glm::vec3(0.85f, 0.25f, 0.85f),
                            bool clampS = false)
{
    std::string resolvedPath = resolveAssetPath(relativePath);

    // 关键：OpenGL 纹理原点在左下角，而常见图片原点在左上角，必须垂直翻转以匹配球体 UV
    stbi_set_flip_vertically_on_load(true);

    int width = 0, height = 0, nrChannels = 0;
    unsigned char* data = stbi_load(resolvedPath.c_str(), &width, &height, &nrChannels, 0);

    if (!data) {
        std::cerr << "[Texture Error] 无法加载贴图文件: \"" << relativePath << "\"" << std::endl;
        std::cerr << "  -> 原因: " << (stbi_failure_reason() ? stbi_failure_reason() : "文件不存在或格式损坏") << std::endl;
        std::cerr << "  -> 请确认贴图已按命名规范放入 textures/ 目录。"
                  << std::endl;
        return createFallbackTexture(fallbackColor);
    }

    GLenum format = GL_RGB;
    GLenum internalFormat = GL_RGB;
    if (nrChannels == 1) {
        format = GL_RED;
        internalFormat = GL_RED;
    } else if (nrChannels == 3) {
        format = GL_RGB;
        internalFormat = GL_RGB;
    } else if (nrChannels == 4) {
        format = GL_RGBA;
        internalFormat = GL_RGBA;
    }

    GLuint texID = 0;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    // 防止宽度非 4 字节对齐的贴图发生错位
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    // 球体贴图：S (经度) 使用 GL_REPEAT 保证 0°/360° 接缝过渡自然；T (纬度) 使用 CLAMP_TO_EDGE 防止极点瑕疵
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, clampS ? GL_CLAMP_TO_EDGE : GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
    std::cout << "[Texture OK] 已加载贴图: " << resolvedPath
              << " (" << width << "x" << height << ", " << nrChannels << "ch)" << std::endl;
    return texID;
}
