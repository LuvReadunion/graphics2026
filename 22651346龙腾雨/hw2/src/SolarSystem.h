#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Texture.h"

#include <cmath>
#include <string>
#include <vector>

struct CelestialBody
{
    std::string nameCN;         // 中文名称
    std::string nameEN;         // 英文名称
    std::string categoryCN;     // 天体类型
    std::string descriptionCN;  // 简要科普说明
    std::string texturePath;    // 贴图路径 (textures/*.jpg)
    glm::vec3   fallbackColor;  // 贴图缺失时的回退着色

    int   parentIndex;          // 父天体索引（-1=太阳中心，0=绕太阳公转，3=绕地球公转）
    float radius;               // 可视化球体半径
    float orbitRadius;          // 公转轨道半径（相对于父天体）
    float orbitSpeed;           // 公转角速度 (rad/s)
    float orbitAngle;           // 当前公转相位角 (rad)
    float orbitInclinationDeg;  // 轨道倾角 (度，如月球 5.1°)

    float rotationSpeed;        // 自转角速度 (rad/s)
    float rotationAngle;        // 当前自转角度 (rad)
    float axialTiltDeg;         // 自转轴倾角 (度，如地球 23.4°、土星 26.7°)

    float specularStrength;     // Blinn-Phong 镜面反射强度
    float shininess;            // Blinn-Phong 高光指数

    bool  isLightSource;        // 是否作为太阳光源（自发光）
    bool  hasRing;              // 是否有行星光环（土星）

    // 运行时每帧更新的变换与纹理句柄
    glm::vec3 worldPosition = glm::vec3(0.0f);
    glm::mat4 modelMatrix   = glm::mat4(1.0f);
    glm::mat4 ringModel     = glm::mat4(1.0f);
    GLuint    textureID     = 0;
};

/**
 * 太阳系天体系统管理类
 * 包含完整八大行星 + 太阳 + 月球（共 10 个天体：太阳、水星、金星、地球、月球、火星、木星、土星、天王星、海王星）
 * 尺寸与轨道距离经过视觉比例优化，保证各天体既层次分明又便于鼠标点击拾取
 */
class SolarSystem
{
public:
    std::vector<CelestialBody> bodies;
    GLuint saturnRingTex = 0;

    ~SolarSystem()
    {
        destroyTextures();
    }

    void init()
    {
        destroyTextures();
        bodies.clear();

        // 0: 太阳 (点光源中心，自发光)
        bodies.push_back({
            "太阳", "Sun", "恒星 (G2V 主序星)",
            "太阳系中心天体与点光源，表面温度约 5778 K，占太阳系总质量的 99.86%。",
            "textures/sun.jpg", glm::vec3(1.0f, 0.72f, 0.18f),
            -1, 2.55f, 0.0f, 0.0f, 0.0f, 0.0f,
            0.18f, 0.0f, 7.25f,
            0.0f, 1.0f,
            true, false
        });

        // 1: 水星
        bodies.push_back({
            "水星", "Mercury", "类地行星",
            "距离太阳最近的行星，表面布满环形陨石坑，昼夜温差极大。",
            "textures/mercury.jpg", glm::vec3(0.65f, 0.62f, 0.58f),
            0, 0.44f, 4.9f, 1.05f, glm::radians(138.0f), 2.5f,
            0.32f, 0.0f, 0.03f,
            0.12f, 12.0f,
            false, false
        });

        // 2: 金星（逆向自转）
        bodies.push_back({
            "金星", "Venus", "类地行星",
            "被浓密二氧化碳与硫酸云层覆盖，具有强烈的温室效应与逆向自转特征。",
            "textures/venus.jpg", glm::vec3(0.90f, 0.74f, 0.48f),
            0, 0.72f, 7.4f, 0.72f, glm::radians(218.0f), 1.8f,
            -0.22f, 0.0f, 177.3f,
            0.22f, 20.0f,
            false, false
        });

        // 3: 地球（含 23.4° 黄赤交角与海洋高光）
        bodies.push_back({
            "地球", "Earth", "类地行星",
            "人类家园，拥有液态海洋、含氧大气与 23.4° 自转轴倾角（四季成因）。",
            "textures/earth.jpg", glm::vec3(0.18f, 0.48f, 0.85f),
            0, 0.98f, 10.8f, 0.46f, glm::radians(22.0f), 0.0f,
            1.25f, 0.0f, 23.44f,
            0.55f, 42.0f,
            false, false
        });

        // 4: 月球（父天体 = 3 地球，绕地球公转）
        bodies.push_back({
            "月球", "Moon", "地球天然卫星",
            "绕地球公转的天然卫星，表面分布明亮高地、暗色月海与密集环形山。",
            "textures/moon.jpg", glm::vec3(0.75f, 0.75f, 0.73f),
            3, 0.36f, 2.25f, 2.15f, glm::radians(295.0f), 5.14f,
            0.70f, 0.0f, 6.68f,
            0.08f, 8.0f,
            false, false
        });

        // 5: 火星
        bodies.push_back({
            "火星", "Mars", "类地行星",
            "因表层富含氧化铁而呈赤红色，拥有太阳系最高的奥林匹斯火山与极地冰冠。",
            "textures/mars.jpg", glm::vec3(0.82f, 0.36f, 0.22f),
            0, 0.64f, 14.6f, 0.33f, glm::radians(312.0f), 1.85f,
            1.15f, 0.0f, 25.19f,
            0.14f, 16.0f,
            false, false
        });

        // 6: 木星
        bodies.push_back({
            "木星", "Jupiter", "气态巨行星",
            "太阳系体积与质量最大的行星，高速自转形成绚丽云带与标志性大红斑。",
            "textures/jupiter.jpg", glm::vec3(0.84f, 0.68f, 0.50f),
            0, 1.82f, 19.6f, 0.19f, glm::radians(142.0f), 1.3f,
            2.10f, 0.0f, 3.13f,
            0.20f, 24.0f,
            false, false
        });

        // 7: 土星（附带 26.7° 倾斜光环）
        bodies.push_back({
            "土星", "Saturn", "气态巨行星",
            "以壮观的冰粒尘埃光环系统闻名，环系中可见清晰的卡西尼环缝。",
            "textures/saturn.jpg", glm::vec3(0.88f, 0.79f, 0.58f),
            0, 1.52f, 25.4f, 0.13f, glm::radians(8.0f), 2.48f,
            1.85f, 0.0f, 26.73f,
            0.22f, 24.0f,
            false, true
        });

        // 8: 天王星（97.77° 极端自转轴倾角，“躺着”绕太阳公转的冰巨星）
        bodies.push_back({
            "天王星", "Uranus", "冰巨星",
            "大气富含甲烷呈淡青蓝色，自转轴倾角高达 97.77°，几乎躺着绕太阳公转。",
            "textures/uranus.jpg", glm::vec3(0.58f, 0.86f, 0.92f),
            0, 1.18f, 31.2f, 0.095f, glm::radians(244.0f), 0.77f,
            -1.35f, 0.0f, 97.77f,
            0.24f, 26.0f,
            false, false
        });

        // 9: 海王星（太阳系最外侧的深蓝风暴冰巨星）
        bodies.push_back({
            "海王星", "Neptune", "冰巨星",
            "太阳系最外侧的湛蓝冰巨星，拥有超音速风暴系统、高空卷云与大黑斑。",
            "textures/neptune.jpg", glm::vec3(0.20f, 0.42f, 0.92f),
            0, 1.15f, 36.8f, 0.072f, glm::radians(318.0f), 1.77f,
            1.45f, 0.0f, 28.32f,
            0.28f, 28.0f,
            false, false
        });

        // 加载各天体表面纹理贴图
        for (auto& body : bodies) {
            body.textureID = loadTexture2D(body.texturePath, body.fallbackColor, false);
        }
        // 加载土星环 RGBA 透明贴图
        saturnRingTex = loadTexture2D("textures/saturn_ring.png", glm::vec3(0.85f, 0.78f, 0.65f), true);

        // 初始化第 0 帧世界坐标与模型矩阵
        update(0.0f);
    }

    /**
     * 更新所有天体的公转与自转状态
     * 注意：数组中父天体（太阳、地球）排在子天体（行星、月球）之前，因此单遍遍历即可正确累加层级位置
     */
    void update(float deltaTime)
    {
        for (auto& body : bodies) {
            body.orbitAngle    += body.orbitSpeed * deltaTime;
            body.rotationAngle += body.rotationSpeed * deltaTime;

            // 计算相对父天体的局部公转偏移（考虑轨道倾角）
            glm::vec3 localOffset(0.0f);
            if (body.orbitRadius > 0.0f) {
                localOffset = glm::vec3(
                    std::cos(body.orbitAngle) * body.orbitRadius,
                    0.0f,
                    std::sin(body.orbitAngle) * body.orbitRadius
                );
                if (std::abs(body.orbitInclinationDeg) > 0.001f) {
                    glm::mat4 incMat = glm::rotate(glm::mat4(1.0f),
                                                   glm::radians(body.orbitInclinationDeg),
                                                   glm::vec3(1.0f, 0.0f, 0.0f));
                    localOffset = glm::vec3(incMat * glm::vec4(localOffset, 1.0f));
                }
            }

            if (body.parentIndex >= 0 && body.parentIndex < static_cast<int>(bodies.size())) {
                body.worldPosition = bodies[body.parentIndex].worldPosition + localOffset;
            } else {
                body.worldPosition = localOffset;
            }

            // 模型矩阵：平移到公转位置 -> 施加自转轴倾角 -> 绕自身轴自转 -> 缩放至星球半径
            glm::mat4 model(1.0f);
            model = glm::translate(model, body.worldPosition);
            model = glm::rotate(model, glm::radians(body.axialTiltDeg), glm::vec3(0.0f, 0.0f, 1.0f));
            model = glm::rotate(model, body.rotationAngle, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::scale(model, glm::vec3(body.radius));
            body.modelMatrix = model;

            if (body.hasRing) {
                glm::mat4 ringMat(1.0f);
                ringMat = glm::translate(ringMat, body.worldPosition);
                ringMat = glm::rotate(ringMat, glm::radians(body.axialTiltDeg), glm::vec3(0.0f, 0.0f, 1.0f));
                ringMat = glm::scale(ringMat, glm::vec3(body.radius));
                body.ringModel = ringMat;
            }
        }
    }

    void destroyTextures()
    {
        for (auto& body : bodies) {
            if (body.textureID != 0) {
                glDeleteTextures(1, &body.textureID);
                body.textureID = 0;
            }
        }
        if (saturnRingTex != 0) {
            glDeleteTextures(1, &saturnRingTex);
            saturnRingTex = 0;
        }
    }
};
