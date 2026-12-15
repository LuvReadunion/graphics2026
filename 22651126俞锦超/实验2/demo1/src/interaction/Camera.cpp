#include "interaction/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace {
constexpr float kOrbitSpeed = 0.006f;     // 弧度/像素
constexpr float kMinPitch = 0.08f;        // 约 4.6°
constexpr float kMaxPitch = 1.40f;        // 约 80°
constexpr float kMinDistance = 2.6f;
constexpr float kMaxDistance = 16.0f;
}  // namespace

OrbitCamera::OrbitCamera() {
    reset();
}

void OrbitCamera::reset() {
    mTarget = glm::vec3(0.0f, 0.95f, 0.0f);
    mYaw = 0.0f;
    mPitch = 0.33f;  // 约 19°，略高于地面
    mDistance = 6.2f;
}

void OrbitCamera::orbit(double deltaX, double deltaY) {
    mYaw -= static_cast<float>(deltaX) * kOrbitSpeed;
    mPitch += static_cast<float>(deltaY) * kOrbitSpeed;
    mPitch = std::clamp(mPitch, kMinPitch, kMaxPitch);

    // 保持 yaw 在 [-pi, pi]，避免长时间拖动数值过大。
    constexpr float twoPi = 6.28318530718f;
    if (mYaw > twoPi) {
        mYaw -= twoPi;
    } else if (mYaw < -twoPi) {
        mYaw += twoPi;
    }
}

void OrbitCamera::zoom(double yOffset) {
    // 指数缩放：每次滚动按固定比例改变距离。
    mDistance *= static_cast<float>(std::pow(0.88, yOffset));
    mDistance = std::clamp(mDistance, kMinDistance, kMaxDistance);
}

glm::vec3 OrbitCamera::position() const {
    const float cp = std::cos(mPitch);
    const glm::vec3 offset(
        std::sin(mYaw) * cp,
        std::sin(mPitch),
        std::cos(mYaw) * cp);
    return mTarget + offset * mDistance;
}

glm::mat4 OrbitCamera::viewMatrix() const {
    return glm::lookAt(position(), mTarget, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 OrbitCamera::projectionMatrix(float aspect) const {
    const float safeAspect = aspect > 0.0f ? aspect : 1.0f;
    return glm::perspective(glm::radians(mFovDegrees), safeAspect, 0.1f, 100.0f);
}
