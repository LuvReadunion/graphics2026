#version 330 core

// ============================================================
// 默认顶点着色器（base）：
// 当 src/shader/vertex/main.vert 为空时，渲染管线自动使用本文件。
//
// 约定给所有物体统一传递世界空间位置、法线和 UV，
// 片段着色器只关心光照与纹理，不重复做矩阵变换。
// ============================================================

layout(location = 0) in vec3 aPos;       // 模型空间位置
layout(location = 1) in vec3 aNormal;    // 模型空间法线
layout(location = 2) in vec2 aTexCoord;  // 纹理坐标

uniform mat4 uModel;         // 模型矩阵
uniform mat4 uView;          // 观察矩阵
uniform mat4 uProjection;    // 投影矩阵
uniform mat3 uNormalMatrix;  // 法线矩阵 = transpose(inverse(mat3(uModel)))

out vec3 vWorldPos;   // 世界空间位置（用于高光与视线方向）
out vec3 vNormal;     // 世界空间法线
out vec2 vTexCoord;   // 传给片段的 UV

void main() {
    vec4 worldPosition = uModel * vec4(aPos, 1.0);

    vWorldPos = worldPosition.xyz;
    vNormal = normalize(uNormalMatrix * aNormal);
    vTexCoord = aTexCoord;

    gl_Position = uProjection * uView * worldPosition;
}
