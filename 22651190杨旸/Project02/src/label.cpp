
#include "label.h"

#include <glad/gl.h>
#include "stb_easy_font.h"

#include <algorithm>
#include <vector>
#include <cstring>
#include <iostream>

// 复用 main.cpp 中的着色器编译函数
GLuint compileShader(GLenum type, const char* source);

static GLuint labelProgram = 0;
static GLuint labelVAO = 0;
static GLuint labelVBO = 0;

bool initLabels()
{
    const char* vs = R"(
        #version 330 core

        layout(location = 0) in vec2 aPosition;
        layout(location = 1) in vec3 aColor;

        out vec3 Color;

        void main()
        {
            Color = aColor;
            gl_Position = vec4(aPosition, 0.0, 1.0);
        }
    )";

    const char* fs = R"(
        #version 330 core

        in vec3 Color;
        out vec4 FragColor;

        void main()
        {
            FragColor = vec4(Color, 1.0);
        }
    )";

    GLuint vertex = compileShader(GL_VERTEX_SHADER, vs);
    GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fs);

    if (!vertex || !fragment)
    {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        return false;
    }

    labelProgram = glCreateProgram();

    glAttachShader(labelProgram, vertex);
    glAttachShader(labelProgram, fragment);
    glLinkProgram(labelProgram);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success;
    glGetProgramiv(labelProgram, GL_LINK_STATUS, &success);

    if (!success)
    {
        glDeleteProgram(labelProgram);
        labelProgram = 0;
        return false;
    }

    glGenVertexArrays(1, &labelVAO);
    glGenBuffers(1, &labelVBO);

    glBindVertexArray(labelVAO);
    glBindBuffer(GL_ARRAY_BUFFER, labelVBO);

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        5 * sizeof(float), nullptr
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        5 * sizeof(float),
        reinterpret_cast<void*>(2 * sizeof(float))
    );

    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    return true;
}

void drawLabel(
    const std::string& text,
    const glm::vec3& center,
    float radius,
    const glm::mat4& view,
    const glm::mat4& projection,
    int width,
    int height)
{
    if (!labelProgram || width <= 0 || height <= 0)
        return;

    // 获取摄像机的上方向
    glm::vec3 cameraUp(
        view[0][1],
        view[1][1],
        view[2][1]
    );

    // 标签定位在球体上方
    glm::vec3 anchor = center + cameraUp * radius;

    glm::vec4 clip =
        projection * view * glm::vec4(anchor, 1.0f);

    if (clip.w <= 0.0f)
        return;

    glm::vec3 ndc = glm::vec3(clip) / clip.w;

    if (ndc.x < -1.0f || ndc.x > 1.0f ||
        ndc.y < -1.0f || ndc.y > 1.0f ||
        ndc.z < -1.0f || ndc.z > 1.0f)
        return;

    // 转换为屏幕坐标
    float screenX = (ndc.x + 1.0f) * width * 0.5f;
    float screenY = (1.0f - ndc.y) * height * 0.5f;

    std::string name = text;

    float scale = 2.0f;

    float textWidth =
        stb_easy_font_width(name.data()) * scale;

    float textHeight =
        stb_easy_font_height(name.data()) * scale;

    float boxWidth = textWidth + 24.0f;
    float boxHeight = textHeight + 16.0f;

    if (width < boxWidth + 12 ||
        height < boxHeight + 12)
        return;

    float x = std::clamp(
        screenX - boxWidth * 0.5f,
        6.0f,
        width - boxWidth - 6.0f
    );

    float y = screenY - boxHeight - 18.0f;

    y = std::clamp(
        y, 6.0f,
        height - boxHeight - 6.0f
    );

    std::vector<float> vertices;

    // 将二维像素坐标转换为 OpenGL 坐标
    auto pushVertex = [&](float px, float py,
                          glm::vec3 color)
    {
        vertices.push_back(2.0f * px / width - 1.0f);
        vertices.push_back(1.0f - 2.0f * py / height);

        vertices.push_back(color.r);
        vertices.push_back(color.g);
        vertices.push_back(color.b);
    };

    // 绘制矩形：由两个三角形组成
    auto rectangle = [&](float left, float top,
                         float right, float bottom,
                         glm::vec3 color)
    {
        pushVertex(left, top, color);
        pushVertex(right, top, color);
        pushVertex(right, bottom, color);

        pushVertex(left, top, color);
        pushVertex(right, bottom, color);
        pushVertex(left, bottom, color);
    };

    glm::vec3 borderColor(0.42f, 0.72f, 0.92f);
    glm::vec3 backgroundColor(0.07f, 0.11f, 0.18f);
    glm::vec3 textColor(0.95f, 0.97f, 1.0f);

    // 标签连接线
    if (screenY > y + boxHeight)
    {
        rectangle(
            screenX - 0.75f,
            y + boxHeight,
            screenX + 0.75f,
            screenY,
            borderColor
        );
    }

    // 标签边框
    rectangle(
        x, y,
        x + boxWidth, y + boxHeight,
        borderColor
    );

    // 标签背景
    rectangle(
        x + 1.5f, y + 1.5f,
        x + boxWidth - 1.5f,
        y + boxHeight - 1.5f,
        backgroundColor
    );

    // 生成文字几何数据
    alignas(float) unsigned char buffer[8192];

    int quads = stb_easy_font_print(
        0.0f, 0.0f,
        name.data(),
        nullptr,
        buffer,
        sizeof(buffer)
    );

    const int order[] = {0, 1, 2, 0, 2, 3};

    for (int i = 0; i < quads; ++i)
    {
        for (int j : order)
        {
            float point[2];

            std::memcpy(
                point,
                buffer + (i * 4 + j) * 16,
                sizeof(point)
            );

            pushVertex(
                x + 12.0f + point[0] * scale,
                y + 8.0f + point[1] * scale,
                textColor
            );
        }
    }

    // 二维标签不使用三维场景的深度测试
    GLboolean depthEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean cullEnabled = glIsEnabled(GL_CULL_FACE);

    GLint polygonMode[2];
    glGetIntegerv(GL_POLYGON_MODE, polygonMode);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glUseProgram(labelProgram);
    glBindVertexArray(labelVAO);
    glBindBuffer(GL_ARRAY_BUFFER, labelVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_DYNAMIC_DRAW
    );

    glDrawArrays(
        GL_TRIANGLES,
        0,
        static_cast<GLsizei>(vertices.size() / 5)
    );

    glBindVertexArray(0);

    if (depthEnabled) glEnable(GL_DEPTH_TEST);
    if (cullEnabled) glEnable(GL_CULL_FACE);

    glPolygonMode(GL_FRONT_AND_BACK, polygonMode[0]);
}

void destroyLabels()
{
    glDeleteVertexArrays(1, &labelVAO);
    glDeleteBuffers(1, &labelVBO);
    glDeleteProgram(labelProgram);
}
