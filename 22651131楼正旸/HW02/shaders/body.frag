#version 330 core
in vec3 P;
in vec3 N;
in vec2 UV;
out vec4 color;
uniform sampler2D surfaceMap, nightMap, cloudMap, waterMap;
uniform vec3 sunCenter, towardEye, blockerCenter;
uniform float sunRadius, blockerRadius, cloudOffset;
uniform int body, mode;
uniform bool shadows;

// 从片段看过去，估计太阳圆盘被另一个天体挡住的面积比例。
// 将两个视圆近似投到同一平面，包含、相离、部分相交三种情况分别处理。
float sunlight(vec3 L) {
    vec3 v = blockerCenter - P;
    float dist = length(sunCenter - P);
    if (dot(v, L) <= 0.0 || length(v) >= dist) return 1.0;
    float a = asin(clamp(sunRadius / dist, 0.0, 1.0));
    float b = asin(clamp(blockerRadius / length(v), 0.0, 1.0));
    float d = acos(clamp(dot(L, normalize(v)), -1.0, 1.0));
    if (d >= a+b) return 1.0;
    if (d <= abs(a-b)) return 1.0 - min(1.0, b*b/(a*a));
    float x = (d*d + a*a - b*b) / (2.0*d);
    float area = a*a*acos(clamp(x/a, -1.0, 1.0))
               + b*b*acos(clamp((d-x)/b, -1.0, 1.0))
               - d*sqrt(max(0.0, a*a-x*x));
    return clamp(1.0 - area / (3.14159265*a*a), 0.0, 1.0);
}

void main() {
    vec3 n = normalize(N);
    vec3 base = texture(surfaceMap, UV).rgb;
    if (mode == 4) { color = vec4(n * 0.5 + 0.5, 1.0); return; }
    if (mode == 1) { color = vec4(base, 1.0); return; }

    // 太阳本身发光。光照方向只对地球和月球有意义。
    float facing = max(dot(n, towardEye), 0.0);
    if (body == 0) {
        vec3 fire = pow(base, vec3(1.55, 1.0, 1.2)) * vec3(1.32, 0.93, 0.87);
        color = vec4(fire * (0.84 + 0.16*facing) + vec3(0.09,0.016,0.0), 1.0);
        return;
    }

    // 第 2 档：只看 Lambert 漫反射。所有方向都在世界坐标中计算。
    vec3 L = normalize(sunCenter - P);
    float mu = dot(n, L);
    float diffuse = max(mu, 0.0);
    if (mode == 2) { color = vec4(base * diffuse, 1.0); return; }

    // 第 3 档：在线性空间计算光照，最后近似转回 sRGB。
    float visibility = shadows ? sunlight(L) : 1.0;
    float direct = diffuse * visibility;
    vec3 albedo = pow(base, vec3(2.2));
    vec3 lit = albedo * (0.022 + 1.7*direct);
    if (body == 1) {
        float clouds = texture(cloudMap, UV + vec2(cloudOffset, 0.0)).r;
        vec3 city = pow(texture(nightMap, UV).rgb, vec3(2.2));
        float night = 1.0 - smoothstep(-0.22, 0.08, mu);
        lit = mix(lit, vec3(0.012,0.018,0.035) + vec3(1.3)*direct, clouds * 0.88);
        lit += city * night * (1.0 - 0.65*clouds) * 1.35;

        // Blinn–Phong：由海陆掩码限定高光，避免陆地像塑料一样反光。
        vec3 H = (L + towardEye) / max(length(L + towardEye), 0.00001);
        float ocean = texture(waterMap, UV).r;
        lit += vec3(1.0,0.92,0.76) * ocean * (1.0-clouds)
             * pow(max(dot(n,H), 0.0), 90.0) * direct * 0.65;
        // 视线越贴近球面，大气蓝边越明显。这里是视觉近似。
        float rim = pow(1.0 - facing, 3.2);
        lit += vec3(0.12,0.45,1.0) * (rim + 0.055)
             * (0.05 + smoothstep(-0.32, 0.66, mu)*visibility);
    }
    color = vec4(pow(max(lit, vec3(0.0)), vec3(1.0/2.2)), 1.0);
}
