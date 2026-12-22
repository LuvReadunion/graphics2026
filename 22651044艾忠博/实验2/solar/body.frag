#version 120
varying vec3 position, normal;
varying vec2 uv;
uniform vec3 sun;
uniform sampler2D surface, nightMap;
uniform int body;
uniform bool lighting, textured, cities;

void main() {
    vec3 n = normalize(normal);
    vec3 base = textured ? texture2D(surface, uv).rgb : vec3(0.82);
    float rim = 1.0 - clamp(n.z, 0.0, 1.0);
    if (body == 0) {
        base *= vec3(1.35, 1.07, 0.78);
        base += vec3(0.7, 0.28, 0.06) * pow(rim, 2.0);
    } else if (lighting) {
        vec3 toSun = sun - position;
        vec3 l = normalize(toSun);
        float cosine = dot(n, l);
        float diffuse = max(cosine, 0.0);
        float attenuation = 1.0 / (1.0 + 0.032 * dot(toSun, toSun));

        // Parallel view rays in orthographic projection.
        vec3 halfDir = l + vec3(0.0, 0.0, 1.0);
        halfDir /= max(length(halfDir), 0.0001);
        float gloss = body == 1 ? 0.32 : 0.045;
        float specular = gloss * pow(max(dot(n, halfDir), 0.0), 48.0)
                       * smoothstep(0.0, 0.1, cosine);
        base = 0.105 * base + attenuation * (1.85 * diffuse * base + vec3(specular));

        if (body == 1) {
            if (cities && textured) {
                vec3 night = texture2D(nightMap, uv).rgb;
                float darkness = 1.0 - smoothstep(-0.22, 0.04, cosine);
                base += darkness * max(night - vec3(0.03,0.035,0.07), vec3(0.0))
                      * vec3(1.65,1.42,1.1);
            }
            base += vec3(0.20,0.52,1.0) * pow(rim,3.0) * (0.25 + diffuse);
        }
    }
    gl_FragColor = vec4(base,1.0);
}
