#pragma once

#include <string>

bool initHUD();

void drawHUD(
    const std::string& selectedName,
    bool paused,
    int windowWidth,
    int windowHeight
);

void destroyHUD();