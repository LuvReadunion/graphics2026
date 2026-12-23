#version 120

attribute vec3 aPosition;
attribute vec3 aNormal;
attribute vec3 aDiffuse;
attribute vec3 aSpecColor;
attribute vec3 aEmissive;
attribute float aShininess;

uniform mat4 uProjection;
uniform mat4 uModelView;
uniform mat3 uNormalMatrix;

varying vec3 vNormalEye;
varying vec3 vPositionEye;
varying vec3 vDiffuse;
varying vec3 vSpecColor;
varying vec3 vEmissive;
varying float vShininess;

void main()
{
    vec4 positionEye = uModelView * vec4(aPosition, 1.0);
    vPositionEye = positionEye.xyz;
    vNormalEye = normalize(uNormalMatrix * aNormal);
    vDiffuse = aDiffuse;
    vSpecColor = aSpecColor;
    vEmissive = aEmissive;
    vShininess = aShininess;
    gl_Position = uProjection * positionEye;
}
