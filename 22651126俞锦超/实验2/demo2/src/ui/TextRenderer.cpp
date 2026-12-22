#include "ui/TextRenderer.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cctype>
#include <cstddef>

namespace {

constexpr int kCellW = 6;   // 字形 5 列 + 1 列间距
constexpr int kCellH = 8;   // 字形 7 行 + 1 行间距
constexpr int kCols = 8;
constexpr int kRows = 6;
constexpr int kAtlasW = kCellW * kCols;  // 48
constexpr int kAtlasH = kCellH * kRows;  // 48

// 每个字形 7 行、每行低 5 位有效（高位在左）。顺序必须与 kGlyphChars 一致。
const unsigned char kGlyphs[][7] = {
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},  // A
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},  // B
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E},  // C
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},  // D
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},  // E
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},  // F
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F},  // G
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},  // H
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},  // I
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C},  // J
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},  // K
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},  // L
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11},  // M
    {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11},  // N
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},  // O
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},  // P
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D},  // Q
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},  // R
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E},  // S
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},  // T
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},  // U
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},  // V
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11},  // W
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},  // X
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04},  // Y
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F},  // Z
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},  // 0
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},  // 1
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},  // 2
    {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},  // 3
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},  // 4
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},  // 5
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E},  // 6
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},  // 7
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},  // 8
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},  // 9
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},  // 空格
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C},  // .
    {0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08},  // ,
    {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00},  // :
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00},  // -
    {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00},  // +
    {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10},  // /
    {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02},  // (
    {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08},  // )
};

const char kGlyphChars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,:-+/()";

const char* kUiVertexShader = R"(#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
uniform mat4 uProjection;
out vec2 vUV;
void main() {
    vUV = aUV;
    gl_Position = uProjection * vec4(aPos, 0.0, 1.0);
}
)";

const char* kUiFragmentShader = R"(#version 330 core
in vec2 vUV;
out vec4 FragColor;
uniform vec4 uColor;
uniform bool uUseTexture;
uniform sampler2D uTexture;
void main() {
    if (uUseTexture) {
        float alpha = texture(uTexture, vUV).r;
        if (alpha < 0.5) {
            discard;
        }
        FragColor = vec4(uColor.rgb, uColor.a);
    } else {
        FragColor = uColor;
    }
}
)";

}  // namespace

TextRenderer::~TextRenderer() {
    release();
}

void TextRenderer::release() {
    if (mVbo != 0) {
        glDeleteBuffers(1, &mVbo);
        mVbo = 0;
    }
    if (mVao != 0) {
        glDeleteVertexArrays(1, &mVao);
        mVao = 0;
    }
    if (mAtlas != 0) {
        glDeleteTextures(1, &mAtlas);
        mAtlas = 0;
    }
}

bool TextRenderer::init(std::string& error) {
    if (!mShader.loadFromSource(kUiVertexShader, kUiFragmentShader, error)) {
        return false;
    }

    // 把点阵字模烘焙进 R8 纹理图集。
    std::vector<unsigned char> atlas(static_cast<size_t>(kAtlasW) * kAtlasH, 0);
    const int glyphCount = static_cast<int>(sizeof(kGlyphs) / sizeof(kGlyphs[0]));
    for (int index = 0; index < glyphCount; ++index) {
        const int cellX = (index % kCols) * kCellW;
        const int cellY = (index / kCols) * kCellH;
        for (int row = 0; row < 7; ++row) {
            const unsigned char bits = kGlyphs[index][row];
            for (int col = 0; col < 5; ++col) {
                if (bits & (1u << (4 - col))) {
                    const size_t offset = static_cast<size_t>(cellY + row) * kAtlasW + (cellX + col);
                    atlas[offset] = 255;
                }
            }
        }
    }

    glGenTextures(1, &mAtlas);
    glBindTexture(GL_TEXTURE_2D, mAtlas);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, kAtlasW, kAtlasH, 0, GL_RED,
                 GL_UNSIGNED_BYTE, atlas.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenVertexArrays(1, &mVao);
    glGenBuffers(1, &mVbo);
    glBindVertexArray(mVao);
    glBindBuffer(GL_ARRAY_BUFFER, mVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex),
                          reinterpret_cast<void*>(offsetof(UiVertex, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex),
                          reinterpret_cast<void*>(offsetof(UiVertex, u)));
    glBindVertexArray(0);

    return true;
}

void TextRenderer::begin(int framebufferWidth, int framebufferHeight) {
    mWidth = framebufferWidth;
    mHeight = framebufferHeight;

    glViewport(0, 0, mWidth, mHeight);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // UI 颜色按作者意图直接显示，不做线性->sRGB 转换。
    glDisable(GL_FRAMEBUFFER_SRGB);

    mProjection = glm::ortho(0.0f, static_cast<float>(mWidth),
                             static_cast<float>(mHeight), 0.0f, -1.0f, 1.0f);

    mShader.use();
    mShader.setMat4("uProjection", mProjection);
    mShader.setInt("uTexture", 0);
}

void TextRenderer::end() {
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}

int TextRenderer::glyphIndex(char c) const {
    const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    const int count = static_cast<int>(sizeof(kGlyphChars) - 1);
    for (int i = 0; i < count; ++i) {
        if (kGlyphChars[i] == upper) {
            return i;
        }
    }
    // 未知字符按空格处理（空格在字符表中的索引固定为 36）。
    return 36;
}

float TextRenderer::textWidth(const std::string& text, float scale) const {
    return static_cast<float>(text.size()) * kCellW * scale;
}

float TextRenderer::textHeight(float scale) const {
    return static_cast<float>(kCellH) * scale;
}

void TextRenderer::drawText(float x, float y, float scale, const std::string& text,
                            const glm::vec4& color, bool shadow) {
    if (text.empty()) {
        return;
    }
    if (shadow) {
        drawTextInternal(x + 2.0f, y + 2.0f, scale, text, glm::vec4(0.0f, 0.0f, 0.0f, 0.55f));
    }
    drawTextInternal(x, y, scale, text, color);
}

void TextRenderer::drawTextInternal(float x, float y, float scale, const std::string& text,
                                    const glm::vec4& color) {
    std::vector<UiVertex> vertices;
    vertices.reserve(text.size() * 6);

    const float cellW = kCellW * scale;
    const float cellH = kCellH * scale;

    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == ' ') {
            continue;
        }
        const int index = glyphIndex(c);
        const int cellX = index % kCols;
        const int cellY = index / kCols;
        const float u0 = static_cast<float>(cellX * kCellW) / kAtlasW;
        const float v0 = static_cast<float>(cellY * kCellH) / kAtlasH;
        const float u1 = static_cast<float>((cellX + 1) * kCellW) / kAtlasW;
        const float v1 = static_cast<float>((cellY + 1) * kCellH) / kAtlasH;

        const float px = x + static_cast<float>(i) * cellW;
        const float py = y;

        const UiVertex topLeft{px, py, u0, v0};
        const UiVertex topRight{px + cellW, py, u1, v0};
        const UiVertex bottomRight{px + cellW, py + cellH, u1, v1};
        const UiVertex bottomLeft{px, py + cellH, u0, v1};

        vertices.push_back(topLeft);
        vertices.push_back(topRight);
        vertices.push_back(bottomRight);
        vertices.push_back(topLeft);
        vertices.push_back(bottomRight);
        vertices.push_back(bottomLeft);
    }

    if (vertices.empty()) {
        return;
    }

    mShader.setBool("uUseTexture", true);
    mShader.setVec4("uColor", color);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mAtlas);
    drawVertices(vertices);
}

void TextRenderer::drawRect(float x, float y, float width, float height, const glm::vec4& color) {
    const UiVertex topLeft{x, y, 0.0f, 0.0f};
    const UiVertex topRight{x + width, y, 0.0f, 0.0f};
    const UiVertex bottomRight{x + width, y + height, 0.0f, 0.0f};
    const UiVertex bottomLeft{x, y + height, 0.0f, 0.0f};

    std::vector<UiVertex> vertices = {
        topLeft, topRight, bottomRight, topLeft, bottomRight, bottomLeft,
    };

    mShader.setBool("uUseTexture", false);
    mShader.setVec4("uColor", color);
    drawVertices(vertices);
}

void TextRenderer::drawVertices(const std::vector<UiVertex>& vertices) {
    glBindVertexArray(mVao);
    glBindBuffer(GL_ARRAY_BUFFER, mVbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(UiVertex)),
                 vertices.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
    glBindVertexArray(0);
}
