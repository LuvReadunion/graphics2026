#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Shader.h"

#include <cmath>
#include <random>
#include <vector>

/**
 * 底部绿色参考网格平面渲染器
 * 位于太阳系下方 (y = gridY)，由绿色主/次网格线构成，辅助三维空间定位与透视深度感知
 */
class ReferenceGrid
{
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;

    ~ReferenceGrid() { destroy(); }

    void init(float halfExtent = 34.0f, float step = 2.0f, float gridY = -4.2f)
    {
        destroy();

        std::vector<float> data; // pos(3) + color(3)
        int count = static_cast<int>(std::round(halfExtent / step));

        auto pushLine = [&](const glm::vec3& a, const glm::vec3& b, const glm::vec3& col) {
            data.insert(data.end(), {a.x, a.y, a.z, col.r, col.g, col.b});
            data.insert(data.end(), {b.x, b.y, b.z, col.r, col.g, col.b});
        };

        for (int i = -count; i <= count; ++i) {
            float coord = static_cast<float>(i) * step;
            bool isCenterAxis = (i == 0);
            bool isMajorLine  = (i % 4 == 0);

            glm::vec3 col = isCenterAxis ? glm::vec3(0.18f, 1.00f, 0.45f)
                          : isMajorLine  ? glm::vec3(0.08f, 0.72f, 0.28f)
                                         : glm::vec3(0.04f, 0.42f, 0.16f);

            // 沿 Z 方向平行线
            pushLine(glm::vec3(coord, gridY, -halfExtent), glm::vec3(coord, gridY, halfExtent), col);
            // 沿 X 方向平行线
            pushLine(glm::vec3(-halfExtent, gridY, coord), glm::vec3(halfExtent, gridY, coord), col);
        }

        vertexCount = static_cast<GLsizei>(data.size() / 6);

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(data.size() * sizeof(float)),
                     data.data(),
                     GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
        glBindVertexArray(0);
    }

    void draw(const Shader& lineShader, const glm::mat4& view, const glm::mat4& projection) const
    {
        lineShader.use();
        lineShader.setMat4("uModel", glm::mat4(1.0f));
        lineShader.setMat4("uView", view);
        lineShader.setMat4("uProjection", projection);
        lineShader.setVec3("uTint", glm::vec3(1.0f));
        lineShader.setFloat("uAlpha", 0.72f);

        glBindVertexArray(vao);
        glDrawArrays(GL_LINES, 0, vertexCount);
        glBindVertexArray(0);
    }

    void destroy()
    {
        if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
        if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
        vertexCount = 0;
    }
};

/**
 * 单位圆轨道与选中高亮指示圈渲染器
 */
class CircleLineRenderer
{
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;

    ~CircleLineRenderer() { destroy(); }

    void init(int segments = 128)
    {
        destroy();
        constexpr float PI = 3.14159265358979323846f;
        std::vector<float> data;
        data.reserve(static_cast<size_t>(segments * 6));

        for (int i = 0; i < segments; ++i) {
            float angle = static_cast<float>(i) / static_cast<float>(segments) * 2.0f * PI;
            data.insert(data.end(), {
                std::cos(angle), 0.0f, std::sin(angle),
                1.0f, 1.0f, 1.0f
            });
        }
        vertexCount = static_cast<GLsizei>(segments);

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(data.size() * sizeof(float)),
                     data.data(),
                     GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
        glBindVertexArray(0);
    }

    void drawOrbit(const Shader& lineShader,
                   const glm::vec3& centerPos,
                   float orbitRadius,
                   float inclinationDeg,
                   const glm::vec3& color,
                   float alpha,
                   const glm::mat4& view,
                   const glm::mat4& projection) const
    {
        glm::mat4 model(1.0f);
        model = glm::translate(model, centerPos);
        if (std::abs(inclinationDeg) > 0.001f) {
            model = glm::rotate(model, glm::radians(inclinationDeg), glm::vec3(1.0f, 0.0f, 0.0f));
        }
        model = glm::scale(model, glm::vec3(orbitRadius));

        lineShader.use();
        lineShader.setMat4("uModel", model);
        lineShader.setMat4("uView", view);
        lineShader.setMat4("uProjection", projection);
        lineShader.setVec3("uTint", color);
        lineShader.setFloat("uAlpha", alpha);

        glBindVertexArray(vao);
        glDrawArrays(GL_LINE_LOOP, 0, vertexCount);
        glBindVertexArray(0);
    }

    // 面向相机的 3D 选中高亮圆环（点击某星球时环绕其四周闪烁）
    void drawSelectionReticle(const Shader& lineShader,
                              const glm::vec3& bodyPos,
                              float bodyRadius,
                              const glm::vec3& cameraPos,
                              const glm::vec3& cameraUp,
                              float timeSec,
                              const glm::mat4& view,
                              const glm::mat4& projection) const
    {
        glm::vec3 toCam = glm::normalize(cameraPos - bodyPos);
        glm::vec3 right = glm::normalize(glm::cross(cameraUp, toCam));
        glm::vec3 up    = glm::cross(toCam, right);

        // 将原本在 XZ 平面的单位圆旋转到面向相机的 billboard 平面（原 +Y 映射到 toCam）
        glm::mat4 billboard(1.0f);
        billboard[0] = glm::vec4(right, 0.0f);
        billboard[1] = glm::vec4(toCam, 0.0f);
        billboard[2] = glm::vec4(up, 0.0f);

        float pulse = 1.0f + 0.05f * std::sin(timeSec * 4.5f);
        float ringR = bodyRadius * 1.32f * pulse;

        glm::mat4 model = glm::translate(glm::mat4(1.0f), bodyPos)
                        * billboard
                        * glm::scale(glm::mat4(1.0f), glm::vec3(ringR));

        lineShader.use();
        lineShader.setMat4("uModel", model);
        lineShader.setMat4("uView", view);
        lineShader.setMat4("uProjection", projection);
        lineShader.setVec3("uTint", glm::vec3(0.22f, 0.92f, 1.00f));
        lineShader.setFloat("uAlpha", 0.92f);

        glBindVertexArray(vao);
        glDrawArrays(GL_LINE_LOOP, 0, vertexCount);
        glBindVertexArray(0);
    }

    void destroy()
    {
        if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
        if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
        vertexCount = 0;
    }
};

/**
 * 深空背景星空渲染器
 */
class Starfield
{
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei starCount = 0;

    ~Starfield() { destroy(); }

    void init(int count = 1800)
    {
        destroy();
        std::mt19937 rng(202604);
        std::uniform_real_distribution<float> distU(-1.0f, 1.0f);
        std::uniform_real_distribution<float> distPhi(0.0f, 6.2831853f);
        std::uniform_real_distribution<float> distSize(1.2f, 3.0f);
        std::uniform_real_distribution<float> distBright(0.35f, 1.0f);

        std::vector<float> data;
        data.reserve(static_cast<size_t>(count * 5));

        for (int i = 0; i < count; ++i) {
            float z = distU(rng);
            float phi = distPhi(rng);
            float r = std::sqrt(std::max(0.0f, 1.0f - z * z));
            float x = r * std::cos(phi);
            float y = r * std::sin(phi);

            data.push_back(x * 100.0f);
            data.push_back(y * 100.0f);
            data.push_back(z * 100.0f);
            data.push_back(distSize(rng));
            data.push_back(distBright(rng));
        }

        starCount = static_cast<GLsizei>(count);

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(data.size() * sizeof(float)),
                     data.data(),
                     GL_STATIC_DRAW);

        const GLsizei stride = 5 * sizeof(float);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(4 * sizeof(float)));
        glBindVertexArray(0);
    }

    void draw(const Shader& starShader, const glm::mat4& view, const glm::mat4& projection) const
    {
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        glEnable(GL_PROGRAM_POINT_SIZE);

        starShader.use();
        starShader.setMat4("uView", view);
        starShader.setMat4("uProjection", projection);

        glBindVertexArray(vao);
        glDrawArrays(GL_POINTS, 0, starCount);
        glBindVertexArray(0);

        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
    }

    void destroy()
    {
        if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
        if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
        starCount = 0;
    }
};
