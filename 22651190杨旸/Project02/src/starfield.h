
#pragma once

#include <glm/glm.hpp>

bool initStarfield();

void drawStarfield(
    const glm::mat4& view,
    const glm::mat4& projection,
    float pixelScale
);

void destroyStarfield();
