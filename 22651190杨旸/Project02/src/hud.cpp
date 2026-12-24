#include "hud.h"

#include <glad/gl.h>
#include "stb_easy_font.h"

#include <vector>
#include <iostream>
#include <cstddef>

GLuint compileShader(GLenum type, const char* source);

namespace {

    GLuint hudVAO = 0;
    GLuint hudVBO = 0;
    GLuint hudProgram = 0;

    struct Color {
        float r, g, b, a;
    };

    struct Vertex {
        float x, y;
        float r, g, b, a;
    };

    struct FontVertex {
        float x, y, z;
        unsigned char color[4];
    };

    std::vector<Vertex> vertices;

    const Color background = {0.045f, 0.075f, 0.12f, 0.90f};
    const Color white = {0.87f, 0.91f, 0.96f, 1.0f};
    const Color muted = {0.65f, 0.73f, 0.83f, 1.0f};
    const Color cyan = {0.35f, 0.83f, 1.0f, 1.0f};

    void push(float x, float y, Color c) {
        vertices.push_back({
            x, y, c.r, c.g, c.b, c.a
        });
    }

    void addRect(
        float x, float y,
        float w, float h,
        Color c
    ) {
        push(x, y, c);
        push(x + w, y, c);
        push(x + w, y + h, c);

        push(x, y, c);
        push(x + w, y + h, c);
        push(x, y + h, c);
    }

    void addText(
        float x, float y,
        std::string text,
        float scale,
        Color color
    ) {
        FontVertex buffer[4096];

        int quads = stb_easy_font_print(
            0.0f, 0.0f,
            text.data(),
            nullptr,
            buffer,
            sizeof(buffer)
        );

        const int order[] = {0, 1, 2, 0, 2, 3};

        for (int q = 0; q < quads; ++q) {
            for (int index : order) {
                FontVertex& v = buffer[q * 4 + index];

                push(
                    x + v.x * scale,
                    y + v.y * scale,
                    color
                );
            }
        }
    }
}

bool initHUD() {

    const char* vertexSource = R"(
        #version 330 core

        layout(location = 0) in vec2 aPosition;
        layout(location = 1) in vec4 aColor;

        uniform vec2 screenSize;

        out vec4 Color;

        void main() {
            vec2 ndc;

            ndc.x =
                aPosition.x / screenSize.x * 2.0 - 1.0;

            ndc.y =
                1.0 - aPosition.y / screenSize.y * 2.0;

            gl_Position = vec4(ndc, 0.0, 1.0);

            Color = aColor;
        }
    )";

    const char* fragmentSource = R"(
        #version 330 core

        in vec4 Color;
        out vec4 FragColor;

        void main() {
            FragColor = Color;
        }
    )";

    GLuint vs = compileShader(
        GL_VERTEX_SHADER, vertexSource
    );

    GLuint fs = compileShader(
        GL_FRAGMENT_SHADER, fragmentSource
    );

    hudProgram = glCreateProgram();

    glAttachShader(hudProgram, vs);
    glAttachShader(hudProgram, fs);
    glLinkProgram(hudProgram);

    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint success;

    glGetProgramiv(
        hudProgram, GL_LINK_STATUS, &success
    );

    if (!success) {
        glDeleteProgram(hudProgram);
        hudProgram = 0;
        return false;
    }

    glGenVertexArrays(1, &hudVAO);
    glGenBuffers(1, &hudVBO);

    glBindVertexArray(hudVAO);
    glBindBuffer(GL_ARRAY_BUFFER, hudVBO);

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        sizeof(Vertex), nullptr
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 4, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, r))
    );

    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    std::cout << "HUD initialized\n";

    return true;
}

void drawHUD(
    const std::string& selectedName,
    bool paused,
    int windowWidth,
    int windowHeight
) {
    if (hudProgram == 0 ||
        windowWidth < 280 ||
        windowHeight <= 0) {
        return;
    }

    vertices.clear();

    // 操作说明面板
    addRect(14, 14, 240, 215, background);

    addText(28, 28, "CONTROLS", 1.5f, white);

    const char* controls[] = {
        "Left click: Select body",
        "Right drag: Orbit camera",
        "Scroll: Zoom",
        "Arrow keys: Rotate view",
        "Space: Pause / Resume",
        "R: Reset view",
        "1 / 2: Wireframe / Solid",
        "Esc: Exit"
    };

    for (int i = 0; i < 8; ++i) {
        addText(
            28, 54 + i * 20,
            controls[i], 1.1f, muted
        );
    }

    // 天体信息面板
    float panelX = windowWidth - 234.0f;
    float panelY = 14.0f;

    if (windowWidth < 510) {
        panelX = 14.0f;
        panelY = 245.0f;
    }

    addRect(panelX, panelY, 220, 158, background);

    addText(
        panelX + 14, panelY + 14,
        "SELECTED BODY", 1.2f, muted
    );

    addText(
        panelX + 14, panelY + 40,
        selectedName, 1.8f, cyan
    );

    std::string type;
    std::string radius;
    std::string orbit;

    if (selectedName == "Sun") {
        type = "Star";
        radius = "1.50";
        orbit = "None";
    }
    else if (selectedName == "Earth") {
        type = "Planet";
        radius = "0.90";
        orbit = "Sun";
    }
    else if (selectedName == "Moon") {
        type = "Satellite";
        radius = "0.32";
        orbit = "Earth";
    }

    if (!type.empty()) {
        addText(
            panelX + 14, panelY + 72,
            "Type: " + type, 1.2f, white
        );

        addText(
            panelX + 14, panelY + 96,
            "Radius: " + radius, 1.2f, white
        );

        addText(
            panelX + 14, panelY + 120,
            "Orbits: " + orbit, 1.2f, white
        );
    }
    else {
        addText(
            panelX + 14, panelY + 76,
            "Click a celestial body",
            1.1f, muted
        );
    }

    // 动画状态
    Color stateColor = paused
        ? Color{1.0f, 0.72f, 0.25f, 1.0f}
        : Color{0.35f, 0.90f, 0.55f, 1.0f};

    addRect(
        14, windowHeight - 38.0f,
        112, 24, background
    );

    addText(
        24, windowHeight - 32.0f,
        paused ? "PAUSED" : "RUNNING",
        1.2f, stateColor
    );

    // 保存渲染状态
    GLboolean depthEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean cullEnabled = glIsEnabled(GL_CULL_FACE);
    GLboolean blendEnabled = glIsEnabled(GL_BLEND);

    GLint polygonMode[2];

    glGetIntegerv(GL_POLYGON_MODE, polygonMode);

    GLint srcRGB, dstRGB, srcAlpha, dstAlpha;

    glGetIntegerv(GL_BLEND_SRC_RGB, &srcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &dstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &dstAlpha);

    // 绘制二维界面
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(hudProgram);

    glUniform2f(
        glGetUniformLocation(hudProgram, "screenSize"),
        static_cast<float>(windowWidth),
        static_cast<float>(windowHeight)
    );

    glBindVertexArray(hudVAO);
    glBindBuffer(GL_ARRAY_BUFFER, hudVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(Vertex),
        vertices.data(),
        GL_DYNAMIC_DRAW
    );

    glDrawArrays(
        GL_TRIANGLES,
        0,
        static_cast<GLsizei>(vertices.size())
    );

    glBindVertexArray(0);

    // 恢复渲染状态
    glPolygonMode(GL_FRONT_AND_BACK, polygonMode[0]);

    glBlendFuncSeparate(
        srcRGB, dstRGB, srcAlpha, dstAlpha
    );

    if (!blendEnabled) glDisable(GL_BLEND);
    if (depthEnabled) glEnable(GL_DEPTH_TEST);
    if (cullEnabled) glEnable(GL_CULL_FACE);
}

void destroyHUD() {
    glDeleteVertexArrays(1, &hudVAO);
    glDeleteBuffers(1, &hudVBO);
    glDeleteProgram(hudProgram);
}