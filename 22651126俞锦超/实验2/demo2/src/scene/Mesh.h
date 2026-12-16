#pragma once

#include <GL/glew.h>

#include <glm/glm.hpp>

#include <string>
#include <vector>

// 顶点布局：位置 loc=0，法线 loc=1，纹理坐标 loc=2。
// 默认渲染管线和自定义着色器都约定使用这套 attribute。
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
};

// 三角形网格的 RAII 封装（VAO/VBO/EBO）。
class Mesh {
public:
    Mesh() = default;
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    // UV 球体：法线与位置同向，UV 沿经纬展开（经度接缝在背向相机的一侧附近）。
    bool createSphere(float radius, int segments, int rings, std::string& error);

    // 地面：XZ 平面，法线向上，UV 覆盖 [0, uvTiles] 以便贴图平铺。
    bool createGround(float size, float uvTiles, std::string& error);

    void draw() const;
    bool valid() const { return mVao != 0; }

private:
    bool upload(const std::vector<Vertex>& vertices, const std::vector<GLuint>& indices,
                std::string& error);
    void release();

    GLuint mVao = 0;
    GLuint mVbo = 0;
    GLuint mEbo = 0;
    GLsizei mIndexCount = 0;
};
