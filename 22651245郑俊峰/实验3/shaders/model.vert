#version 120

uniform mat4 lightMatrix;
varying vec3 position;
varying vec3 normal;
varying vec4 material;
varying vec3 shadowCoord;

void main()
{
    // The OBJ coordinates were centered and normalized once on import.
    position = gl_Vertex.xyz;
    normal = gl_Normal;
    material = gl_Color;
    shadowCoord = (lightMatrix * gl_Vertex).xyz * 0.5 + 0.5;
    gl_Position = ftransform();
}
