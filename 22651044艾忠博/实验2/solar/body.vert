#version 120
varying vec3 position, normal;
varying vec2 uv;
void main() {
    position = (gl_ModelViewMatrix * gl_Vertex).xyz;
    normal = gl_NormalMatrix * gl_Normal;
    uv = gl_MultiTexCoord0.xy;
    gl_Position = gl_ProjectionMatrix * vec4(position, 1.0);
}
