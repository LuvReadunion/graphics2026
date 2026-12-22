#version 120

attribute vec3 aPosition;
attribute vec3 aNormal;
attribute vec2 aTexCoord;

uniform mat4 uProjection;
uniform mat4 uModelView;
uniform mat3 uNormalMatrix;

varying vec3 vNormalEye;
varying vec3 vPositionEye;
varying vec2 vTexCoord;

void main()
{
    vec4 positionEye = uModelView * vec4(aPosition, 1.0);
    vPositionEye = positionEye.xyz;
    vNormalEye = normalize(uNormalMatrix * aNormal);
    vTexCoord = aTexCoord;
    gl_Position = uProjection * positionEye;
}
