#version 120
uniform sampler2D surface;
uniform vec3 sun;
uniform int body;             // -1 space, 0 Sun, 1 Earth, 2 Moon
uniform bool lighting, textured;
uniform float sunRadius;
varying vec2 uv;
varying vec3 normal, position;

// Smooth value noise for the corona, interstellar dust and thin clouds.
float hash(vec2 p) {
    vec3 q = fract(p.xyx * vec3(.1031,.1030,.0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float noise2D(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f*f*(3.0-2.0*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);
}
float mist(vec2 p) {
    float a = .0;
    for (int i=0; i<5; ++i) {
        a += noise2D(p) * (.516 / exp2(float(i)));
        p = mat2(1.6,1.2,-1.2,1.6) * p;
    }
    return a;
}
vec3 space() {
    vec2 p = position.xy;
    float dust = mist(p*.68+15.0);
    float band = exp(-.54 * abs(p.y - .40*p.x + .9 + 3.6*(dust-.5)));
    vec3 sky = vec3(.004,.008,.021) + vec3(.06,.105,.17)*band*dust*dust*1.7;
    vec2 v = (p - sun.xy) / sunRadius;
    float d = max(0.0,length(v)-1.0);
    float rays = mist(normalize(v+vec2(.00001))*32.0 + v*2.5);
    sky += vec3(1.0,.43,.105) * (exp(-d*3.0)*.22 + exp(-d*13.0)*rays*.93);
    sky += vec3(1.0,.72,.30) * exp(-d*75.0)*(.5+rays);
    return sky;
}
void main() {
    if (body == -1) { gl_FragColor = vec4(space(),1.0); return; }
    vec3 n = normalize(normal);
    // RGB is daylight albedo. The fourth channel stores city lights on Earth.
    vec4 atlas = textured ? texture2D(surface,uv) : vec4(.78,.79,.80,0.0);
    vec3 base = atlas.rgb;
    float rim = 1.0 - max(0.0,n.z);
    if (body == 0) {
        // An emissive photosphere is independent of the light switch.
        vec3 hot = vec3(1.0,base.g*base.g*1.14+.13,base.b*.63+.024);
        if (!textured) hot = vec3(1.0,.62,.17);
        hot += vec3(.07,.25,.10)*pow(rim,3.0);
        gl_FragColor = vec4(hot,1.0);
        return;
    }
    float ocean = smoothstep(.05,.19,base.b-base.r);
    float clouds = 0.0;
    if (body == 1 && textured) {
        // Position on the unit sphere makes the noise continuous at the UV seam.
        vec3 q = vec3(sin(6.283185*uv.x)*sin(3.141593*uv.y),
                      cos(6.283185*uv.x)*sin(3.141593*uv.y),cos(3.141593*uv.y));
        vec3 weights = q*q;
        float field = dot(weights, vec3(mist(q.yz*11.0),mist(q.zx*11.0),mist(q.xy*11.0)));
        clouds = smoothstep(.51,.73,field)*.77;
        base = mix(base*vec3(1.0,1.05,1.14),vec3(.98),clouds);
        ocean *= 1.0-clouds;
    }
    if (!lighting) { gl_FragColor = vec4(base,1.0); return; }

    // All positions are in eye space. The orthographic view direction is +Z.
    vec3 ray = sun - position;
    vec3 L = normalize(ray), V = vec3(0,0,1);
    float cosine = dot(n,L);
    float diffuse = max(cosine,0.0);
    float falloff = 1.0 / (1.0 + .009*dot(ray,ray));
    float gloss = body == 1 ? .29*ocean : .025;
    float specular = pow(max(dot(n,normalize(L+V)),0.0),36.0) * gloss * step(.001,diffuse);
    vec3 color = base*(vec3(.045,.06,.10) + 1.43*sqrt(diffuse)*falloff);
    color += vec3(1.0,.95,.82) * specular * falloff;
    if (body == 1) {
        // Keep the signed angle: lights fade in only after sunset.
        float night = 1.0 - smoothstep(-.23,.0,cosine);
        float city = pow(smoothstep(.063,.51,atlas.a),.54);
        color += vec3(1.0,.71,.34)*city*night*(1.0-.57*clouds)*1.55;
        float light = smoothstep(-.24,.55,cosine);
        color += vec3(.17,.46,.90)*pow(rim,2.7)*(.13+light);
        color += vec3(.03,.105,.22)*rim*light;
    }
    gl_FragColor = vec4(color,1.0);
}
