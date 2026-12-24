#version 120

varying vec3 positionEye;
varying vec3 normalEye;
varying vec2 uv;

void main()
{
    vec4 position = gl_ModelViewMatrix * gl_Vertex;
    positionEye = position.xyz;
    normalEye = gl_NormalMatrix * gl_Normal;
    uv = gl_MultiTexCoord0.xy;
    gl_Position = gl_ProjectionMatrix * position;
}
