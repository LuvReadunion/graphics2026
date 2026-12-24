#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 texCoord;

uniform vec3 center;
uniform vec3 scale;
uniform vec2 halfView;

out vec3 worldPos;
out vec3 normal;
out vec2 uv;

void main() {
    worldPos = center + position * scale;
    normal = position;  // 单位球上，顶点坐标正好就是朝外的法线
    uv = texCoord;

    // 正交投影。z 越大，离相机越近。
    gl_Position = vec4(worldPos.xy / halfView, -worldPos.z / 10.0, 1.0);
}
