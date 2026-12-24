// 使用 CoreText 绘制文字，用一张透明纹理叠加到场景上。
#include "app.hpp"
#include <CoreText/CoreText.h>
#include <cstdio>
#include <vector>

namespace {
using Ink = unsigned;
constexpr Ink white = 0xf2f5fc, soft = 0xaabacf, gold = 0xffcd82, dark = 0x09101d;
constexpr int margin = 30, step = 106;
const char* modes[] = {"原始贴图", "漫反射", "完整光照", "法线"};
const char* objects[] = {"太阳    SUN", "地球    EARTH", "月球    MOON"};

struct Panel {
    CGContextRef ctx;
    int h;
    void ink(Ink c, float a = 1) {
        CGContextSetRGBFillColor(ctx, (c>>16)/255., ((c>>8)&255)/255., (c&255)/255., a);
    }
    void box(int x, int y, int w, int height, Ink c, float a = 1, int r = 0) {
        ink(c,a);
        auto rect = CGRectMake(x,h-y-height,w,height);
        auto path = CGPathCreateWithRoundedRect(rect,r,r,nullptr);
        CGContextAddPath(ctx,path);
        CGContextFillPath(ctx);
        CGPathRelease(path);
    }
    void text(int x, int y, std::string str, float size, Ink c, bool bold = false) {
        auto font = CTFontCreateWithName(bold ? CFSTR("PingFangSC-Semibold") : CFSTR("PingFangSC-Regular"), size, nullptr);
        const void* keys[] = {kCTFontAttributeName, kCTForegroundColorFromContextAttributeName};
        const void* values[] = {font, kCFBooleanTrue};
        auto attr = CFDictionaryCreate(nullptr, keys, values, 2, nullptr, nullptr);
        auto label = CFStringCreateWithCString(nullptr, str.c_str(), kCFStringEncodingUTF8);
        auto rich = CFAttributedStringCreate(nullptr, label, attr);
        auto line = CTLineCreateWithAttributedString(rich);
        ink(c);
        CGContextSetTextPosition(ctx,x,h-y);
        CTLineDraw(line,ctx);
        CFRelease(line); CFRelease(rich); CFRelease(label); CFRelease(attr); CFRelease(font);
    }

    void layout(const App& a, int w) {
        box(margin,29,4,43,gold,1,2);
        text(47,48,"日地月系统",23,white,true);
        text(48,70,"O R B I T A L    S T U D Y     /     0 2",10,gold,true);
        char speed[64];
        std::snprintf(speed,sizeof(speed),"%s     %g×",a.paused ? "已暂停" : "运行中",a.speed);
        box(w-147,35,8,8,a.paused ? gold : 0x7ae8c7,1,4);
        text(w-129,44,speed,14,white,true);
        text(w-147,67,a.view.focus == None ? "全景   /   示意比例" : "跟随视角   ·   0 返回",12,soft);
        if (a.selection != None) {
            box(w/2-102,24,204,62,dark,0.87,10);
            text(w/2-78,50,objects[a.selection],17,gold,true);
            text(w/2-78,72,a.selection == a.view.focus ? "F   返回全景" : "F   跟随天体",12,white);
        }
        box(margin-4,h-72,step*4+8,48,0x283547,0.83,10);
        box(margin-3,h-71,step*4+6,46,dark,0.96,9);
        for (int i = 0; i < 4; ++i) {
            int x = margin+i*step;
            bool active = a.render.mode == i+1;
            if (active) box(x,h-68,step,40,0x243146,1,7);
            text(x+12,h-43,std::to_string(i+1),13,active ? gold : soft,true);
            text(x+33,h-43,modes[i],14,active ? white : soft,active);
        }
        if (w >= 990) text(w-490,h-43,"拖动旋转     滚轮缩放     单击选择",13,soft);
        text(w-245,h-43,a.paused ? "空格  播放" : "空格  暂停",13,white);
        text(w-143,h-43,"R  重置",13,white);
        text(w-76,h-43,"?  帮助",13,white);
        if (a.render.mode == 3 && (!a.render.shadows || (a.paused && a.days == 0))) {
            box(margin-3,h-112,209,32,dark,0.90,7);
            text(margin+9,h-91,a.render.shadows ? "日食   ·   S  关闭月影" : "已关闭遮挡计算    S  恢复",13,gold);
        }
        if (!a.help && (a.render.coarse || a.render.wireframe)) {
            Grid grid = a.render.grid();
            char label[100];
            std::snprintf(label, sizeof(label), "G    %d × %d    ·    每球 %d 个三角形",
                          grid.slices, grid.stacks, grid.triangles());
            box(margin-3,93,271,34,dark,0.9,7);
            text(margin+9,115,label,13,gold);
        }
        if (a.help) {
            box(margin,91,336,274,dark,0.96,12);
            text(50,123,"操作指南",17,gold,true);
            const char* keys[] = {"点击天体  /  F","拖动  /  滚轮","1  2  3  4","[  /  ]",",  /  .","E  /  S","O  /  W  /  G","H  /  ?","0  /  Esc"};
            const char* notes[] = {"显示名称  /  跟随或返回","旋转视角  /  缩放","切换下方显示模式","减速  /  加速","后退  /  前进 0.1 模拟日","日食预设  /  开关遮挡","轨道  /  线框  /  切换网格","隐藏界面  /  关闭帮助","全景  /  退出程序"};
            for (int i=0; i<9; ++i) {
                text(50,153+24*i,keys[i],13,soft,true);
                text(165,153+24*i,notes[i],13,white);
            }
        }
    }
};
}

int Hud::modeAt(double x, double y, int h) {
    if (x < margin || x >= margin+4*step || y < h-68 || y > h-28) return 0;
    return 1 + int((x-margin)/step);
}

void Hud::draw(const App& a, const Scene& s, const Camera& cam, int w, int h) {
    // 只在文字或窗口尺寸变化时重新生成界面纹理。
    std::string key = std::to_string(w)+"/"+std::to_string(h)+"/"+std::to_string(a.speed);
    for (int v : {a.selection, a.view.focus, a.render.mode, int(a.paused), int(a.help), int(a.render.shadows), int(a.render.coarse), int(a.render.wireframe), int(a.days == 0)})
        key += char('0'+v);
    glBindTexture(GL_TEXTURE_2D, texture);
    if (key != last) {
        last = key;
        std::vector<unsigned char> pixels(2*w * 2*h * 4);
        auto rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx = CGBitmapContextCreate(pixels.data(), 2*w, 2*h, 8, 8*w, rgb, kCGImageAlphaPremultipliedLast);
        if (!ctx) {
            CGColorSpaceRelease(rgb);
            throw std::runtime_error("无法创建文字绘制缓冲区");
        }
        CGContextScaleCTM(ctx,2,2);
        Panel{ctx,h}.layout(a,w);
        CGContextRelease(ctx);
        CGColorSpaceRelease(rgb);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2*w,2*h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    }
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    program.use();
    glUniform2f(program.loc("halfSize"), w/2.f, h/2.f);
    Vec3 mark = {0,0,0};
    if (a.selection != None) {
        Body b = s[a.selection];
        Vec3 p = b.center - cam.target;
        float scale = h/(2*cam.top);
        mark = Vec3{simd_dot(p,cam.rightDir),simd_dot(p,cam.upDir),b.radius} * scale;
    }
    program.set("mark",mark);
    glDrawArrays(GL_TRIANGLES,0,3);
    glDisable(GL_BLEND);
}
