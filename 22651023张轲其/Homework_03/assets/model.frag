#version 120
uniform sampler2DShadow depthMap;
uniform vec3 eye, sun, enabled, halfSize;
uniform bool floorPass;
varying vec3 pos, normal, albedo, emission, shadowPos;

float visibility(float cosine) {
    if (any(lessThan(shadowPos, vec3(0.0))) || any(greaterThan(shadowPos, vec3(1.0)))) return 1.0;
    vec3 p = shadowPos;
    p.z -= 0.00048 + 0.0008 * (1.0 - cosine);
    float sum = 0.0;
    for (int i=-1; i<=1; ++i)
        for (int j=-1; j<=1; ++j)
            sum += shadow2D(depthMap,p + vec3(float(i),float(j),0.0)/1536.0).r;
    return sum/9.0;
}

vec3 lantern(vec3 source,vec3 n) {
    vec3 d = source-pos;
    float cosine = max(0.0,dot(n,normalize(d)));
    return vec3(1.0,0.46,0.16) * (0.13+cosine)*2.55/(1.0+18.0*dot(d,d));
}

void main() {
    vec3 n = normalize(normal);
    vec3 v = normalize(eye-pos);
    vec3 base = albedo;
    float fade = 0.0;
    if (floorPass) {
        // A short grid fades into the background; the footprint darkens at the plinth.
        vec2 uv = pos.xz * 4.0;
        vec2 line = abs(fract(uv+0.5)-0.5)/max(fwidth(uv), vec2(0.0001));
        float grid = 1.0-smoothstep(0.0,0.85,min(line.x,line.y));
        float dist = length(max(abs(pos.xz)-halfSize.xz*0.83,vec2(0.0)));
        float ao = 0.42+0.58*smoothstep(0.0,0.54,dist);
        base = (vec3(0.245,0.305,0.338)+0.054*grid)*ao;
        fade = smoothstep(1.32,4.15,length(pos.xz));
    }
    float nl = max(dot(n,sun),0.0);
    float direct = nl*visibility(nl)*enabled.x;
    vec3 sky = mix(vec3(0.24,0.20,0.23),vec3(0.54,0.65,0.86),0.5+0.5*n.y);
    vec3 light = sky*(0.83+0.17*enabled.x) + direct*vec3(1.03,0.90,0.71);
    light += enabled.y*lantern(vec3(-0.73,-0.34,0.82),n);
    light += enabled.z*lantern(vec3( 0.79,-0.34,0.82),n);
    float spec = pow(max(dot(normalize(sun+v),n),0.0),32.0);
    vec3 rgb = base*light + vec3(0.09*direct*spec);
    // Colored MTL emission remains visible even when direct lighting is disabled.
    if (length(emission)>0.0) rgb = max(rgb, emission*1.35 + base*0.4) + emission*0.19;
    if (floorPass) rgb = base*light;
    gl_FragColor = vec4(mix(rgb,vec3(0.105,0.145,0.192),fade),1.0);
}
