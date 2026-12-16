#version 120

uniform sampler2D surfaceMap;
uniform vec3 sunPositionEye;
uniform int emissive;
uniform int lightingEnabled;
uniform float shine;

varying vec3 positionEye;
varying vec3 normalEye;
varying vec2 uv;

void main()
{
    vec3 texel = texture2D(surfaceMap, uv).rgb;
    if (lightingEnabled == 0) {
        gl_FragColor = vec4(texel, 1.0);
        return;
    }

    vec3 albedo = pow(texel, vec3(2.2));
    if (emissive != 0) {
        vec3 emission = albedo * vec3(1.24, 1.10, 0.95);
        gl_FragColor = vec4(pow(emission, vec3(1.0 / 2.2)), 1.0);
        return;
    }

    vec3 toSun = sunPositionEye - positionEye;
    float distanceSquared = max(dot(toSun, toSun), 0.0001);
    vec3 L = toSun * inversesqrt(distanceSquared);
    vec3 N = normalize(normalEye);
    vec3 V = normalize(-positionEye);
    vec3 H = normalize(L + V);
    float diffuse = max(dot(N, L), 0.0);
    float specular = diffuse > 0.0 ? shine * pow(max(dot(N, H), 0.0), 24.0) : 0.0;
    float attenuation = 1.2 / (1.0 + 0.018 * distanceSquared);
    vec3 sunlight = vec3(1.0, 0.87, 0.68);
    vec3 color = 0.075 * albedo + attenuation * sunlight * (diffuse * albedo + specular);
    gl_FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
