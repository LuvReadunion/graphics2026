#version 330 core
in vec3 worldPosition;
in vec3 worldNormal;
in vec2 texCoord;
out vec4 color;

uniform vec3 eye;
uniform bool useStone;
uniform sampler2D colorMap;
uniform sampler2D normalMap;
uniform sampler2D glossMap;
uniform sampler2D reflectMap;

// 三盏点光源分别提供暖色主光、冷色补光和后方轮廓光。
const vec3 lights[3] = vec3[3](
    vec3(-2.2, 3.0, 2.5), vec3(2.7, 1.2, 1.8), vec3(0.5, 2.0, -2.7)
);
const vec3 power[3] = vec3[3](
    vec3(1.55, 1.33, 1.12), vec3(0.50, 0.66, 0.92), vec3(1.05, 1.12, 1.30)
);

// 根据表面位置和 UV 的屏幕导数构造切线空间，兼顾镜像 UV。
vec3 surfaceNormal(vec3 N) {
    vec3 dx = dFdx(worldPosition), dy = dFdy(worldPosition);
    vec2 du = dFdx(texCoord), dv = dFdy(texCoord);
    vec3 sampleNormal = texture(normalMap, texCoord).xyz * 2.0 - 1.0;
    float det = du.x * dv.y - du.y * dv.x;
    if (abs(det) < 1e-12) return N;
    vec3 tangent = (dx * dv.y - dy * du.y) / det;
    vec3 bitangent = (dy * du.x - dx * dv.x) / det;
    vec3 T = normalize(tangent - N * dot(tangent, N));
    vec3 B = cross(N, T);
    if (dot(B, bitangent) < 0.0) B = -B;
    return normalize(mat3(T, B, N) * sampleNormal);
}

void main() {
    vec3 N = normalize(worldNormal);
    vec3 albedo = vec3(0.58, 0.47, 0.34);
    float shininess = 48.0;
    float reflectivity = 0.18;
    if (useStone) {
        albedo = texture(colorMap, texCoord).rgb;
        N = surfaceNormal(N);
        shininess = mix(8.0, 128.0, texture(glossMap, texCoord).r);
        reflectivity = texture(reflectMap, texCoord).r;
    }
    vec3 V = normalize(eye - worldPosition);
    vec3 result = 0.085 * albedo;
    for (int i = 0; i < 3; ++i) {
        vec3 offset = lights[i] - worldPosition;
        vec3 L = normalize(offset);
        float diffuse = max(dot(N, L), 0.0);
        if (diffuse > 0.0) {
            vec3 H = normalize(L + V);
            float specular = pow(max(dot(N, H), 0.0), shininess);
            float attenuation = 1.0 / (1.0 + 0.065 * dot(offset, offset));
            result += (albedo * diffuse + reflectivity * specular) * power[i] * attenuation;
        }
    }
    color = vec4(pow(result, vec3(1.0 / 2.2)), 1.0);
}
