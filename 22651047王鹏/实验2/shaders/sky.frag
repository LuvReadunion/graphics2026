#version 330 core
in vec2 uv;
out vec4 fragment;
uniform vec2 resolution;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
void main(){
    vec2 p=gl_FragCoord.xy/resolution;
    vec3 color=mix(vec3(0.009,0.017,0.035),vec3(0.025,0.045,0.075),p.y);
    float haze=exp(-7.0*dot((p-vec2(0.6,0.55))*vec2(1.4,1.0),(p-vec2(0.6,0.55))*vec2(1.4,1.0)));
    color+=vec3(0.007,0.014,0.026)*haze;
    vec2 g=gl_FragCoord.xy/17.0,cell=floor(g);
    float seed=hash(cell);
    vec2 center=vec2(hash(cell+11.3),hash(cell+57.8))*0.7+0.15;
    float d=length(fract(g)-center);
    float star=(1.0-smoothstep(0.015,0.085,d))*step(0.955,seed);
    color+=mix(vec3(0.42,0.56,0.73),vec3(0.85,0.82,0.70),hash(cell+31.0))*star;
    fragment=vec4(color,1.0);
}
