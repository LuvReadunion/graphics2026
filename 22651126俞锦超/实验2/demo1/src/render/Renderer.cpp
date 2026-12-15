#include "render/Renderer.h"

#include "interaction/Camera.h"
#include "lighting/Lighting.h"
#include "scene/Scene.h"

#include <glm/gtc/matrix_inverse.hpp>

bool Renderer::init(const std::string& shaderDir, std::string& error) {
    // main 槽位为空时，loadPipeline 会自动逐阶段回退到 base 默认着色器。
    if (!Shader::loadPipeline(
            shaderDir + "/vertex/main.vert",
            shaderDir + "/fragment/main.frag",
            shaderDir + "/base/base.vert",
            shaderDir + "/base/base.frag",
            mShader, error)) {
        return false;
    }

    if (!mWhiteTexture.createSolid(glm::vec4(1.0f), error)) {
        return false;
    }
    return true;
}

void Renderer::drawScene(const Scene& scene, const Lighting& lighting, const OrbitCamera& camera,
                         float aspect, int selectedPickId) {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glDisable(GL_BLEND);
    glEnable(GL_FRAMEBUFFER_SRGB);  // 着色器输出线性颜色，由硬件转换为 sRGB

    mShader.use();

    const glm::mat4 view = camera.viewMatrix();
    const glm::mat4 projection = camera.projectionMatrix(aspect);

    mShader.setMat4("uView", view);
    mShader.setMat4("uProjection", projection);
    mShader.setInt("uTexture", 0);

    // 光照模块统一上传太阳光参数（方向、颜色、环境光、高光强度、相机位置）。
    lighting.upload(mShader, camera.position());

    mWhiteTexture.bind(GL_TEXTURE0);

    for (const SceneObject& object : scene.objects()) {
        if (object.mesh == nullptr) {
            continue;
        }

        mShader.setMat4("uModel", object.model);
        mShader.setMat3("uNormalMatrix", glm::mat3(glm::inverseTranspose(object.model)));

        const bool useTexture = object.texture != nullptr;
        if (useTexture) {
            object.texture->bind(GL_TEXTURE0);
        } else {
            mWhiteTexture.bind(GL_TEXTURE0);
        }
        mShader.setBool("uUseTexture", useTexture);
        mShader.setVec3("uBaseColor", object.baseColor);

        // 仅对当前选中的球体启用亮边高亮。
        const bool selected = object.pickId >= 0 && object.pickId == selectedPickId;
        mShader.setFloat("uHighlight", selected ? 1.0f : 0.0f);

        object.mesh->draw();
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}
