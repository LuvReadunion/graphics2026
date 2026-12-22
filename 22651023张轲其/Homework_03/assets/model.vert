#version 120
// The loader centers and scales the mesh once, so gl_Vertex is in world space.
uniform mat4 lightPV;
varying vec3 pos, normal, albedo, emission, shadowPos;
void main() {
    pos = gl_Vertex.xyz;
    normal = gl_Normal;
    albedo = gl_Color.rgb;
    emission = gl_MultiTexCoord0.xyz;
    shadowPos = (lightPV * gl_Vertex).xyz * 0.5 + 0.5;
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
