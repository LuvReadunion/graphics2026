#pragma once

#include <glm/glm.hpp>

bool initSelection();

void drawSelection(
    const glm::vec3& position,
    float radius,
    const glm::mat4& view,
    const glm::mat4& projection,
    int framebufferHeight
);

void destroySelection();