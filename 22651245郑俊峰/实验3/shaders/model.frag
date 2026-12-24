#version 120

uniform sampler2D shadowMap;
uniform vec3 eye;
uniform vec3 lights;
uniform bool ground;

varying vec3 position;
varying vec3 normal;
varying vec4 material;
varying vec3 shadowCoord;

float visibility()
{
    if (min(shadowCoord.x, shadowCoord.y) <= 0.0 ||
        max(shadowCoord.x, shadowCoord.y) >= 1.0) return 1.0;
    float sum = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            vec2 offset = vec2(float(x), float(y)) / 2048.0;
            float depth = texture2D(shadowMap, shadowCoord.xy + offset).r;
            sum += step(shadowCoord.z - 0.00018, depth);
        }
    }
    return sum / 9.0;
}

vec3 illuminate(vec3 n, vec3 v, vec3 l, vec3 tint, vec3 base)
{
    float diffuse = max(dot(n, l), 0.0);
    vec3 halfVector = normalize(v + l);
    float gloss = pow(max(dot(n, halfVector), 0.0), 36.0);
    return tint * diffuse * (base + 0.16 * gloss);
}

void main()
{
    vec3 n = normalize(normal);
    vec3 v = normalize(eye - position);
    if (dot(n, v) < 0.0) n = -n;
    float shade = visibility();
    if (ground) {
        vec2 tile = position.xz * 5.0;
        vec2 edge = abs(fract(tile - 0.5) - 0.5) / max(fwidth(tile), vec2(0.0001));
        float grid = 1.0 - min(min(edge.x, edge.y), 1.0);
        float r = length(position.xz);
        vec3 stone = vec3(0.155, 0.204, 0.245) + 0.043 * grid;
        stone *= 1.0 - 0.62 * lights.x * (1.0 - shade) - 0.21 * exp(-r * r * 1.9);
        gl_FragColor = vec4(mix(stone, vec3(0.078, 0.107, 0.155), smoothstep(0.65, 4.0, r)), 1.0);
        return;
    }

    vec3 base = material.rgb;
    vec3 color = base * vec3(0.195, 0.205, 0.235);
    vec3 key = normalize(vec3(-0.412, 0.743, 0.527));
    vec3 fill = normalize(vec3(0.9, 0.35, 0.48));
    vec3 rim = vec3(0.24, 0.87, -0.96) - position;
    float attenuation = 1.0 / (1.0 + 0.42 * dot(rim, rim));

    color += lights.x * shade * illuminate(n, v, key, vec3(1.18, 1.00, 0.79), base);
    color += lights.y * illuminate(n, v, fill, vec3(0.38, 0.63, 0.94), base);
    color += lights.z * attenuation * illuminate(n, v, normalize(rim), vec3(1.65, 0.80, 0.39), base);
    color += material.a * base * vec3(1.00, 0.83, 0.55);
    gl_FragColor = vec4(color, 1.0);
}
