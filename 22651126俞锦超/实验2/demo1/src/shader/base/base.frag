#version 330 core

// ============================================================
// 默认片段着色器（base）：
// 当 src/shader/fragment/main.frag 为空时自动启用。
//
// 在着色器里自行实现 Blinn-Phong 太阳光照：
//   * 平行光（太阳）提供漫反射 + 镜面高光
//   * 环境光抬升暗部
//   * 贴图存在时用图片颜色作为反照率，否则用纯色 uBaseColor
//   * uHighlight=1 时绘制选中亮边
// 输出线性颜色，由 GL_FRAMEBUFFER_SRGB 完成 sRGB 转换。
// ============================================================

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

out vec4 FragColor;

uniform vec3 uLightDir;           // 太阳光传播方向（从太阳指向场景）
uniform vec3 uLightColor;         // 太阳光颜色/强度
uniform vec3 uAmbient;            // 环境光
uniform vec3 uViewPos;            // 相机世界位置
uniform vec3 uBaseColor;          // 无贴图时的物体颜色
uniform sampler2D uTexture;       // 图片纹理
uniform bool uUseTexture;         // 是否使用纹理
uniform float uHighlight;         // 选中高亮强度 [0,1]
uniform float uSpecularStrength;  // 镜面反射强度

void main() {
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(-uLightDir);          // 指向太阳
    vec3 viewDir = normalize(uViewPos - vWorldPos); // 指向相机
    vec3 halfDir = normalize(lightDir + viewDir);   // 半程向量

    // 图片纹理映射：sRGB 纹理采样后已是线性颜色。
    vec3 albedo = uUseTexture ? texture(uTexture, vTexCoord).rgb : uBaseColor;

    // 漫反射（Lambert）
    float nDotL = max(dot(normal, lightDir), 0.0);

    // 镜面高光（Blinn-Phong），背光面不产生高光
    float specular = 0.0;
    if (nDotL > 0.0) {
        specular = pow(max(dot(normal, halfDir), 0.0), 48.0) * uSpecularStrength;
    }

    vec3 color = uAmbient * albedo
               + uLightColor * albedo * nDotL
               + uLightColor * specular;

    // 轻微天空色补光，让背光侧不至于死黑
    color += albedo * vec3(0.015, 0.025, 0.04);

    // 选中物体：叠加菲涅尔式蓝色亮边
    float rim = pow(1.0 - max(dot(normal, viewDir), 0.0), 2.5);
    color += vec3(0.20, 0.55, 1.0) * rim * uHighlight;

    FragColor = vec4(color, 1.0);
}
