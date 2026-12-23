#pragma once
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

struct Camera {
    glm::vec3 target{0.0f};
    float distance = 3.0f;
    float yaw = 0.22f;
    float pitch = -0.38f;
    bool flying = false;
    bool firstMove = true;
    double lastX = 0, lastY = 0;

    glm::vec3 forward() const {
        return {std::sin(yaw) * std::cos(pitch), std::sin(pitch),
                -std::cos(yaw) * std::cos(pitch)};
    }

    glm::vec3 right() const {
        return {std::cos(yaw), 0, std::sin(yaw)};
    }

    glm::vec3 eye() const {
        return target - distance * forward();
    }

    static Camera& get(GLFWwindow* window) {
        return *static_cast<Camera*>(glfwGetWindowUserPointer(window));
    }

    void attach(GLFWwindow* window) {
        glfwSetWindowUserPointer(window, this);
        glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
            if (action != GLFW_PRESS) return;
            if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, true);
            if (key == GLFW_KEY_TAB) {
                Camera& c = get(w);
                c.flying = !c.flying;
                c.firstMove = true;
                glfwSetInputMode(w, GLFW_CURSOR, c.flying ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
                glfwSetWindowTitle(w, c.flying ? "Exp3 | Fly | Tab: Orbit" : "Exp3 | Orbit | Tab: Fly");
            }
        });
        glfwSetScrollCallback(window, [](GLFWwindow* w, double, double steps) {
            Camera& c = get(w);
            if (!c.flying)
                c.distance = std::clamp(c.distance * std::exp(-0.12f * float(steps)), 0.05f, 30.0f);
        });
        glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
            get(w).mouse(w, x, y);
        });
    }

    void mouse(GLFWwindow* window, double x, double y) {
        float dx = float(x - lastX), dy = float(y - lastY);
        lastX = x;
        lastY = y;
        if (firstMove) {
            firstMove = false;
            return;
        }
        if (flying || glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            // 漫游时固定眼睛的位置，轨道模式下固定观察中心。
            glm::vec3 previousEye = eye();
            float sensitivity = flying ? 0.003f : -0.005f;
            yaw += dx * sensitivity;
            pitch = std::clamp(pitch - dy * sensitivity, -1.55f, 1.55f);
            if (flying) target = previousEye + distance * forward();
        } else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
            int width, height;
            glfwGetWindowSize(window, &width, &height);
            glm::vec3 up = glm::cross(right(), forward());
            float scale = 2.0f * distance * std::tan(glm::radians(22.5f)) / std::max(height, 1);
            target += scale * (-dx * right() + dy * up);
        }
    }

    void move(GLFWwindow* window, float dt) {
        if (!flying) return;
        auto down = [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
        glm::vec3 direction = float(down(GLFW_KEY_W) - down(GLFW_KEY_S)) * forward()
                            + float(down(GLFW_KEY_D) - down(GLFW_KEY_A)) * right();
        direction.y += float(down(GLFW_KEY_E) - down(GLFW_KEY_Q));
        if (glm::length(direction) > 0.0f)
            target += glm::normalize(direction) * (1.3f * dt);
    }
};
