
#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <cstdint>

// 球体的单个顶点
struct SphereVertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
};

// 球体网格数据
struct SphereMesh
{
    std::vector<SphereVertex> vertices;
    std::vector<std::uint32_t> indices;
};

// 生成球体网格
SphereMesh createSphere(
    float radius,
    int sectors = 64,
    int stacks = 32
);
