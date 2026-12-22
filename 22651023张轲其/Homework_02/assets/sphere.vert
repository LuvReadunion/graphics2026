#version 120

varying vec3 positionEye;
varying vec3 normalEye;
varying vec2 uv;

void main()
{
    positionEye = vec3(gl_ModelViewMatrix * gl_Vertex);
    normalEye = gl_NormalMatrix * gl_Normal;
    uv = gl_MultiTexCoord0.st;
    gl_Position = gl_ProjectionMatrix * vec4(positionEye, 1.0);
}
