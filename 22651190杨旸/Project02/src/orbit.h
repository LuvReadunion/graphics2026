
#pragma once

#include <glm/glm.hpp>

// 初始化轨道渲染资源
bool initOrbits();

// 绘制圆形公转轨道
void drawOrbit(
    const glm::vec3& center,
    float radius,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& color
);

// 释放轨道渲染资源
void destroyOrbits();
