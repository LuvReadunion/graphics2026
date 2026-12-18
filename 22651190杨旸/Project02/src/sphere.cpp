
#include "sphere.h"

#include <cmath>

SphereMesh createSphere(float radius, int sectors, int stacks)
{
    SphereMesh mesh;

    constexpr float PI = 3.14159265358979323846f;

    // 生成球体顶点
    for (int i = 0; i <= stacks; ++i)
    {
        float v = static_cast<float>(i) / stacks;
        float phi = PI * v;

        for (int j = 0; j <= sectors; ++j)
        {
            float u = static_cast<float>(j) / sectors;
            float theta = 2.0f * PI * u;

            float x = std::sin(phi) * std::cos(theta);
            float y = std::cos(phi);
            float z = std::sin(phi) * std::sin(theta);

            SphereVertex vertex;

            vertex.position = radius * glm::vec3(x, y, z);
            vertex.normal = glm::vec3(x, y, z);
            vertex.uv = glm::vec2(1.0f - u, v);

            mesh.vertices.push_back(vertex);
        }
    }

    // 将相邻顶点连接成三角形
    for (int i = 0; i < stacks; ++i)
    {
        for (int j = 0; j < sectors; ++j)
        {
            std::uint32_t a = i * (sectors + 1) + j;
            std::uint32_t b = a + 1;
            std::uint32_t c = a + sectors + 1;
            std::uint32_t d = c + 1;

            if (i != 0)
            {
                mesh.indices.push_back(a);
                mesh.indices.push_back(b);
                mesh.indices.push_back(c);
            }

            if (i != stacks - 1)
            {
                mesh.indices.push_back(b);
                mesh.indices.push_back(d);
                mesh.indices.push_back(c);
            }
        }
    }

    return mesh;
}
