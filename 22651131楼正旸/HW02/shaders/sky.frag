#version 330 core
in vec2 screen;
out vec4 color;
uniform sampler2D skyMap;
uniform vec3 rightDir, upDir, towardEye;
uniform vec2 extent;
uniform vec3 sun, earth;  // xy 为相对屏幕中心的投影，z 为半径
uniform bool effects;

// 稀疏的细星点依附在同一片天球上，不会随动画随机闪烁。
float starField(vec2 uv) {
    vec2 cell = uv * vec2(720.0, 360.0);
    vec3 h = fract(floor(cell).xyx * vec3(0.1031, 0.1030, 0.0973));
    h += dot(h, h.yzx + 33.33);
    vec3 r = fract((h.xxy+h.yzz) * h.zyx);
    vec2 offset = fract(cell) - (0.2 + 0.6*r.xy);
    float size = clamp(0.52 * length(fwidth(cell)), 0.083, 0.21);
    return smoothstep(0.956, 1.0, r.z) * exp(-dot(offset,offset)/(size*size));
}

void main() {
    vec2 p = screen * extent;
    vec3 ray = normalize(-towardEye + 0.50 * (p.x*rightDir + p.y*upDir) / extent.y);
    vec2 uv = vec2(atan(ray.z,ray.x)/6.283185 + 0.28, 0.5 - asin(ray.y)/3.141593);
    vec3 stars = texture(skyMap, uv).rgb;
    vec3 sky = vec3(0.009,0.017,0.038) + pow(stars, vec3(1.32)) * vec3(0.65,0.78,1.0);
    sky += vec3(0.74,0.84,1.0) * starField(uv) * 0.72;
    if (effects) {
        vec2 r = p - sun.xy;
        float d = max(0.0, length(r) / sun.z - 1.0);
        float theta = atan(r.y, r.x);
        float rays = 1.0 + 0.07*sin(19.0*theta) + 0.04*sin(37.0*theta + sin(15.0*theta));
        sky += vec3(1.0,0.35,0.065) * (0.68*exp(-d*13.0) + 0.32*exp(-d*3.5)) * rays;
        sky += vec3(0.18,0.048,0.008) * exp(-d*1.3);
        vec2 q = (p - earth.xy) / earth.z;
        float haze = exp(-max(length(q)-1.0,0.0)*33.0);
        float side = dot(q, (sun.xy-earth.xy)/max(0.01,length(sun.xy-earth.xy)));
        sky += vec3(0.11,0.38,0.7) * haze * smoothstep(-0.45,1.0,side);
    }
    // 留出暗角，让文字和轨道在星空上仍然清晰。
    color = vec4(sky * (1.0 - 0.18*dot(screen,screen)), 1.0);
}
