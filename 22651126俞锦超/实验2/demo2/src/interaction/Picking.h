#pragma once

#include <glm/glm.hpp>

#include <vector>

// 可拾取的球体包围体。id 由场景分配，-1 表示未命中。
struct PickTarget {
    int id = -1;
    glm::vec3 center{0.0f};
    float radius = 0.0f;
};

struct Ray {
    glm::vec3 origin{0.0f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};
};

// 把窗口坐标（左上角原点）反投影成世界空间射线。
Ray screenRay(float mouseX, float mouseY,
              int screenWidth, int screenHeight,
              const glm::mat4& view,
              const glm::mat4& projection);

// 解析法求射线与球体最近交点，返回最近的 target id；未命中返回 -1。
int pickClosest(const Ray& ray, const std::vector<PickTarget>& targets);
