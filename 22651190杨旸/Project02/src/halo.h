#pragma once

#include <glm/glm.hpp>

bool initSunHalo();

void drawSunHalo(
    const glm::vec3& sunPosition,
    float sunRadius,
    const glm::mat4& view,
    const glm::mat4& projection
);

void destroySunHalo();