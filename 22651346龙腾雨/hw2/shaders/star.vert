#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in float aSize;
layout (location = 2) in float aBrightness;

out float vBrightness;

uniform mat4 uView;
uniform mat4 uProjection;

void main()
{
    vBrightness = aBrightness;
    // 消除相机平移分量，使星空始终位于无限远处
    mat4 viewNoTrans = mat4(mat3(uView));
    vec4 clipPos = uProjection * viewNoTrans * vec4(aPos, 1.0);
    gl_Position = clipPos.xyww; // 深度锁定在远平面 (z/w = 1.0)
    gl_PointSize = aSize;
}
