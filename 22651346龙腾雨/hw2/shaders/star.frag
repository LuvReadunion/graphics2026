#version 330 core

in float vBrightness;
out vec4 FragColor;

void main()
{
    // 将方形点精灵裁剪为柔和圆点星光
    vec2 d = gl_PointCoord - vec2(0.5);
    float r = length(d);
    if (r > 0.5) {
        discard;
    }
    float alpha = smoothstep(0.5, 0.05, r) * vBrightness;
    vec3 starColor = mix(vec3(0.75, 0.85, 1.0), vec3(1.0, 0.96, 0.88), vBrightness);
    FragColor = vec4(starColor, alpha);
}
