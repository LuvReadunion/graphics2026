
#include "texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>

GLuint loadTexture(const std::string& path)
{
    int width, height, channels;

    // 读取图片，统一转换为 RGB 三通道
    stbi_set_flip_vertically_on_load(0);

    unsigned char* data = stbi_load(
        path.c_str(),
        &width,
        &height,
        &channels,
        STBI_rgb
    );

    if (!data)
    {
        std::cerr << "Failed to load texture: "
                  << path << std::endl;

        return 0;
    }

    // 创建 OpenGL 纹理对象
    GLuint texture;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // 设置纹理环绕方式
    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    // 设置纹理过滤方式
    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR_MIPMAP_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    // 将图片上传到 GPU
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB8,
        width,
        height,
        0,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        data
    );

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    // 生成不同分辨率的纹理
    glGenerateMipmap(GL_TEXTURE_2D);

    // 释放 CPU 内存
    stbi_image_free(data);

    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout << "Texture loaded: "
              << path << " ("
              << width << " x "
              << height << ")"
              << std::endl;

    return texture;
}
