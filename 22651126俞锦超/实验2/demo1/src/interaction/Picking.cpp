#include "interaction/Picking.h"

#include <algorithm>
#include <cmath>
#include <limits>

Ray screenRay(float mouseX, float mouseY,
              int screenWidth, int screenHeight,
              const glm::mat4& view,
              const glm::mat4& projection) {
    Ray ray;
    if (screenWidth <= 0 || screenHeight <= 0) {
        return ray;
    }

    // 窗口坐标 -> 归一化设备坐标（NDC），注意 Y 轴翻转。
    const float ndcX = (2.0f * mouseX / static_cast<float>(screenWidth)) - 1.0f;
    const float ndcY = 1.0f - (2.0f * mouseY / static_cast<float>(screenHeight));

    const glm::mat4 inverseViewProjection = glm::inverse(projection * view);
    glm::vec4 nearPoint = inverseViewProjection * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
    glm::vec4 farPoint = inverseViewProjection * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);
    nearPoint /= nearPoint.w;
    farPoint /= farPoint.w;

    ray.origin = glm::vec3(nearPoint);
    ray.direction = glm::normalize(glm::vec3(farPoint) - glm::vec3(nearPoint));
    return ray;
}

int pickClosest(const Ray& ray, const std::vector<PickTarget>& targets) {
    int bestId = -1;
    float bestDistance = std::numeric_limits<float>::max();

    for (const PickTarget& target : targets) {
        const glm::vec3 toCenter = target.center - ray.origin;
        const float projectionOnRay = glm::dot(toCenter, ray.direction);
        if (projectionOnRay < 0.0f) {
            continue;  // 球心在射线背后
        }

        // 球心到射线的垂直距离平方
        const float distanceSquared = glm::dot(toCenter, toCenter) - projectionOnRay * projectionOnRay;
        const float radiusSquared = target.radius * target.radius;
        if (distanceSquared > radiusSquared) {
            continue;
        }

        const float halfChord = std::sqrt(std::max(0.0f, radiusSquared - distanceSquared));
        const float hitDistance = projectionOnRay - halfChord;
        if (hitDistance < bestDistance) {
            bestDistance = hitDistance;
            bestId = target.id;
        }
    }
    return bestId;
}
