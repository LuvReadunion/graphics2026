#pragma once

#include <glm/glm.hpp>

#include <cmath>
#include <limits>
#include <vector>

struct Ray
{
    glm::vec3 origin;
    glm::vec3 direction; // 单位方向向量
};

/**
 * 鼠标拾取模块：屏幕坐标反投影 + 解析射线-球体求交 (Ray-Sphere Intersection)
 *
 * 数学推导：
 * 1. 将窗口像素坐标 (mouseX, mouseY) 归一化到 NDC 空间 [-1, 1]（注意 Y 轴翻转）；
 * 2. 构造裁剪空间近平面射线 (ndcX, ndcY, -1, 1)，经逆投影矩阵 P^-1 变换到观察空间；
 * 3. 设观察空间方向向量 z = -1, w = 0，经逆视图矩阵 V^-1 变换到世界空间并单位化；
 * 4. 射线 P(t) = O + t*D 与球面 |P - C|^2 = R^2 联立得一元二次方程：
 *      t^2 + 2*(D·L)*t + (L·L - R^2) = 0，其中 L = O - C
 *    判别式 Δ = b^2 - c（其中 b = D·L, c = L·L - R^2）：
 *    若 Δ >= 0，取最小正根 t = -b - sqrt(Δ) 作为最近交点距离。
 */
inline Ray screenPointToWorldRay(double mouseX,
                                 double mouseY,
                                 int windowWidth,
                                 int windowHeight,
                                 const glm::mat4& view,
                                 const glm::mat4& projection,
                                 const glm::vec3& cameraPos)
{
    // 1. 屏幕坐标 -> 标准化设备坐标 (NDC)
    float ndcX = static_cast<float>((2.0 * mouseX) / static_cast<double>(windowWidth) - 1.0);
    float ndcY = static_cast<float>(1.0 - (2.0 * mouseY) / static_cast<double>(windowHeight));

    // 2. 裁剪空间 -> 观察空间 (Eye Space)
    glm::vec4 rayClip(ndcX, ndcY, -1.0f, 1.0f);
    glm::vec4 rayEye = glm::inverse(projection) * rayClip;
    rayEye = glm::vec4(rayEye.x, rayEye.y, -1.0f, 0.0f); // 方向向量 w = 0

    // 3. 观察空间 -> 世界空间 (World Space)
    glm::vec3 rayDir = glm::normalize(glm::vec3(glm::inverse(view) * rayEye));
    return Ray{cameraPos, rayDir};
}

inline bool intersectRaySphere(const Ray& ray,
                               const glm::vec3& sphereCenter,
                               float sphereRadius,
                               float& outDistance)
{
    glm::vec3 oc = ray.origin - sphereCenter;
    float b = glm::dot(ray.direction, oc);
    float c = glm::dot(oc, oc) - sphereRadius * sphereRadius;
    float discriminant = b * b - c;

    if (discriminant < 0.0f) {
        return false; // 射线未命中球体
    }

    float sqrtD = std::sqrt(discriminant);
    float t = -b - sqrtD; // 较近交点
    if (t < 0.0f) {
        t = -b + sqrtD;   // 若相机位于球体内部，则尝试远侧交点
    }
    if (t < 0.0f) {
        return false;     // 球体完全位于相机后方
    }

    outDistance = t;
    return true;
}

template <typename BodyT>
inline int pickClosestBody(const Ray& ray, const std::vector<BodyT>& bodies, float* outHitDistance = nullptr)
{
    int closestIdx = -1;
    float minDist = std::numeric_limits<float>::max();

    for (size_t i = 0; i < bodies.size(); ++i) {
        float t = 0.0f;
        if (intersectRaySphere(ray, bodies[i].worldPosition, bodies[i].radius, t)) {
            if (t < minDist) {
                minDist = t;
                closestIdx = static_cast<int>(i);
            }
        }
    }

    if (outHitDistance && closestIdx != -1) {
        *outHitDistance = minDist;
    }
    return closestIdx;
}
