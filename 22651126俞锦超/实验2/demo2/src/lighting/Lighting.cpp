#include "lighting/Lighting.h"

#include "shader/Shader.h"

Lighting::Lighting() {
    // 初始太阳方向已由 DirectionalLight 的默认值给出，这里只做归一化。
    sun.direction = glm::normalize(sun.direction);
}

void Lighting::upload(const Shader& shader, const glm::vec3& viewPos) const {
    shader.setVec3("uLightDir", glm::normalize(sun.direction));
    shader.setVec3("uLightColor", sun.color);
    shader.setVec3("uAmbient", sun.ambient);
    shader.setVec3("uViewPos", viewPos);
    shader.setFloat("uSpecularStrength", sun.specularStrength);
}
