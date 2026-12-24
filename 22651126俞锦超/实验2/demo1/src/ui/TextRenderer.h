#pragma once

#include "shader/Shader.h"

#include <GL/glew.h>

#include <glm/glm.hpp>

#include <string>
#include <vector>

// 极简 2D 文本渲染器：内置 5x7 点阵字体，无需额外的 freetype 依赖。
// 只用于 HUD 和选中物体的名称标签，坐标系为屏幕像素、左上角原点。
class TextRenderer {
public:
    TextRenderer() = default;
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    bool init(std::string& error);

    // 每帧在绘制 UI 之前调用，设置正交投影与混合状态。
    void begin(int framebufferWidth, int framebufferHeight);
    void end();

    // scale 是一个字体像素对应多少屏幕像素。
    void drawText(float x, float y, float scale, const std::string& text,
                  const glm::vec4& color, bool shadow = true);

    // 纯色矩形，用作文本背景板。
    void drawRect(float x, float y, float width, float height, const glm::vec4& color);

    float textWidth(const std::string& text, float scale) const;
    float textHeight(float scale) const;

private:
    struct UiVertex {
        float x;
        float y;
        float u;
        float v;
    };

    int glyphIndex(char c) const;
    void drawTextInternal(float x, float y, float scale, const std::string& text,
                          const glm::vec4& color);
    void drawVertices(const std::vector<UiVertex>& vertices);
    void release();

    Shader mShader;
    GLuint mVao = 0;
    GLuint mVbo = 0;
    GLuint mAtlas = 0;
    glm::mat4 mProjection{1.0f};
    int mWidth = 0;
    int mHeight = 0;
};
