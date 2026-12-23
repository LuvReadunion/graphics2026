#version 330 core
in vec3 worldPosition;
in vec3 worldNormal;
out vec4 color;

uniform vec3 eye;
uniform vec3 albedo;

// 三盏点光源分别提供暖色主光、冷色补光和后方轮廓光。
const vec3 lights[3] = vec3[3](
    vec3(-2.2, 3.0, 2.5), vec3(2.7, 1.2, 1.8), vec3(0.5, 2.0, -2.7)
);
const vec3 power[3] = vec3[3](
    vec3(1.55, 1.33, 1.12), vec3(0.50, 0.66, 0.92), vec3(1.05, 1.12, 1.30)
);

void main() {
    vec3 N = normalize(worldNormal);
    vec3 V = normalize(eye - worldPosition);
    vec3 result = 0.085 * albedo;
    for (int i = 0; i < 3; ++i) {
        vec3 offset = lights[i] - worldPosition;
        vec3 L = normalize(offset);
        float diffuse = max(dot(N, L), 0.0);
        if (diffuse > 0.0) {
            vec3 H = normalize(L + V);
            float specular = pow(max(dot(N, H), 0.0), 48.0);
            float attenuation = 1.0 / (1.0 + 0.065 * dot(offset, offset));
            result += (albedo * diffuse + 0.18 * specular) * power[i] * attenuation;
        }
    }
    color = vec4(pow(result, vec3(1.0 / 2.2)), 1.0);
}
