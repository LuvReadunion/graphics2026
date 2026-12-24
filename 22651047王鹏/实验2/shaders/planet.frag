#version 330 core
in vec3 worldPosition;
in vec3 worldNormal;
in vec2 uv;
out vec4 fragment;
uniform sampler2D surfaceMap;
uniform vec3 cameraPosition;
uniform int body;
uniform bool lightingEnabled;
uniform bool textureEnabled;
uniform bool selected;
void main(){
    vec3 base=textureEnabled?texture(surfaceMap,uv).rgb:
        (body==0?vec3(1.0,0.39,0.045):(body==1?vec3(0.12,0.35,0.65):vec3(0.45)));
    vec3 N=normalize(worldNormal),V=normalize(cameraPosition-worldPosition);
    float rim=pow(1.0-max(dot(N,V),0.0),3.0);
    // 太阳位于原点：其余天体的照明方向随公转位置变化。
    vec3 delta=-worldPosition;
    vec3 L=normalize(delta);
    float diffuse=max(dot(N,L),0.0);
    if(body==3){
        fragment=vec4(0.14,0.48,1.0,rim*0.48*(lightingEnabled?(0.18+0.82*diffuse):1.0));
        return;
    }
    vec3 color;
    if(body==0){
        color=base*2.0*(0.78+0.22*max(dot(N,V),0.0));
    }else if(!lightingEnabled){
        color=base;
    }else{
        float attenuation=1.0/(1.0+0.008*dot(delta,delta));
        vec3 H=normalize(L+V);
        float water=body==1?smoothstep(0.01,0.12,base.b-base.r):0.05;
        float specular=diffuse>0.0?pow(max(dot(N,H),0.0),64.0)*water*0.42:0.0;
        color=base*(0.035+1.6*attenuation*diffuse)+vec3(specular);
    }
    if(selected)color+=vec3(0.10,0.30,0.40)*rim;
    fragment=vec4(pow(max(color,vec3(0.0)),vec3(1.0/2.2)),1.0);
}
