#version 330 core

in vec3 vWorldPos;
in vec3 vWorldNormal;
in vec2 vTexCoord;

uniform sampler2D uTex;
uniform vec3 uSunPos;
uniform vec3 uViewPos;
uniform int uIsSun;
uniform int uEnableLight;
uniform int uSelected;
uniform float uSpecStrength;

out vec4 FragColor;

void main()
{
    vec3 texColor = texture(uTex, vTexCoord).rgb;
    vec3 N = normalize(vWorldNormal);
    vec3 V = normalize(uViewPos - vWorldPos);
    vec3 color;

    if (uIsSun == 1)
    {
        /* 太阳自发光，边缘略带暖红辉光过渡 */
        float ndv = clamp(dot(N, V), 0.0, 1.0);
        vec3 limbTint = mix(vec3(1.15, 0.55, 0.20), vec3(1.12, 1.04, 0.92), pow(ndv, 0.45));
        color = texColor * limbTint;
    }
    else if (uEnableLight == 0)
    {
        /* 关闭光照：直接显示纹理原色用于对比 */
        color = texColor;
    }
    else
    {
        /* 以太阳球心为点光源的 Blinn-Phong 光照模型（含距离衰减） */
        vec3 toSun = uSunPos - vWorldPos;
        float dist = length(toSun);
        vec3 L = toSun / max(dist, 0.0001);
        vec3 H = normalize(L + V);

        float atten = 1.38 / (1.0 + 0.010 * dist * dist);
        float diff = max(dot(N, L), 0.0);
        float spec = pow(max(dot(N, H), 0.0), 28.0) * uSpecStrength * step(0.0, dot(N, L));

        vec3 ambient  = 0.14 * texColor;
        vec3 diffuse  = atten * diff * texColor * vec3(1.00, 0.98, 0.93);
        vec3 specular = atten * spec * vec3(1.00, 0.96, 0.88);
        color = ambient + diffuse + specular;
    }

    /* 鼠标选中天体时，在边缘叠加柔和光晕提示 */
    if (uSelected == 1)
    {
        float rim = pow(1.0 - clamp(dot(N, V), 0.0, 1.0), 2.4);
        color += vec3(0.45, 0.82, 1.00) * rim * 0.85;
    }

    FragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
