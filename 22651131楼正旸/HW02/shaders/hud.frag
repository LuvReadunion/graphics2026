#version 330 core
in vec2 screen;
out vec4 color;
uniform sampler2D overlay;
uniform vec2 halfSize;
uniform vec3 mark;
void main() {
    color = texture(overlay, screen * vec2(0.5, -0.5) + 0.5);
    // 减弱靠近上下边缘的亮色背景，保证快捷键在太阳前面也能看清。
    float y = (1.0 - abs(screen.y)) * halfSize.y;
    color += (1.0 - color.a) * vec4(0.008,0.013,0.024,0.60) * (1.0 - smoothstep(38.0,108.0,y));
    if (mark.z > 0.0) {
        vec2 p = screen*halfSize - mark.xy;
        float d = abs(length(p) - mark.z - 8.0);
        float arc = smoothstep(0.95, 0.965, max(abs(p.x),abs(p.y))/max(length(p),0.01));
        float a = (1.0 - smoothstep(0.28, 1.2, d)) * arc;
        color += (1.0 - color.a)*vec4(1.0,0.83,0.48,1.0)*a;
    }
}
