#version 120
varying vec2 uv;
varying vec3 normal, position;

void main() {
    position = (gl_ModelViewMatrix * gl_Vertex).xyz;
    normal = gl_NormalMatrix * gl_Normal;
    uv = gl_MultiTexCoord0.st;
    gl_Position = gl_ProjectionMatrix * vec4(position, 1.0);
}
