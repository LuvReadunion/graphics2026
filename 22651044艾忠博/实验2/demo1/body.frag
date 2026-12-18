#version 120
varying vec3 position, normal;
varying vec2 uv;
uniform vec3 sun;
uniform sampler2D surface;
uniform int body;
uniform bool lighting, textured;
void main() {
    vec3 n = normalize(normal);
    vec3 base = textured ? texture2D(surface, uv).rgb : vec3(0.82);
    float rim = 1.0 - max(n.z, 0.0);
    if (body == 0) {
        base *= vec3(1.35, 1.07, 0.78);
        base += vec3(0.7, 0.28, 0.06) * pow(rim, 2.0);
    } else if (lighting) {
        vec3 l = normalize(sun - position);
        float diffuse = max(dot(n,l), 0.0);
        base *= 0.14 + 1.36 * diffuse;
        if (body == 1) {
            base += vec3(0.20,0.52,1.0) * pow(rim,3.0) * (0.25 + diffuse);
        }
    }
    gl_FragColor = vec4(base,1.0);
}
