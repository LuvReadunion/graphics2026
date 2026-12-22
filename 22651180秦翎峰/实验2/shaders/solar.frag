#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform sampler2D uTex;
uniform vec3 uLightPos;
uniform vec3 uViewPos;
uniform vec3 uLightColor;

uniform int uUseTex;
uniform int uIsEmissive;
uniform int uLightMode;   /* 0: Blinn-Phong, 1: Diffuse Only, 2: Unlit Texture */
uniform int uSelected;

uniform float uAmbientStrength;
uniform float uSpecStrength;
uniform float uShininess;
uniform vec3 uSolidColor;
uniform float uGridFade;  /* >0 enables radial ground-grid fade */

out vec4 FragColor;

void main() {
    if (uUseTex == 0) {
        vec3 col = uSolidColor;
        if (uGridFade > 0.0) {
            float d = length(vWorldPos.xz);
            float fade = clamp(1.0 - d / uGridFade, 0.08, 1.0);
            float sunBoost = 0.65 + 0.55 / (1.0 + 0.04 * d * d);
            col = col * fade * sunBoost;
        }
        FragColor = vec4(col, 1.0);
        return;
    }

    vec3 texColor = texture(uTex, vTexCoord).rgb;
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uViewPos - vWorldPos);
    vec3 result;

    if (uIsEmissive == 1) {
        /* Sun: self-luminous star with warm corona limb highlight */
        float ndotv = clamp(dot(N, V), 0.0, 1.0);
        float limb = pow(1.0 - ndotv, 2.0);
        result = texColor * (0.95 + 0.25 * ndotv) + vec3(1.0, 0.42, 0.10) * limb * 0.48;
    } else if (uLightMode == 2) {
        /* Unlit texture mode (for comparison) */
        result = texColor;
    } else {
        /* Point light located at Sun center: Blinn-Phong lighting */
        vec3 toLight = uLightPos - vWorldPos;
        float dist = length(toLight);
        vec3 L = toLight / max(dist, 0.0001);
        float atten = 1.0 / (1.0 + 0.022 * dist + 0.003 * dist * dist);

        vec3 ambient = uAmbientStrength * texColor;
        float diff = max(dot(N, L), 0.0);
        vec3 diffuse = diff * texColor * uLightColor * atten * 1.35;

        vec3 specular = vec3(0.0);
        if (uLightMode == 0 && diff > 0.0) {
            vec3 H = normalize(L + V);
            float spec = pow(max(dot(N, H), 0.0), uShininess);
            specular = spec * uSpecStrength * uLightColor * atten;
        }
        result = ambient + diffuse + specular;
    }

    if (uSelected == 1) {
        float rim = pow(1.0 - clamp(dot(N, V), 0.0, 1.0), 2.2);
        result += vec3(0.35, 0.95, 1.0) * (0.14 + 0.72 * rim);
    }

    FragColor = vec4(clamp(result, 0.0, 1.0), 1.0);
}
