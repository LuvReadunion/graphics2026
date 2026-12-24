#pragma once

#include <glm/glm.hpp>

class Shader;

// 太阳光（平行光）参数。
// direction 表示光线“传播”的方向（从太阳指向场景），着色器内部取反得到指向光源的方向。
struct DirectionalLight {
    glm::vec3 direction{0.45f, -0.85f, -0.35f};
    glm::vec3 color{1.00f, 0.96f, 0.88f};
    glm::vec3 ambient{0.10f, 0.12f, 0.16f};
    float specularStrength = 0.45f;
};

// 光照模块只负责保存光源参数并把它们上传为 uniform，
// 不关心场景里有什么物体，也不直接绘制任何东西。
class Lighting {
public:
    Lighting();

    // 上传太阳光的全部 uniform；viewPos 用于镜面高光。
    void upload(const Shader& shader, const glm::vec3& viewPos) const;

    DirectionalLight sun;
};
