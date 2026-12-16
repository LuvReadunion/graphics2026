#version 330 core

// ============================================================
// 动漫化渲染（自定义片段着色器）
//
// 相对 base.frag 的写实 Blinn-Phong，这里改用赛璐璐（Cel Shading）
// 风格的着色步骤：
//   1. 三段式硬边明暗：深阴影 / 阴影 / 受光（受光区再细分顶部提亮）；
//   2. 硬边镜面高光：把连续高光量化成一块清晰的白色亮斑；
//   3. 轮廓光：受光侧外缘叠加冷色边缘光；
//   4. 墨线描边：利用法线在屏幕空间的变化率识别曲面轮廓并压暗；
//   5. 选中高亮：在墨线内侧绘制赛璐璐风格的蓝色环。
//
// 所有分界都用 smoothstep 配合屏幕导数做抗锯齿，避免锯齿硬边。
// 颜色在线性空间计算，输出交给 GL_FRAMEBUFFER_SRGB 做 sRGB 编码。
// ============================================================

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

out vec4 FragColor;

uniform vec3 uLightDir;           // 太阳光传播方向（从太阳指向场景）
uniform vec3 uLightColor;         // 太阳光颜色
uniform vec3 uAmbient;            // 环境光
uniform vec3 uViewPos;            // 相机世界位置
uniform vec3 uBaseColor;          // 无贴图时的颜色
uniform sampler2D uTexture;       // 图片纹理
uniform bool uUseTexture;         // 是否使用纹理
uniform float uHighlight;         // 选中高亮强度 [0,1]
uniform float uSpecularStrength;  // 镜面强度

// -------------------- 可调风格参数 --------------------
const float kShadowEdge = 0.02;   // 阴影 / 受光分界（N·L）
const float kDeepEdge = -0.30;    // 深阴影 / 阴影分界（N·L）
const float kTopEdge = 0.58;      // 受光 / 顶部提亮分界（N·L）
const float kSpecPower = 72.0;    // 高光锐度
const float kSpecEdge = 0.26;     // 高光量化阈值

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(-uLightDir);                 // 指向太阳
    vec3 V = normalize(uViewPos - vWorldPos);       // 指向相机
    vec3 H = normalize(L + V);                      // 半程向量

    // 图片纹理或纯色反照率（sRGB 纹理采样后已是线性颜色）
    vec3 albedo = uUseTexture ? texture(uTexture, vTexCoord).rgb : uBaseColor;

    // ========================================================
    // 1. 三段式赛璐璐明暗
    // ========================================================
    float ndl = dot(N, L);
    // 用 fwidth 估计 N·L 在屏幕上的变化量，让硬边界有约 1~2 像素过渡
    float aa = max(fwidth(ndl) * 0.75, 0.003);

    float litMask = smoothstep(kShadowEdge - aa, kShadowEdge + aa, ndl);
    float topMask = smoothstep(kTopEdge - aa, kTopEdge + aa, ndl);
    float deepMask = 1.0 - smoothstep(kDeepEdge - aa, kDeepEdge + aa, ndl);

    // 阴影不是简单变黑：叠加冷色调，形成动漫里常见的偏蓝紫暗部
    vec3 deepTint = vec3(0.18, 0.21, 0.38) + uAmbient * 0.30;
    vec3 shadowTint = vec3(0.36, 0.40, 0.58) + uAmbient * 0.40;
    vec3 shadowColor = mix(albedo * shadowTint, albedo * deepTint, deepMask);

    // 受光区整体保持平涂，只在最亮的顶部再加一档
    vec3 litBase = albedo * (uLightColor + uAmbient * 0.45);
    vec3 litTop = albedo * (uLightColor * 1.12 + uAmbient * 0.45);
    vec3 litColor = mix(litBase, litTop, topMask);

    vec3 color = mix(shadowColor, litColor, litMask);

    // ========================================================
    // 2. 硬边高光（Cel Specular）
    // ========================================================
    // 用半程向量计算连续高光，再按阈值切成一块清晰的亮斑；
    // 乘以 uSpecularStrength，保持光照模块的参数仍然生效。
    float specRaw = pow(max(dot(N, H), 0.0), kSpecPower) * uSpecularStrength * 2.2;
    float specAA = max(fwidth(specRaw) * 0.75, 0.01);
    float specMask = smoothstep(kSpecEdge - specAA, kSpecEdge + specAA, specRaw) * litMask;
    color = mix(color, vec3(1.0, 0.98, 0.92), specMask * 0.92);

    // ========================================================
    // 3. 轮廓判断（视线夹角 + 曲面判定）
    // ========================================================
    float ndv = max(dot(N, V), 0.0);
    float rim = 1.0 - ndv;

    // 地面法线恒定，fwidth(N) 为 0；球体法线随屏幕变化。
    // 用这个指标区分“有轮廓的曲面”和“平面”，避免把远处地面整片压黑。
    float curvature = length(fwidth(N));
    float curved = smoothstep(0.0001, 0.0008, curvature);

    // ========================================================
    // 4. 受光侧轮廓光（Rim Light）
    // ========================================================
    float rimLight = smoothstep(0.66, 0.70, rim) * litMask * curved;
    color += vec3(0.30, 0.50, 0.80) * rimLight * 0.22;

    // ========================================================
    // 5. 选中高亮：墨线内侧的蓝色环
    // ========================================================
    float selectBand = smoothstep(0.52, 0.56, rim) *
                       (1.0 - smoothstep(0.72, 0.76, rim)) * uHighlight;
    color = mix(color, vec3(0.08, 0.45, 1.0), selectBand * 0.90);

    // ========================================================
    // 6. 墨线描边（Ink Outline）
    // ========================================================
    // 只在曲面靠近轮廓处（ndv < 0.24）且法线有变化时绘制深色墨线。
    float ink = (1.0 - smoothstep(0.18, 0.24, ndv)) * curved;
    color = mix(color, vec3(0.015, 0.012, 0.028), ink * 0.95);

    FragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
