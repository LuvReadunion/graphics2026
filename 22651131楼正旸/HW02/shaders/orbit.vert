#version 330 core
layout(location=0) in vec3 point;
uniform mat4 viewProjection;
uniform vec3 center;
void main() {
    gl_Position = viewProjection * vec4(center + point, 1.0);
}
