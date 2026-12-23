#version 120
varying vec3 pos, norm, localPos;
varying vec4 shadowCoord;
uniform vec3 eye, kd, ks, ke, enabled;
uniform float gloss, spread;
uniform int kind;
uniform bool useShadow, wire, post;
uniform sampler2D imageRGB;
uniform vec2 texel;
uniform sampler2D depthMap;

float hash(vec2 p) {
    vec3 v = fract(p.xyx * vec3(.1031,.1030,.0973));
    v += dot(v,v.yxz+33.33);
    return fract((v.x+v.y)*v.z);
}
float grain(vec2 p) {
    vec2 q=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(q),hash(q+vec2(1,0)),f.x),
               mix(hash(q+vec2(0,1)),hash(q+vec2(1)),f.x),f.y);
}
float visibility(float nl) {
    if(!useShadow || nl<=.0) return 1.;
    vec3 q=shadowCoord.xyz/shadowCoord.w*.5+.5;
    if(any(lessThan(q,vec3(0))) || any(greaterThan(q,vec3(1)))) return 1.;
    float bias=.00024+.00074*(1.-nl);
    float lit=0.;
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++)
        lit+=step(q.z-bias,texture2D(depthMap,q.xy+vec2(float(x),float(y))/2048.).r);
    return mix(.24,1.,lit/9.);
}
vec3 lamp(vec3 point,vec3 energy,vec3 N,vec3 V,vec3 albedo,float exponent,float shadow) {
    vec3 delta=point-pos;
    vec3 L=normalize(delta), H=normalize(L+V);
    float nl=max(dot(N,L),0.);
    float highlight=pow(max(dot(N,H),0.),exponent)*smoothstep(0.,.1,nl);
    return energy*shadow*(albedo*nl+ks*highlight*.84)/(1.+.000038*dot(delta,delta));
}
// Reflected rectangular strips stand in for studio softboxes above the watch.
float strip(float d,float w,float blur) {
    return 1.-smoothstep(w-blur,w+blur,abs(d));
}
// Reconstruct the eye-space distance for the 0.15 .. 950 mm perspective lens.
float eyeZ(vec2 uv){
    float d=texture2D(depthMap,uv).r;
    return 142.5 / (950.0-949.85*d);
}
float shade(vec2 uv, float d, float r){
    float delta=d-eyeZ(uv);
    return clamp(delta/r,-1.,1.)*(1.-smoothstep(r*1.4,r*6.,abs(delta)));
}
vec3 resolveFrame(){
    vec2 uv=gl_FragCoord.xy*texel;
    vec3 c=texture2D(imageRGB,uv).rgb;
    float z=eyeZ(uv);
    if(z>900. || wire)return c;
    // Opposite pairs cancel on flat slanted faces and darken recesses.
    vec2 axis=vec2(.943,.333);
    float ao=0.;
    for(int i=0;i<9;i++){
        float s=1.6+float(i)*1.17;
        vec2 v=axis*texel*s;
        float r=max(.024,z*texel.y*s*.62);
        ao+=max(0.,shade(uv+v,z,r)+shade(uv-v,z,r)-.10);
        axis=mat2(.362,.932,-.932,.362)*axis;
    }
    return c*(1.-min(.45,ao*.061));
}
void main(){
    if(post){gl_FragColor=vec4(resolveFrame(),1.);return;}
    if(wire){gl_FragColor=vec4(mix(vec3(.39,.73,.88),kd,.44),1);return;}
    vec3 N=normalize(norm), V=normalize(eye-pos);
    if(dot(N,V)<0.) N=-N;
    vec3 base=kd;
    float power=gloss;
    float radius=length(localPos.xy);
    if(kind==2){ // brushed dial, with fine circular engraving
        float a=atan(localPos.y,localPos.x);
        float sun=.5+.5*cos(2.*a-1.4+V.x*3.-V.y);
        float furrow=sin(radius*63.)*exp(-14.*fwidth(radius));
        base*=.63+.62*sun+.055*furrow+.12*(hash(floor(a*1700.)*vec2(1,2))-.5);
        base*=.55+.45*smoothstep(0.,1.2,17.5-radius);
    }
    if(kind==3){ // leather
        vec2 uv=vec2(localPos.x,atan(localPos.y,localPos.z+33.)*31.);
        float h=grain(uv*3.4)+.5*grain(uv*11.);
        base*=.74+.30*h;
        N=normalize(N+vec3(h-.75,grain(uv.yx*5.)-.5,0.)*.095);
    }
    vec3 key=vec3(-62.,74.,86.+spread*64.);
    float shadow=visibility(dot(N,normalize(key-pos)));
    vec3 c=base*(.155+.055*N.y);
    c+=enabled.x*lamp(key,vec3(1.25,1.11,.96),N,V,base,power,shadow);
    c+=enabled.y*lamp(vec3(79.,-14.,52.+spread*64.),vec3(.54,.70,.93),N,V,base,power,1.);
    c+=enabled.z*lamp(vec3(36.,67.,-99.),vec3(.96,1.19,1.52),N,V,base,power,1.);
    vec3 R=reflect(-V,N);
    float edge=pow(1.-max(dot(N,V),0.),3.);
    if(kind==1 || kind==5) {
        float rough=kind==5?.22:.06;
        float window=strip(R.x+.29*R.y+.51,.165,rough);
        float side=strip(R.x-.17*R.z-.53,.19,rough);
        float ceiling=strip(R.y-.30*R.x-.66,.15,rough);
        vec3 env=vec3(1.,.91,.77)*enabled.x*window*shadow+
            vec3(.71,.86,1.)*enabled.y*side+vec3(.70,.86,1.)*enabled.z*ceiling;
        float horizon=.42+.4*smoothstep(-.29,.01,R.y)+.18*edge;
        c=c*horizon+env*(.08+.87*base)*(.67+.33*edge)+.055*base;
        c+=edge*vec3(.08,.12,.18)*enabled.z;
        if(kind==5)c*=.96+.08*grain(vec2(localPos.z*99.,radius*90.));
    }
    if(kind==4) c=max(c,base*.72);
    if(kind==2) {
        c+=vec3(.015,.039,.075)*edge;
        c*=vec3(.82,.84,.88);
    }
    c+=max(ke,vec3(0.));
    // A soft highlight roll-off preserves the colour of the gold edges.
    vec3 over=max(c-.76,vec3(0));
    c=min(c,vec3(.76))+.24*(1.-exp(-over*4.1667));
    gl_FragColor=vec4(c,1.);
}
