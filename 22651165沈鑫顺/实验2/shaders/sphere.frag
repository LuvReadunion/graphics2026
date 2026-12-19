#version 120
varying vec3 position;
varying vec3 normal;
varying vec2 uv;
uniform sampler2D surfaceMap, nightMap, cloudMap;
uniform vec3 sun, blocker;
uniform float sunRadius, blockerRadius, drift;
uniform int body;
uniform bool lighting, textured, shadows;

// Compare the apparent disks at this fragment. Smooth the partial overlap.
float visibility(vec3 toSun) {
    vec3 b = blocker - position;
    float d = length(b);
    if (!shadows || d >= length(toSun) || dot(b, toSun) <= 0.0) return 1.0;
    float rs = asin(clamp(sunRadius / length(toSun), 0.0, 1.0));
    float rb = asin(clamp(blockerRadius / d, 0.0, 1.0));
    float angle = acos(clamp(dot(normalize(b), normalize(toSun)), -1.0, 1.0));
    float covered = min(1.0, rb * rb / (rs * rs));
    return 1.0 - covered * (1.0 - smoothstep(abs(rb - rs), rb + rs, angle));
}

void main() {
    vec3 n = normalize(normal);
    float rim = pow(1.0 - max(n.z, 0.0), 3.0);
    vec3 base = body == 0 ? vec3(1.0, 0.56, 0.14) :
                body == 1 ? vec3(0.17, 0.48, 0.86) : vec3(0.78, 0.76, 0.73);
    if (textured) base = texture2D(surfaceMap, uv).rgb;
    if (body == 0) {
        gl_FragColor = vec4(base * vec3(1.42, 1.2, 0.95) + vec3(0.16, 0.05, 0.0) * rim, 1.0);
        return;
    }
    if (body == 1 && textured) {
        float clouds = texture2D(cloudMap, uv + vec2(drift, 0.0)).r;
        base = mix(base, vec3(1.0), clouds * 0.78);
    }
    if (!lighting) { gl_FragColor = vec4(base, 1.0); return; }
    vec3 toSun = sun - position;
    vec3 light = normalize(toSun);
    float daylight = dot(n, light);
    float visible = visibility(toSun);
    float direct = visible * max(daylight, 0.0);
    vec3 color = base * (0.09 + 1.22 * direct);
    if (body == 1) {
        float specular = pow(max(dot(n, normalize(light + vec3(0,0,1))), 0.0), 42.0);
        color += vec3(0.22) * specular * direct;
        color += vec3(0.18, 0.52, 0.98) * rim * (0.25 + direct);
        if (textured) color += texture2D(nightMap, uv).rgb * (1.0 - smoothstep(-0.25, 0.08, daylight));
    } else {
        // Warm tint in the Earth's shadow is a visual cue, not a refraction model.
        color += base * vec3(0.48, 0.085, 0.025) * (1.0 - visible) * max(daylight, 0.0);
    }
    gl_FragColor = vec4(color, 1.0);
}
