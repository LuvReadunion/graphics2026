#pragma once

#include <glm/glm.hpp>

// 环绕相机：始终看向 target，鼠标拖动绕目标旋转，滚轮改变距离。
// 只输出矩阵/位置，不依赖窗口系统，便于单独测试。
class OrbitCamera {
public:
    OrbitCamera();

    void reset();

    // 拖动像素增量（右/下为正），内部转换为角度并限制俯仰范围。
    void orbit(double deltaX, double deltaY);

    // 滚轮缩放；yOffset > 0 表示向前滚动（拉近）。
    void zoom(double yOffset);

    glm::vec3 position() const;
    glm::vec3 target() const { return mTarget; }
    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;

    float yaw() const { return mYaw; }
    float pitch() const { return mPitch; }
    float distance() const { return mDistance; }

private:
    glm::vec3 mTarget{0.0f, 0.95f, 0.0f};
    float mYaw = 0.0f;       // 弧度，绕 Y 轴
    float mPitch = 0.0f;     // 弧度，抬高为正
    float mDistance = 6.2f;
    float mFovDegrees = 45.0f;
};
