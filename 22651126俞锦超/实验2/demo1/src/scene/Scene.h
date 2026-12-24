#pragma once

#include "interaction/Picking.h"
#include "scene/Mesh.h"
#include "texture/Texture.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

// 场景中的一个可绘制物体。只保存指针/矩阵/材质参数，绘制由 Renderer 负责。
struct SceneObject {
    const Mesh* mesh = nullptr;
    const Texture* texture = nullptr;  // nullptr 表示使用 baseColor 纯色
    glm::mat4 model{1.0f};
    glm::vec3 baseColor{1.0f};
    std::string name;
    int pickId = -1;                   // >=0 表示可被鼠标拾取
};

// 场景：负责创建网格和纹理，并组装物体列表。
// 与交互逻辑解耦——只提供 pickTargets()，不处理鼠标事件。
class Scene {
public:
    Scene() = default;

    // assetDir 为纹理所在目录（assets/）。
    bool load(const std::string& assetDir, std::string& error);

    const std::vector<SceneObject>& objects() const { return mObjects; }

    // 供拾取模块使用的球体包围体列表。
    std::vector<PickTarget> pickTargets() const;

    // 根据 pickId 查找物体名称，找不到返回 nullptr。
    const SceneObject* findPickObject(int pickId) const;

private:
    Mesh mSphereMesh;
    Mesh mGroundMesh;
    Texture mCheckerTexture;
    Texture mGridTexture;
    std::vector<SceneObject> mObjects;
};
