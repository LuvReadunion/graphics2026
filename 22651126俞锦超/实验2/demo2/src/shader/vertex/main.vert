#version 330 core

// ============================================================
// 动漫化渲染（自定义顶点着色器）
//
// 与 base.vert 保持完全一致的接口约定，因此：
//   * 只替换本文件时，base.frag 仍可直接使用；
//   * 只替换 main.frag 时，base.vert 也能与本文件配合。
//
// 动漫赛璐璐风格的分层明暗需要在片段着色器中用屏幕导数
// 做抗锯齿硬边界，所以顶点阶段只负责把世界空间位置、法线、
// UV 稳定地传给片段着色器，不做透视相关的明暗插值。
// ============================================================

layout(location = 0) in vec3 aPos;       // 模型空间位置
layout(location = 1) in vec3 aNormal;    // 模型空间法线
layout(location = 2) in vec2 aTexCoord;  // 纹理坐标

uniform mat4 uModel;         // 模型矩阵
uniform mat4 uView;          // 观察矩阵
uniform mat4 uProjection;    // 投影矩阵
uniform mat3 uNormalMatrix;  // 法线矩阵 = transpose(inverse(mat3(uModel)))

out vec3 vWorldPos;   // 世界空间位置（片段中计算视线方向）
out vec3 vNormal;     // 世界空间法线（用于光照分层与轮廓）
out vec2 vTexCoord;   // 纹理坐标

void main() {
    vec4 worldPosition = uModel * vec4(aPos, 1.0);

    vWorldPos = worldPosition.xyz;
    // 使用法线矩阵并归一化，保证非均匀缩放下法线方向正确，
    // 片段着色器的硬边分层（dot(N, L)）才能保持稳定。
    vNormal = normalize(uNormalMatrix * aNormal);
    vTexCoord = aTexCoord;

    gl_Position = uProjection * uView * worldPosition;
}
