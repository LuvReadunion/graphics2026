#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

enum class CameraMovement {
    Forward,
    Backward,
    Left,
    Right,
    Up,
    Down
};

/**
 * 3D 交互相机类
 * - 支持键盘 WASD / 方向键自由平移，Q/E 或 PageUp/PageDown 垂直升降
 * - 支持鼠标拖动自由旋转视角
 * - 支持鼠标滚轮沿视线方向推进/拉远，以及一键聚焦选中天体与重置默认视角
 */
class Camera
{
public:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;
    glm::vec3 right;
    glm::vec3 worldUp;

    float yaw;
    float pitch;
    float moveSpeed;
    float mouseSensitivity;
    float fov;

    Camera()
        : worldUp(0.0f, 1.0f, 0.0f),
          moveSpeed(14.0f),
          mouseSensitivity(0.18f),
          fov(45.0f)
    {
        reset();
    }

    void reset()
    {
        // 默认俯视全景视角：完整覆盖太阳、八大行星、月球与底部绿色网格
        position = glm::vec3(0.0f, 24.5f, 49.5f);
        yaw = -90.0f;
        pitch = -25.5f;
        fov = 45.0f;
        updateVectors();
    }

    glm::mat4 getViewMatrix() const
    {
        return glm::lookAt(position, position + front, up);
    }

    glm::mat4 getProjectionMatrix(float aspect) const
    {
        return glm::perspective(glm::radians(fov), aspect, 0.1f, 400.0f);
    }

    void processKeyboard(CameraMovement dir, float deltaTime, bool boost = false)
    {
        float velocity = moveSpeed * (boost ? 2.4f : 1.0f) * deltaTime;
        switch (dir) {
            case CameraMovement::Forward:  position += front * velocity; break;
            case CameraMovement::Backward: position -= front * velocity; break;
            case CameraMovement::Left:     position -= right * velocity; break;
            case CameraMovement::Right:    position += right * velocity; break;
            case CameraMovement::Up:       position += worldUp * velocity; break;
            case CameraMovement::Down:     position -= worldUp * velocity; break;
        }
    }

    void processMouseDrag(float xOffset, float yOffset)
    {
        yaw   += xOffset * mouseSensitivity;
        pitch += yOffset * mouseSensitivity;
        pitch = std::clamp(pitch, -89.0f, 89.0f);
        updateVectors();
    }

    void processMouseScroll(float yOffset)
    {
        // 沿视线方向平滑推拉镜头，近距离观察星球时无广角畸变
        position += front * (yOffset * 2.2f);
    }

    // 聚焦到指定天体（保持斜上方观察角）
    void focusOn(const glm::vec3& targetPos, float bodyRadius)
    {
        float dist = std::max(bodyRadius * 4.5f, 2.8f);
        glm::vec3 offset = glm::normalize(glm::vec3(0.35f, 0.42f, 0.84f)) * dist;
        position = targetPos + offset;

        glm::vec3 dir = glm::normalize(targetPos - position);
        pitch = glm::degrees(std::asin(std::clamp(dir.y, -1.0f, 1.0f)));
        yaw   = glm::degrees(std::atan2(dir.z, dir.x));
        updateVectors();
    }

private:
    void updateVectors()
    {
        glm::vec3 f;
        f.x = std::cos(glm::radians(yaw)) * std::cos(glm::radians(pitch));
        f.y = std::sin(glm::radians(pitch));
        f.z = std::sin(glm::radians(yaw)) * std::cos(glm::radians(pitch));
        front = glm::normalize(f);
        right = glm::normalize(glm::cross(front, worldUp));
        up    = glm::normalize(glm::cross(right, front));
    }
};
