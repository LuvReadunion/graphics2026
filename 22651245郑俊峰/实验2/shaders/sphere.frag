#version 120

uniform sampler2D surfaceMap;
uniform sampler2D nightMap;
uniform sampler2D cloudMap;
uniform vec3 sunEye;
uniform int body;
uniform bool lighting;
uniform bool textured;
uniform float cloudOffset;

varying vec3 positionEye;
varying vec3 normalEye;
varying vec2 uv;

const int SUN = 0;
const int EARTH = 1;

void main()
{
    vec3 n = normalize(normalEye);
    // Parallel view rays for the orthographic camera.
    vec3 v = vec3(0.0, 0.0, 1.0);
    float facing = clamp(dot(n, v), 0.0, 1.0);
    vec3 albedo = texture2D(surfaceMap, uv).rgb;
    if (body == SUN) {
        vec3 emission = textured ? albedo * vec3(1.24, 0.93, 0.72) : vec3(1.0, 0.67, 0.19);
        gl_FragColor = vec4(emission * (0.82 + 0.24 * sqrt(facing)), 1.0);
        return;
    }

    vec3 l = normalize(sunEye - positionEye);
    float incidence = dot(n, l);
    float diffuse = max(incidence, 0.0);
    float ocean = 0.0;
    if (!textured) {
        albedo = (body == EARTH) ? vec3(0.24, 0.53, 0.88) : vec3(0.75, 0.73, 0.69);
    } else if (body == EARTH) {
        float clouds = texture2D(cloudMap, uv + vec2(cloudOffset, 0.0)).r;
        ocean = smoothstep(0.03, 0.22, albedo.b - albedo.r) * (1.0 - clouds);
        albedo = mix(albedo, vec3(1.0), clouds * 0.90);
    }

    if (!lighting) {
        gl_FragColor = vec4(albedo, 1.0);
        return;
    }

    // Fixed exposure emphasizes the terminator despite the compressed orbital scale.
    vec3 color = albedo * (0.085 + 1.23 * pow(diffuse, 0.72));
    if (body == EARTH) {
        if (textured) {
            vec3 night = texture2D(nightMap, uv).rgb;
            color += night * (1.0 - smoothstep(-0.28, 0.10, incidence)) * 0.86;
            float highlight = pow(max(dot(reflect(-l, n), v), 0.0), 35.0);
            color += vec3(0.80, 0.86, 0.96) * ocean * diffuse * highlight;
        }
        float rim = pow(1.0 - facing, 3.0);
        color += vec3(0.15, 0.55, 1.0) * rim * (0.18 + 0.94 * smoothstep(-0.25, 0.65, incidence));
    }
    gl_FragColor = vec4(color, 1.0);
}
