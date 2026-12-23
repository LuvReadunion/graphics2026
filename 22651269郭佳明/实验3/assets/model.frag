#version 120

/* Three studio lights, all defined in eye space so the rig follows the camera. */
uniform vec3 uKeyDir;
uniform vec3 uKeyColor;
uniform vec3 uFillDir;
uniform vec3 uFillColor;
uniform vec3 uRimDir;
uniform vec3 uRimColor;
uniform float uExposure;
uniform float uTime;
uniform float uWire;

varying vec3 vNormalEye;
varying vec3 vPositionEye;
varying vec3 vDiffuse;
varying vec3 vSpecColor;
varying vec3 vEmissive;
varying float vShininess;

vec3 diffuseTerm(vec3 N, vec3 L, vec3 lightColor, vec3 Kd)
{
    return lightColor * Kd * max(dot(N, L), 0.0);
}

vec3 specularTerm(vec3 N, vec3 V, vec3 L, vec3 lightColor, vec3 Ks, float shininess)
{
    float ndl = max(dot(N, L), 0.0);
    if (ndl <= 0.0)
        return vec3(0.0);
    vec3 H = normalize(L + V);
    return lightColor * Ks * pow(max(dot(N, H), 0.0), shininess);
}

/* Soft shoulder: linear below 0.70, then smoothly compressed towards 1.0. */
float shoulder(float x)
{
    const float knee = 0.70;
    return x < knee ? x : knee + (1.0 - knee) * (1.0 - exp(-(x - knee) / (1.0 - knee)));
}

void main()
{
    if (uWire > 0.5) {
        gl_FragColor = vec4(0.34, 0.86, 1.0, 0.62);
        return;
    }

    vec3 N = normalize(vNormalEye);
    vec3 V = normalize(-vPositionEye);
    vec3 Kd = vDiffuse;
    vec3 Ks = vSpecColor;
    float shininess = clamp(vShininess, 1.0, 512.0);

    /* Hemisphere ambient: cool sky from above, deep blue bounce from the floor. */
    float hemi = N.y * 0.5 + 0.5;
    vec3 ambient = Kd * mix(vec3(0.055, 0.075, 0.12), vec3(0.26, 0.36, 0.52), hemi);

    vec3 Lk = normalize(uKeyDir);
    vec3 Lf = normalize(uFillDir);
    vec3 Lr = normalize(uRimDir);

    vec3 color = ambient;
    color += diffuseTerm(N, Lk, uKeyColor, Kd);
    color += diffuseTerm(N, Lf, uFillColor, Kd);
    color += diffuseTerm(N, Lr, uRimColor, Kd);
    color += specularTerm(N, V, Lk, uKeyColor, Ks, shininess) * 0.85;
    color += specularTerm(N, V, Lf, uFillColor, Ks, shininess) * 0.55;
    color += specularTerm(N, V, Lr, uRimColor, Ks, shininess) * 0.65;

    /* Emissive materials (reactor, beacon) glow, pulsing gently and brightening
       at grazing angles. */
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.0);
    float pulse = 0.82 + 0.18 * sin(uTime * 2.2);
    color += vEmissive * (pulse + 0.75 * fresnel);

    color *= uExposure;
    color = vec3(shoulder(color.r), shoulder(color.g), shoulder(color.b));
    gl_FragColor = vec4(color, 1.0);
}
