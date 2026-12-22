#include "scene/Mesh.h"

#include <glm/gtc/constants.hpp>

#include <cmath>

Mesh::~Mesh() {
    release();
}

Mesh::Mesh(Mesh&& other) noexcept
    : mVao(other.mVao), mVbo(other.mVbo), mEbo(other.mEbo), mIndexCount(other.mIndexCount) {
    other.mVao = 0;
    other.mVbo = 0;
    other.mEbo = 0;
    other.mIndexCount = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        release();
        mVao = other.mVao;
        mVbo = other.mVbo;
        mEbo = other.mEbo;
        mIndexCount = other.mIndexCount;
        other.mVao = 0;
        other.mVbo = 0;
        other.mEbo = 0;
        other.mIndexCount = 0;
    }
    return *this;
}

void Mesh::release() {
    if (mEbo != 0) {
        glDeleteBuffers(1, &mEbo);
        mEbo = 0;
    }
    if (mVbo != 0) {
        glDeleteBuffers(1, &mVbo);
        mVbo = 0;
    }
    if (mVao != 0) {
        glDeleteVertexArrays(1, &mVao);
        mVao = 0;
    }
    mIndexCount = 0;
}

bool Mesh::upload(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices,
                  std::string& error) {
    if (vertices.empty() || indices.empty()) {
        error = "网格数据为空";
        return false;
    }

    release();
    glGenVertexArrays(1, &mVao);
    glGenBuffers(1, &mVbo);
    glGenBuffers(1, &mEbo);

    glBindVertexArray(mVao);

    glBindBuffer(GL_ARRAY_BUFFER, mVbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mEbo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)),
                 indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));

    glBindVertexArray(0);

    mIndexCount = static_cast<GLsizei>(indices.size());
    return true;
}

bool Mesh::createSphere(float radius, int segments, int rings, std::string& error) {
    if (radius <= 0.0f || segments < 3 || rings < 2) {
        error = "球体参数无效";
        return false;
    }

    std::vector<Vertex> vertices;
    vertices.reserve(static_cast<size_t>((segments + 1) * (rings + 1)));

    for (int i = 0; i <= rings; ++i) {
        const float v = static_cast<float>(i) / static_cast<float>(rings);
        const float phi = v * glm::pi<float>();  // 0=北极, pi=南极
        const float sinPhi = std::sin(phi);
        const float cosPhi = std::cos(phi);

        for (int j = 0; j <= segments; ++j) {
            const float u = static_cast<float>(j) / static_cast<float>(segments);
            const float theta = u * glm::two_pi<float>();
            const glm::vec3 normal(sinPhi * std::cos(theta), cosPhi, sinPhi * std::sin(theta));

            Vertex vertex;
            vertex.position = normal * radius;
            vertex.normal = normal;
            // v 从北极 0 到南极 1；纹理上传时已翻转，所以这里取 1 - v 让图片正立。
            vertex.uv = glm::vec2(u, 1.0f - v);
            vertices.push_back(vertex);
        }
    }

    std::vector<GLuint> indices;
    indices.reserve(static_cast<size_t>(segments * rings * 6));
    const int stride = segments + 1;
    for (int i = 0; i < rings; ++i) {
        for (int j = 0; j < segments; ++j) {
            const GLuint a = static_cast<GLuint>(i * stride + j);
            const GLuint b = a + 1;
            const GLuint c = static_cast<GLuint>((i + 1) * stride + j);
            const GLuint d = c + 1;
            // 逆时针绕序，正面朝外。
            indices.push_back(a);
            indices.push_back(b);
            indices.push_back(c);
            indices.push_back(b);
            indices.push_back(d);
            indices.push_back(c);
        }
    }

    return upload(vertices, indices, error);
}

bool Mesh::createGround(float size, float uvTiles, std::string& error) {
    if (size <= 0.0f || uvTiles <= 0.0f) {
        error = "地面参数无效";
        return false;
    }

    const float h = size * 0.5f;
    const float t = uvTiles;
    const std::vector<Vertex> vertices = {
        {{-h, 0.0f, -h}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
        {{ h, 0.0f, -h}, {0.0f, 1.0f, 0.0f}, {t, 0.0f}},
        {{ h, 0.0f,  h}, {0.0f, 1.0f, 0.0f}, {t, t}},
        {{-h, 0.0f,  h}, {0.0f, 1.0f, 0.0f}, {0.0f, t}},
    };
    // 逆时针绕序，法线朝上。
    const std::vector<GLuint> indices = {0, 2, 1, 0, 3, 2};

    return upload(vertices, indices, error);
}

void Mesh::draw() const {
    if (mVao == 0) {
        return;
    }
    glBindVertexArray(mVao);
    glDrawElements(GL_TRIANGLES, mIndexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
