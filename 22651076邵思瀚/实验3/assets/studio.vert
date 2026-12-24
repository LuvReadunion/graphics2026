#version 120
varying vec3 pos, norm, localPos;
varying vec4 shadowCoord;
uniform mat4 lightVP;
void main() {
    // The model transform is stored in MODELVIEW, the camera in PROJECTION.
    vec4 world = gl_ModelViewMatrix * gl_Vertex;
    pos = world.xyz;
    norm = gl_NormalMatrix * gl_Normal;
    localPos = gl_Vertex.xyz;
    shadowCoord = lightVP * world;
    gl_Position = gl_ProjectionMatrix * world;
}
