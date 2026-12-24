#version 330 core

layout (location = 0) in vec3 aPos;      // 顶点局部坐标
layout (location = 1) in vec3 aNormal;   // 顶点局部法向量
layout (location = 2) in vec2 aTexCoord; // 纹理坐标 (UV)

out vec3 vFragPos;   // 世界空间片段位置
out vec3 vNormal;    // 世界空间法向量
out vec2 vTexCoord;  // 传递给片段着色器的 UV

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat3 uNormalMatrix; // CPU 端预计算的 transpose(inverse(mat3(uModel)))

void main()
{
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vFragPos  = worldPos.xyz;
    vNormal   = normalize(uNormalMatrix * aNormal);
    vTexCoord = aTexCoord;

    gl_Position = uProjection * uView * worldPos;
}
