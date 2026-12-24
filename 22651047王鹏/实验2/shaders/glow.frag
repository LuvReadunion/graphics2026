#version 330 core
in vec2 uv;
out vec4 fragment;
uniform vec2 resolution;
uniform vec2 sunPixel;
uniform float sunRadius;
void main(){
    float d=length(gl_FragCoord.xy-sunPixel)/sunRadius;
    if(d<1.0 || d>3.8)discard;
    float a=0.28*exp(-3.3*(d-1.0))+0.025*exp(-1.0*(d-1.0));
    fragment=vec4(1.0,0.37,0.06,a);
}
