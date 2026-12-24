#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoord;

out vec4 FragColor;

uniform sampler2D uRingMap;
uniform vec3  uLightPos;
uniform vec3  uLightColor;
uniform vec3  uPlanetPos;     // 土星中心世界坐标（用于计算行星投影到光环上的阴影）
uniform float uPlanetRadius;  // 土星半径

void main()
{
    vec4 tex = texture(uRingMap, vTexCoord);
    if (tex.a < 0.03) {
        discard;
    }

    vec3 lightVec = uLightPos - vFragPos;
    float dist = length(lightVec);
    vec3 L = lightVec / max(dist, 0.0001);

    // 解析射线-球体相交检测：判断光环片段是否处于土星本体背阳阴影中
    vec3 oc = vFragPos - uPlanetPos;
    float b = dot(L, oc);
    float c = dot(oc, oc) - uPlanetRadius * uPlanetRadius;
    float disc = b * b - c;
    float shadow = 1.0;
    if (disc > 0.0 && (-b - sqrt(disc)) > 0.0) {
        shadow = 0.14; // 处于土星本影内，保留微弱环境反射
    }

    // 光环由冰粒尘埃组成，正反两面均可散射太阳光
    vec3 N = normalize(vNormal);
    float diff = 0.45 + 0.55 * abs(dot(N, L));
    float attenuation = 1.0 / (1.0 + 0.004 * dist + 0.00015 * dist * dist);

    vec3 color = tex.rgb * (0.14 + diff * shadow * attenuation) * uLightColor;
    FragColor = vec4(color, tex.a * 0.92);
}
