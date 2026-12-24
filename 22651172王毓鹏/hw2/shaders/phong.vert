#version 120

varying vec3 vViewPos;
varying vec3 vViewNormal;
varying vec2 vTexCoord;

void main(void)
{
    /* 将顶点坐标与法向量变换到观察空间，用于片段着色器光照计算 */
    vec4 viewPos = gl_ModelViewMatrix * gl_Vertex;
    vViewPos = viewPos.xyz;
    vViewNormal = normalize(gl_NormalMatrix * gl_Normal);
    vTexCoord = gl_MultiTexCoord0.st;

    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
