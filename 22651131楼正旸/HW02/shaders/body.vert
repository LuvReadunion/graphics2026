#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
uniform mat4 model;
uniform mat4 viewProjection;

out vec3 P;   // 世界坐标
out vec3 N;   // 世界法线
out vec2 UV;

void main() {
    vec4 world = model * vec4(position, 1.0);
    P = world.xyz;
    // 单位球法线就是顶点方向。本例只有旋转和等比缩放，平移不作用于方向。
    N = mat3(model) * position;
    UV = uv;
    gl_Position = viewProjection * world;
}
