
#pragma once

#include <glm/glm.hpp>
#include <string>

bool initLabels();

void drawLabel(
    const std::string& text,
    const glm::vec3& center,
    float radius,
    const glm::mat4& view,
    const glm::mat4& projection,
    int width,
    int height
);

void destroyLabels();
