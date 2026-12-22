#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoord;

out vec4 FragColor;

// 纹理采样器
uniform sampler2D uDiffuseMap;

// 太阳点光源参数
uniform vec3  uLightPos;        // 点光源位置（太阳中心）
uniform vec3  uLightColor;      // 光源颜色
uniform vec3  uViewPos;         // 相机世界坐标

// Blinn-Phong 材质与衰减参数
uniform float uAmbientStrength;  // 环境光强度（控制背阳面最低亮度）
uniform float uSpecularStrength; // 镜面反射强度
uniform float uShininess;        // 高光反光度指数
uniform float uAttenConstant;    // 距离衰减常数项 Kc
uniform float uAttenLinear;      // 距离衰减一次项 Kl
uniform float uAttenQuadratic;   // 距离衰减二次项 Kq

// 鼠标选中高亮控制
uniform int   uIsSelected;
uniform float uTime;

void main()
{
    // 1. 采样星球表面贴图颜色
    vec3 texColor = texture(uDiffuseMap, vTexCoord).rgb;

    // 2. 准备光照计算所需单位向量
    vec3 N = normalize(vNormal);
    vec3 lightVec = uLightPos - vFragPos;
    float distanceToLight = length(lightVec);
    vec3 L = lightVec / max(distanceToLight, 0.0001); // 片段指向太阳的方向
    vec3 V = normalize(uViewPos - vFragPos);          // 片段指向相机的方向
    vec3 H = normalize(L + V);                        // Blinn-Phong 半程向量

    // 3. 点光源距离衰减：1 / (Kc + Kl * d + Kq * d^2)
    float attenuation = 1.0 / (uAttenConstant
                             + uAttenLinear * distanceToLight
                             + uAttenQuadratic * distanceToLight * distanceToLight);

    // 4. 环境光 (Ambient)：保持较低系数，突出向阳面与背阳面的明暗对比
    vec3 ambient = uAmbientStrength * uLightColor * texColor;

    // 5. 漫反射 (Diffuse)：Lambert 余弦定律
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * uLightColor * texColor;

    // 6. 镜面高光 (Blinn-Phong Specular)：仅在向阳面产生高光，避免背面漏光
    float spec = 0.0;
    if (diff > 0.0) {
        spec = pow(max(dot(N, H), 0.0), uShininess);
    }
    vec3 specular = uSpecularStrength * spec * uLightColor;

    // 7. 融合光照结果
    vec3 result = ambient + (diffuse + specular) * attenuation;

    // 8. 若当前天体被鼠标选中，叠加青蓝色菲涅尔边缘高亮反馈
    if (uIsSelected == 1) {
        float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.4);
        float pulse = 0.75 + 0.25 * sin(uTime * 5.0);
        result += vec3(0.20, 0.88, 1.00) * fresnel * 1.15 * pulse;
    }

    FragColor = vec4(result, 1.0);
}
