#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Camera {
    glm::vec3 pos = glm::vec3(0);
    float yaw = -28.0f;
    float pitch = -20.0f;

    // yaw 为 0 时朝向 -Z，抬头时 pitch 增大。
    glm::vec3 front() const {
        float a = glm::radians(yaw);
        float b = glm::radians(pitch);
        return glm::vec3(sin(a) * cos(b), sin(b), -cos(a) * cos(b));
    }

    glm::vec3 right() const {
        return glm::normalize(glm::cross(front(), glm::vec3(0, 1, 0)));
    }

    void turn(float dx, float dy) {
        yaw += dx * 0.28f;
        pitch = glm::clamp(pitch - dy * 0.28f, -89.0f, 89.0f);
    }

    glm::mat4 view() const {
        return glm::lookAt(pos, pos + front(), glm::vec3(0, 1, 0));
    }
};
