#version 330 core
in vec3 worldPos;
in vec3 normal;
in vec2 uv;

uniform sampler2D imageMap;
uniform vec4 sun;  // xyz 是太阳中心，w 是太阳半径
uniform int id;
uniform int selected;
out vec4 color;

void main() {
    if (id == 4) {
        // 名字图片从上到下分成三行，只取选中的那一行。
        color = texture(imageMap, vec2(uv.x, (uv.y + float(selected)) / 3.0));
        return;
    }

    vec3 base = texture(imageMap, uv).rgb;
    if (id == 3) {
        float d = max(length(worldPos.xy - sun.xy) - sun.w, 0.0);
        float glow = 0.46 * exp(-10.0 * d) + 0.22 * exp(-2.0 * d);
        color = vec4(base + glow * vec3(1.0, 0.42, 0.08), 1.0);
        return;
    }

    vec3 N = normalize(normal);
    if (id == 0) {
        // 太阳自己发光，边缘稍暗。
        color = vec4(base * (0.73 + 0.42 * N.z), 1.0);
        return;
    }

    // 地球和月亮都用太阳中心作为点光源。
    vec3 toSun = sun.xyz - worldPos;
    vec3 L = normalize(toSun);
    float diffuse = max(dot(N, L), 0.0);
    float distance2 = dot(toSun, toSun);
    float light = 0.17 + 1.30 * diffuse / (1.0 + 0.010 * distance2);
    vec3 result = base * light;

    // 地球向阳一侧的大气有一点蓝光。
    if (id == 1) {
        float rim = pow(1.0 - max(N.z, 0.0), 3.0);
        result += vec3(0.21, 0.55, 0.94) * rim * (0.12 + diffuse);
    }
    color = vec4(result, 1.0);
}
