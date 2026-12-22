#include "scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>

bool Scene::load(const std::string& assetDir, std::string& error) {
    // 单位 UV 球体，通过 model 矩阵缩放成不同半径的球。
    if (!mSphereMesh.createSphere(1.0f, 64, 32, error)) {
        return false;
    }
    // 30x30 的地面，UV 平铺 30 次 => 约 1 米一个网格。
    if (!mGroundMesh.createGround(30.0f, 30.0f, error)) {
        return false;
    }

    if (!mCheckerTexture.loadFromFile(assetDir + "/checker.png", /*repeat=*/false, error)) {
        return false;
    }
    if (!mGridTexture.loadFromFile(assetDir + "/grid.png", /*repeat=*/true, error)) {
        return false;
    }

    mObjects.clear();

    // 地面（不参与拾取）
    SceneObject ground;
    ground.mesh = &mGroundMesh;
    ground.texture = &mGridTexture;
    ground.model = glm::mat4(1.0f);
    ground.baseColor = glm::vec3(1.0f);
    ground.name = "GROUND";
    ground.pickId = -1;
    mObjects.push_back(ground);

    // 左侧红色球（纯色 + 光照）
    SceneObject redSphere;
    redSphere.mesh = &mSphereMesh;
    redSphere.texture = nullptr;
    redSphere.model = glm::translate(glm::mat4(1.0f), glm::vec3(-1.05f, 0.8f, 0.0f)) *
                      glm::scale(glm::mat4(1.0f), glm::vec3(0.8f));
    redSphere.baseColor = glm::vec3(0.78f, 0.06f, 0.05f);
    redSphere.name = "RED SPHERE";
    redSphere.pickId = 0;
    mObjects.push_back(redSphere);

    // 右侧小球（图片纹理映射）
    SceneObject texturedSphere;
    texturedSphere.mesh = &mSphereMesh;
    texturedSphere.texture = &mCheckerTexture;
    texturedSphere.model = glm::translate(glm::mat4(1.0f), glm::vec3(1.15f, 0.5f, -0.55f)) *
                           glm::scale(glm::mat4(1.0f), glm::vec3(0.5f));
    texturedSphere.baseColor = glm::vec3(1.0f);
    texturedSphere.name = "TEXTURED SPHERE";
    texturedSphere.pickId = 1;
    mObjects.push_back(texturedSphere);

    return true;
}

std::vector<PickTarget> Scene::pickTargets() const {
    std::vector<PickTarget> targets;
    for (const SceneObject& object : mObjects) {
        if (object.pickId < 0 || object.mesh != &mSphereMesh) {
            continue;
        }
        // 单位球半径 1 * model 缩放（列向量长度）。
        const float scale = glm::length(glm::vec3(object.model[0]));
        targets.push_back({object.pickId, glm::vec3(object.model[3]), scale});
    }
    return targets;
}

const SceneObject* Scene::findPickObject(int pickId) const {
    if (pickId < 0) {
        return nullptr;  // -1 表示未命中，不能匹配地面等不可拾取物体
    }
    for (const SceneObject& object : mObjects) {
        if (object.pickId == pickId) {
            return &object;
        }
    }
    return nullptr;
}
