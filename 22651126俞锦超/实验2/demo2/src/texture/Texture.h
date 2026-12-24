#pragma once

#include <GL/glew.h>

#include <glm/glm.hpp>

#include <string>

// OpenGL 2D 纹理的 RAII 封装：负责图片解码、上传、过滤/环绕参数与 mipmap。
// 纹理坐标约定为 (0,0) 在图片左下角，因此上传时会翻转 PNG 的行顺序。
class Texture {
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    // 从图片文件创建纹理；repeat 为 true 时使用 GL_REPEAT（地面平铺）。
    bool loadFromFile(const std::string& path, bool repeat, std::string& error);

    // 创建 1x1 纯色纹理，供“不使用贴图”的物体绑定，避免采样器为空。
    bool createSolid(const glm::vec4& color, std::string& error);

    void bind(GLenum textureUnit) const;

    GLuint id() const { return mId; }
    int width() const { return mWidth; }
    int height() const { return mHeight; }
    bool valid() const { return mId != 0; }

private:
    bool upload(int width, int height, const unsigned char* rgba, bool repeat,
                bool srgb, std::string& error);
    void release();

    GLuint mId = 0;
    int mWidth = 0;
    int mHeight = 0;
};
