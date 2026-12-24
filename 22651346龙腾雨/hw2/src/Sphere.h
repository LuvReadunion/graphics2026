#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <cmath>
#include <vector>

/**
 * 参数方程球体网格生成器 (UV Sphere)
 *
 * 球面参数方程（单位球半径 R = 1，渲染时通过模型矩阵按天体实际半径缩放）：
 *   theta ∈ [0, pi]   ：纬度角（0 为北极 +Y，pi 为南极 -Y）
 *   phi   ∈ [0, 2*pi] ：经度角（自西向东递增，从外部观察时 u 从左向右自然展开）
 *   x = R * sin(theta) * sin(phi)
 *   y = R * cos(theta)
 *   z = R * sin(theta) * cos(phi)
 * 单位球顶点法向量与位置向量重合：n = (x/R, y/R, z/R)
 * 纹理坐标：u = j / sectors, v = 1.0 - i / stacks（配合 stb_image 垂直翻转实现北极在上、接缝自然）
 */
class SphereMesh
{
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLsizei indexCount = 0;

    SphereMesh() = default;

    explicit SphereMesh(int stacks = 48, int sectors = 64)
    {
        build(stacks, sectors);
    }

    ~SphereMesh()
    {
        destroy();
    }

    SphereMesh(const SphereMesh&) = delete;
    SphereMesh& operator=(const SphereMesh&) = delete;

    void build(int stacks = 48, int sectors = 64)
    {
        destroy();

        constexpr float PI = 3.14159265358979323846f;
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        // 每个顶点包含 8 个 float: pos(3) + normal(3) + uv(2)
        vertices.reserve(static_cast<size_t>((stacks + 1) * (sectors + 1) * 8));

        for (int i = 0; i <= stacks; ++i) {
            float vFrac = static_cast<float>(i) / static_cast<float>(stacks);
            float theta = vFrac * PI; // 0 (北极) -> PI (南极)
            float sinTheta = std::sin(theta);
            float cosTheta = std::cos(theta);

            // 每一纬圈额外复制一个终点顶点 (j == sectors, u = 1.0)，彻底消除经度 0°/360° 贴图接缝
            for (int j = 0; j <= sectors; ++j) {
                float uFrac = static_cast<float>(j) / static_cast<float>(sectors);
                float phi = uFrac * 2.0f * PI;
                float sinPhi = std::sin(phi);
                float cosPhi = std::cos(phi);

                float nx = sinTheta * sinPhi;
                float ny = cosTheta;
                float nz = sinTheta * cosPhi;

                // 位置 (单位球 R = 1.0)
                vertices.push_back(nx);
                vertices.push_back(ny);
                vertices.push_back(nz);

                // 法向量（向外指向）
                vertices.push_back(nx);
                vertices.push_back(ny);
                vertices.push_back(nz);

                // 纹理坐标 UV（v=1 在北极，v=0 在南极）
                vertices.push_back(uFrac);
                vertices.push_back(1.0f - vFrac);
            }
        }

        // 构建逆时针 (CCW) 朝外三角形索引，跳过南北极退化三角形
        for (int i = 0; i < stacks; ++i) {
            int k1 = i * (sectors + 1);
            int k2 = k1 + sectors + 1;

            for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
                if (i != 0) {
                    indices.push_back(static_cast<unsigned int>(k1));
                    indices.push_back(static_cast<unsigned int>(k2));
                    indices.push_back(static_cast<unsigned int>(k1 + 1));
                }
                if (i != (stacks - 1)) {
                    indices.push_back(static_cast<unsigned int>(k1 + 1));
                    indices.push_back(static_cast<unsigned int>(k2));
                    indices.push_back(static_cast<unsigned int>(k2 + 1));
                }
            }
        }

        indexCount = static_cast<GLsizei>(indices.size());

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        glBindVertexArray(vao);

        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                     vertices.data(),
                     GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                     indices.data(),
                     GL_STATIC_DRAW);

        const GLsizei stride = 8 * sizeof(float);
        // location 0: 位置 (vec3)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
        // location 1: 法向量 (vec3)
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
        // location 2: 纹理坐标 UV (vec2)
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6 * sizeof(float)));

        glBindVertexArray(0);
    }

    void draw() const
    {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void destroy()
    {
        if (ebo) { glDeleteBuffers(1, &ebo); ebo = 0; }
        if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
        if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
        indexCount = 0;
    }
};

/**
 * 参数方程平面圆环网格生成器（用于绘制土星光环）
 * u 沿径向从内边缘 (0.0) 到外边缘 (1.0) 映射 saturn_ring.png 纹理
 */
class RingMesh
{
public:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLsizei indexCount = 0;

    RingMesh() = default;

    RingMesh(float innerRadius, float outerRadius, int segments = 128)
    {
        build(innerRadius, outerRadius, segments);
    }

    ~RingMesh() { destroy(); }

    RingMesh(const RingMesh&) = delete;
    RingMesh& operator=(const RingMesh&) = delete;

    void build(float innerRadius, float outerRadius, int segments = 128)
    {
        destroy();

        constexpr float PI = 3.14159265358979323846f;
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        for (int i = 0; i <= segments; ++i) {
            float frac = static_cast<float>(i) / static_cast<float>(segments);
            float angle = frac * 2.0f * PI;
            float c = std::cos(angle);
            float s = std::sin(angle);

            // 内环顶点 (u = 0.0)
            vertices.insert(vertices.end(), {
                innerRadius * c, 0.0f, innerRadius * s,
                0.0f, 1.0f, 0.0f,
                0.0f, frac
            });
            // 外环顶点 (u = 1.0)
            vertices.insert(vertices.end(), {
                outerRadius * c, 0.0f, outerRadius * s,
                0.0f, 1.0f, 0.0f,
                1.0f, frac
            });
        }

        for (int i = 0; i < segments; ++i) {
            unsigned int base = static_cast<unsigned int>(i * 2);
            indices.insert(indices.end(), {base, base + 1, base + 2, base + 1, base + 3, base + 2});
        }

        indexCount = static_cast<GLsizei>(indices.size());

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                     vertices.data(),
                     GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                     indices.data(),
                     GL_STATIC_DRAW);

        const GLsizei stride = 8 * sizeof(float);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(6 * sizeof(float)));

        glBindVertexArray(0);
    }

    void draw() const
    {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void destroy()
    {
        if (ebo) { glDeleteBuffers(1, &ebo); ebo = 0; }
        if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
        if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
        indexCount = 0;
    }
};
