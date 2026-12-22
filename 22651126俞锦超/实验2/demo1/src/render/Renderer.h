#pragma once

#include "shader/Shader.h"
#include "texture/Texture.h"

#include <string>

class Scene;
class Lighting;
class OrbitCamera;

// 3D 世界绘制器：持有渲染管线（默认 base 着色器，可被 main 槽位替换），
// 每个物体上传 model / 材质 / 选中高亮等 uniform 后绘制。
class Renderer {
public:
    bool init(const std::string& shaderDir, std::string& error);

    // aspect 为帧缓冲宽高比；selectedPickId < 0 表示没有选中任何物体。
    void drawScene(const Scene& scene, const Lighting& lighting, const OrbitCamera& camera,
                   float aspect, int selectedPickId);

private:
    Shader mShader;
    Texture mWhiteTexture;  // 未使用贴图时绑定，保证 sampler 有效
};
