#version 120

uniform sampler2D uTexture;
uniform vec3 uLightPosView;   /* 太阳点光源在观察空间中的位置 */
uniform int uIsSun;           /* 1 表示当前绘制太阳，0 表示地球/月球 */
uniform int uLightEnabled;    /* 1 表示太阳光源开启，0 表示关闭太阳光源 */
uniform float uShininess;     /* 镜面高光指数 */
uniform float uSpecStrength;  /* 镜面高光强度 */

varying vec3 vViewPos;
varying vec3 vViewNormal;
varying vec2 vTexCoord;

void main(void)
{
    vec3 texColor = texture2D(uTexture, vTexCoord).rgb;
    vec3 N = normalize(vViewNormal);
    vec3 V = normalize(-vViewPos);

    vec3 finalColor;
    if (uLightEnabled == 0) {
        /* 太阳光源关闭：仅保留极微弱的环境光 */
        finalColor = (uIsSun == 1 ? 0.14 : 0.07) * texColor;
    } else if (uIsSun == 1) {
        /* 太阳作为光源自发光 */
        finalColor = texColor * 1.15;
    } else {
        /* 完整冯氏（Phong）光照模型：微弱环境光 + 漫反射 + 镜面高光 + 距离衰减 */
        vec3 lightVec = uLightPosView - vViewPos;
        float dist = length(lightVec);
        vec3 L = lightVec / max(dist, 0.0001);
        vec3 R = reflect(-L, N);

        float atten = 1.0 / (1.0 + 0.015 * dist + 0.004 * dist * dist);
        float diff = max(dot(N, L), 0.0);
        float spec = 0.0;
        if (diff > 0.0) {
            spec = pow(max(dot(R, V), 0.0), uShininess);
        }

        vec3 sunColor = vec3(1.0, 0.96, 0.88);
        vec3 ambient  = 0.07 * texColor;
        vec3 diffuse  = 1.15 * diff * texColor * sunColor * atten;
        vec3 specular = uSpecStrength * spec * sunColor * atten;

        finalColor = ambient + diffuse + specular;
    }

    gl_FragColor = vec4(clamp(finalColor, 0.0, 1.0), 1.0);
}
