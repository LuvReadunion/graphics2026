#version 120
varying vec3 position;
varying vec3 normal;
varying vec2 uv;
void main() {
    vec4 eye = gl_ModelViewMatrix * gl_Vertex;
    position = eye.xyz;
    normal = normalize(gl_NormalMatrix * gl_Normal);
    uv = gl_MultiTexCoord0.xy;
    gl_Position = gl_ProjectionMatrix * eye;
}
