#version 120
varying vec3 position, normal, local;
varying vec2 uv;
uniform sampler2D surface;
uniform vec3 sun;
uniform int body;
uniform bool lighting, textured;

float hash(vec3 p){
    p = fract(p*.1031);
    p += dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise(vec3 p){
    vec3 i=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    vec3 x=vec3(1,0,0), y=x.zxy, z=x.yzx;
    return mix(mix(mix(hash(i),hash(i+x),f.x),mix(hash(i+y),hash(i+y+x),f.x),f.y),
               mix(mix(hash(i+z),hash(i+z+x),f.x),mix(hash(i+y+z),hash(i+y+z+x),f.x),f.y),f.z);
}
void main(){
    vec3 N=normalize(normal), V=vec3(0,0,1);
    float rim=pow(1.-max(0.,N.z),3.);
    vec3 color;
    if(body==0){
        // 3D turbulence avoids seams at the poles.
        vec3 p=local*8.;
        float t=.5;
        if(textured){
            p+=noise(p)*1.7;
            t=.35*noise(p)+.27*noise(p*3.)+.22*noise(p*9.)+.16*noise(p*25.);
        }
        color=mix(vec3(1.,.21,.015),vec3(1.1,1.,.54),smoothstep(.22,.78,t));
        color+=vec3(.1,.22,.16)*rim;
    }else{
        vec3 base=textured ? texture2D(surface,uv).rgb : vec3(.85);
        vec3 L=normalize(sun-position);
        float diffuse=max(dot(N,L),0.);
        float spec=pow(max(dot(reflect(-L,N),V),0.),32.)*step(.001,diffuse);
        color=base*.14;
        if(lighting){
            color+=base*1.35*diffuse+vec3(body==1?.24:.06)*spec;
            if(body==1 && textured)
                color+=vec3(.22,.56,1.)*rim*(.22+diffuse);
        }
    }
    gl_FragColor=vec4(color,1.);
}
