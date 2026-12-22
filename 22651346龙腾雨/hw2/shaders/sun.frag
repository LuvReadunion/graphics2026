#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoord;

out vec4 FragColor;

uniform sampler2D uSunMap;
uniform vec3  uViewPos;
uniform float uTime;
uniform int   uIsSelected;

void main()
{
    // 太阳作为自发光光源体，不参与外部光照衰减，自身永远保持明亮炽热
    // 使用双层微弱流动采样营造日面翻涌感
    vec2 uv1 = vTexCoord + vec2(uTime * 0.008, 0.0);
    vec2 uv2 = vTexCoord - vec2(uTime * 0.005, uTime * 0.002);
    vec3 c1 = texture(uSunMap, uv1).rgb;
    vec3 c2 = texture(uSunMap, uv2).rgb;
    vec3 surface = mix(c1, c2, 0.35) * 1.18;

    // 边缘炽热日冕辉光（视角越掠射越偏橙金高亮）
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uViewPos - vFragPos);
    float rim = pow(1.0 - max(dot(N, V), 0.0), 2.2);
    vec3 coronaGlow = vec3(1.0, 0.58, 0.14) * rim * 0.85;

    vec3 result = surface + coronaGlow;

    // 选中高亮反馈
    if (uIsSelected == 1) {
        float pulse = 0.75 + 0.25 * sin(uTime * 5.0);
        result += vec3(0.30, 0.95, 1.00) * rim * 1.25 * pulse;
    }

    FragColor = vec4(result, 1.0);
}
