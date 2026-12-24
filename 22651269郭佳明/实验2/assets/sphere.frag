#version 120

uniform sampler2D uSurfaceMap;
uniform vec3 uSunPositionEye;
uniform vec3 uEyePositionEye;
uniform int uLightingEnabled;
uniform int uEmissive;
uniform float uShininess;
uniform float uSelected;

varying vec3 vNormalEye;
varying vec3 vPositionEye;
varying vec2 vTexCoord;

void main()
{
    vec4 texel = texture2D(uSurfaceMap, vTexCoord);
    vec3 color = texel.rgb;

    if (uLightingEnabled == 1 && uEmissive == 0) {
        /* All vectors live in eye space so the point light can move with the camera. */
        vec3 normal = normalize(vNormalEye);
        vec3 lightDir = normalize(uSunPositionEye - vPositionEye);
        vec3 viewDir = normalize(uEyePositionEye - vPositionEye);

        float diffuse = max(dot(normal, lightDir), 0.0);
        /* Slight rim on the dark side so the silhouette stays readable. */
        float rim = max(dot(-normal, lightDir), 0.0) * 0.35;
        diffuse = max(diffuse, rim);

        vec3 halfDir = normalize(lightDir + viewDir);
        float specular = 0.0;
        if (uShininess > 0.0) {
            float exponent = max(uShininess * 300.0, 1.0);
            specular = pow(max(dot(normal, halfDir), 0.0), exponent);
        }

        /* Blinn-Phong: ambient + diffuse + specular */
        color = texel.rgb * (0.18 + 0.86 * diffuse)
              + vec3(1.0, 0.96, 0.88) * specular * 0.45;
    }

    /* Selected body gets a cyan fresnel rim so the highlight is visible
       even when the lighting is switched off. */
    if (uSelected > 0.5) {
        vec3 selectedNormal = normalize(vNormalEye);
        vec3 selectedView = normalize(uEyePositionEye - vPositionEye);
        float rimAmount = pow(1.0 - max(dot(selectedNormal, selectedView), 0.0), 2.0);
        color = mix(color, vec3(0.35, 0.85, 1.0), 0.16 + 0.55 * rimAmount);
    }

    gl_FragColor = vec4(color, 1.0);
}
