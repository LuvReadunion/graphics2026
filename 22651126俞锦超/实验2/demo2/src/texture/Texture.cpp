#include "texture/Texture.h"

#include "texture/ImageLoader.h"

#include <algorithm>
#include <vector>

Texture::~Texture() {
    release();
}

Texture::Texture(Texture&& other) noexcept
    : mId(other.mId), mWidth(other.mWidth), mHeight(other.mHeight) {
    other.mId = 0;
    other.mWidth = 0;
    other.mHeight = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        release();
        mId = other.mId;
        mWidth = other.mWidth;
        mHeight = other.mHeight;
        other.mId = 0;
        other.mWidth = 0;
        other.mHeight = 0;
    }
    return *this;
}

void Texture::release() {
    if (mId != 0) {
        glDeleteTextures(1, &mId);
        mId = 0;
    }
    mWidth = 0;
    mHeight = 0;
}

bool Texture::loadFromFile(const std::string& path, bool repeat, std::string& error) {
    Image image;
    if (!ImageLoader::loadPNG(path, image, error)) {
        return false;
    }

    // PNG 自顶向下存储，而 OpenGL 纹理原点在左下角，这里翻转行序。
    const size_t rowBytes = static_cast<size_t>(image.width) * 4;
    std::vector<unsigned char> flipped(rowBytes * image.height);
    for (int y = 0; y < image.height; ++y) {
        const unsigned char* src = image.pixels.data() + static_cast<size_t>(y) * rowBytes;
        unsigned char* dst = flipped.data() + static_cast<size_t>(image.height - 1 - y) * rowBytes;
        std::copy(src, src + rowBytes, dst);
    }

    return upload(image.width, image.height, flipped.data(), repeat, /*srgb=*/true, error);
}

bool Texture::createSolid(const glm::vec4& color, std::string& error) {
    unsigned char rgba[4] = {
        static_cast<unsigned char>(glm::clamp(color.r, 0.0f, 1.0f) * 255.0f + 0.5f),
        static_cast<unsigned char>(glm::clamp(color.g, 0.0f, 1.0f) * 255.0f + 0.5f),
        static_cast<unsigned char>(glm::clamp(color.b, 0.0f, 1.0f) * 255.0f + 0.5f),
        static_cast<unsigned char>(glm::clamp(color.a, 0.0f, 1.0f) * 255.0f + 0.5f),
    };
    return upload(1, 1, rgba, /*repeat=*/false, /*srgb=*/false, error);
}

bool Texture::upload(int width, int height, const unsigned char* rgba, bool repeat,
                     bool srgb, std::string& error) {
    if (width <= 0 || height <= 0 || rgba == nullptr) {
        error = "纹理数据为空";
        return false;
    }

    release();
    glGenTextures(1, &mId);
    glBindTexture(GL_TEXTURE_2D, mId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // sRGB 纹理：采样时自动转到线性空间，与 GL_FRAMEBUFFER_SRGB 配合得到正确亮度。
    const GLint internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glGenerateMipmap(GL_TEXTURE_2D);

    const GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // 地面是斜视角的大平面，各向异性过滤能明显减少远处的模糊。
    if (GLEW_EXT_texture_filter_anisotropic) {
        GLfloat maxAniso = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(maxAniso, 8.0f));
    }

    glBindTexture(GL_TEXTURE_2D, 0);

    const GLenum glError = glGetError();
    if (glError != GL_NO_ERROR) {
        error = "上传纹理失败（GL 错误 " + std::to_string(glError) + "）";
        release();
        return false;
    }

    mWidth = width;
    mHeight = height;
    return true;
}

void Texture::bind(GLenum textureUnit) const {
    glActiveTexture(textureUnit);
    glBindTexture(GL_TEXTURE_2D, mId);
}
