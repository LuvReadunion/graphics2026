#version 330 core
in vec3 pos;
in vec3 normal;
in vec3 color;
in vec3 emission;

uniform vec3 eye;
uniform bvec3 lights;
out vec4 fragColor;

// Blinn-Phong 光照。L 指向光源，V 指向相机。
vec3 lighting(vec3 L, vec3 lightColor, vec3 N, vec3 V)
{
    float diffuse = max(dot(N, L), 0.0);
    vec3 H = normalize(L + V);
    float specular = 0.0;
    if (diffuse > 0.0)
        specular = pow(max(dot(N, H), 0.0), 48.0);
    return lightColor * (color * diffuse + 0.13 * specular);
}

vec3 pointLight(vec3 lightPos, vec3 lightColor, vec3 N, vec3 V)
{
    vec3 ray = lightPos - pos;
    float d = length(ray);
    float attenuation = 1.0 / (1.0 + 0.35 * d + 0.44 * d * d);
    return attenuation * lighting(normalize(ray), lightColor, N, V);
}

void main()
{
    vec3 N = normalize(normal);
    vec3 V = normalize(eye - pos);
    vec3 result = color * vec3(0.31, 0.34, 0.40) + emission;

    // 一盏平行光，两盏位置和颜色不同的点光源。
    if (lights.x)
        result += lighting(normalize(vec3(-0.6, 1.0, 0.55)), vec3(0.80, 0.75, 0.67), N, V);
    if (lights.y)
        result += pointLight(vec3(1.2, 0.5, 1.1), vec3(1.18, 0.74, 0.46), N, V);
    if (lights.z)
        result += pointLight(vec3(1.0, 1.35, -0.55), vec3(0.42, 1.03, 1.68), N, V);

    // 三盏灯同时开启时，把过亮的部分压回显示范围。
    vec3 bright = max(result - 0.75, 0.0);
    result = min(result, 0.75) + 0.25 * bright / (bright + 0.25);
    fragColor = vec4(result, 1.0);
}
