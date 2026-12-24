
#include "starfield.h"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <random>
#include <cmath>
#include <iostream>

GLuint compileShader(GLenum type, const char* source);

static GLuint starProgram = 0;
static GLuint starVAO = 0;
static GLuint starVBO = 0;

constexpr int STAR_COUNT = 3200;
constexpr float PI = 3.14159265358979323846f;

bool initStarfield()
{
    // 顶点着色器
    const char* vs = R"(
        #version 330 core

        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in float aBrightness;
        layout(location = 2) in float aSize;

        uniform mat4 view;
        uniform mat4 projection;
        uniform float pixelScale;

        out float Brightness;

        void main()
        {
            // 去除观察矩阵中的平移，只保留旋转
            mat4 skyView = mat4(mat3(view));

            gl_Position = projection * skyView
                        * vec4(aPosition, 1.0);

            gl_PointSize = aSize * pixelScale;

            Brightness = aBrightness;
        }
    )";

    // 片段着色器
    const char* fs = R"(
        #version 330 core

        in float Brightness;
        out vec4 FragColor;

        void main()
        {
            float distanceToCenter =
                length(gl_PointCoord - vec2(0.5));

            float alpha = 1.0 -
                smoothstep(0.12, 0.5, distanceToCenter);

            vec3 color = vec3(0.88, 0.93, 1.0);

            FragColor = vec4(
                color,
                alpha * Brightness
            );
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

    starProgram = glCreateProgram();

    glAttachShader(starProgram, vertex);
    glAttachShader(starProgram, fragment);
    glLinkProgram(starProgram);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success;
    glGetProgramiv(starProgram, GL_LINK_STATUS, &success);

    if (!success)
    {
        char log[1024];
        glGetProgramInfoLog(
            starProgram, 1024, nullptr, log
        );

        std::cerr << log << std::endl;

        glDeleteProgram(starProgram);
        starProgram = 0;

        return false;
    }

    // 固定随机种子，保证每次运行的星空一致
    std::mt19937 generator(42);

    std::uniform_real_distribution<float>
        random(0.0f, 1.0f);

    std::vector<float> vertices;

    for (int i = 0; i < STAR_COUNT; ++i)
    {
        float y = random(generator) * 2.0f - 1.0f;

        float theta =
            random(generator) * 2.0f * PI;

        float horizontal =
            std::sqrt(1.0f - y * y);

        float radius = 50.0f;

        float x = horizontal * std::cos(theta);
        float z = horizontal * std::sin(theta);

        float brightness =
            0.2f + 0.75f * random(generator);

        float size =
            0.8f + 1.5f *
            std::pow(random(generator), 3.0f);

        vertices.push_back(x * radius);
        vertices.push_back(y * radius);
        vertices.push_back(z * radius);

        vertices.push_back(brightness);
        vertices.push_back(size);
    }

    // 上传星星数据
    glGenVertexArrays(1, &starVAO);
    glGenBuffers(1, &starVBO);

    glBindVertexArray(starVAO);
    glBindBuffer(GL_ARRAY_BUFFER, starVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_STATIC_DRAW
    );

    // 星星位置
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        5 * sizeof(float), nullptr
    );
    glEnableVertexAttribArray(0);

    // 星星亮度
    glVertexAttribPointer(
        1, 1, GL_FLOAT, GL_FALSE,
        5 * sizeof(float),
        reinterpret_cast<void*>(3 * sizeof(float))
    );
    glEnableVertexAttribArray(1);

    // 星星大小
    glVertexAttribPointer(
        2, 1, GL_FLOAT, GL_FALSE,
        5 * sizeof(float),
        reinterpret_cast<void*>(4 * sizeof(float))
    );
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    std::cout << "Starfield initialized: "
              << STAR_COUNT << " stars\n";

    return true;
}

void drawStarfield(
    const glm::mat4& view,
    const glm::mat4& projection,
    float pixelScale)
{
    if (!starProgram)
        return;

    // 星空作为背景，不参与深度测试
    GLboolean depthEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean blendEnabled = glIsEnabled(GL_BLEND);
    GLboolean pointSizeEnabled =
        glIsEnabled(GL_PROGRAM_POINT_SIZE);

    glDisable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glEnable(GL_PROGRAM_POINT_SIZE);

    glUseProgram(starProgram);

    glUniformMatrix4fv(
        glGetUniformLocation(starProgram, "view"),
        1, GL_FALSE, glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(starProgram, "projection"),
        1, GL_FALSE, glm::value_ptr(projection)
    );

    glUniform1f(
        glGetUniformLocation(starProgram, "pixelScale"),
        pixelScale
    );

    glBindVertexArray(starVAO);

    glDrawArrays(GL_POINTS, 0, STAR_COUNT);

    glBindVertexArray(0);

    // 恢复渲染状态
    if (depthEnabled)
        glEnable(GL_DEPTH_TEST);

    if (!blendEnabled)
        glDisable(GL_BLEND);

    if (!pointSizeEnabled)
        glDisable(GL_PROGRAM_POINT_SIZE);
}

void destroyStarfield()
{
    glDeleteVertexArrays(1, &starVAO);
    glDeleteBuffers(1, &starVBO);
    glDeleteProgram(starProgram);
}
