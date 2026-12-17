#version 120
varying vec3 position, normal, local;
varying vec2 uv;
void main(){
    position = vec3(gl_ModelViewMatrix * gl_Vertex);
    normal = gl_NormalMatrix * gl_Normal;
    local = gl_Vertex.xyz;
    uv = gl_MultiTexCoord0.xy;
    gl_Position = gl_ProjectionMatrix * vec4(position,1.);
}
