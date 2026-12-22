#pragma once
// A small, cached Unicode overlay. GDI rasterizes only glyphs, never the scene.
namespace hud {
struct Label { GLuint texture; int w,h; };
std::map<std::pair<std::wstring,int>,Label> labels;
Label rasterize(const std::wstring& text, int size) {
    HDC dc=CreateCompatibleDC(nullptr);
    HFONT font=CreateFontW(-size*2,0,0,0,size>=18?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,0,L"Microsoft YaHei UI");
    HGDIOBJ oldFont=SelectObject(dc,font);
    SIZE sz{};
    GetTextExtentPoint32W(dc,text.c_str(),int(text.size()),&sz);
    int w=sz.cx+4,h=sz.cy+4;
    BITMAPINFO bi{};
    bi.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB,0,0,0,0,0};
    void* bits=nullptr;
    HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    HGDIOBJ oldBmp=SelectObject(dc,bmp);
    SetBkColor(dc,RGB(0,0,0)); SetTextColor(dc,RGB(255,255,255));
    TextOutW(dc,2,2,text.c_str(),int(text.size()));
    GdiFlush();
    std::vector<unsigned char> alpha(w*h);
    for (int i=0;i<w*h;++i) alpha[i]=static_cast<unsigned char*>(bits)[4*i];
    SelectObject(dc,oldBmp); SelectObject(dc,oldFont);
    DeleteObject(bmp); DeleteObject(font); DeleteDC(dc);
    GLuint id;
    glGenTextures(1,&id); glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,w,h,0,GL_ALPHA,GL_UNSIGNED_BYTE,alpha.data());
    return {id,w/2,h/2};
}
void color(unsigned rgb,float alpha=1) {
    glColor4ub(rgb>>16,(rgb>>8)&255,rgb&255,GLubyte(alpha*255));
}
void text(int x,int y,const std::wstring& str,int size=14,unsigned ink=0xf6f4eb) {
    auto key=std::make_pair(str,size);
    if (!labels.count(key)) labels[key]=rasterize(str,size);
    auto t=labels.at(key);
    y-=t.h/2;
    color(ink);
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,t.texture);
    glBegin(GL_QUADS);
    glTexCoord2i(0,0); glVertex2i(x,y); glTexCoord2i(1,0); glVertex2i(x+t.w,y);
    glTexCoord2i(1,1); glVertex2i(x+t.w,y+t.h); glTexCoord2i(0,1); glVertex2i(x,y+t.h);
    glEnd(); glDisable(GL_TEXTURE_2D);
}
void box(float x,float y,float w,float h,float r,unsigned rgb,float opacity=1) {
    color(rgb,opacity);
    glBegin(GL_POLYGON);
    for (int i=0;i<4;++i) for (int j=0;j<=8;++j) {
        float a=(i+j/8.f)*1.57079633f;
        glVertex2f(x+(i==0||i==3?w-r:r)+r*cosf(a),y+(i<2?h-r:r)+r*sinf(a));
    }
    glEnd();
}
void draw(int w,int h,const std::wstring& name,int triangles,bool fly,const bool lights[3]) {
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0,w,h,0,-1,1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    if (w>=520 && h>=240) {
        box(24,24,44,44,10,0xcb4931);
        color(0xfff5dc);
        glBegin(GL_POLYGON);
        for (int i=0;i<=24;++i) glVertex2f(46+14*cosf(i*.1309f),46+10*sinf(i*.1309f));
        glEnd();
        box(40,57,12,2,1,0xfff5dc);
        for (int i=-1;i<=1;++i) box(45+i*6,34+2*abs(i),2,9-2*abs(i),1,0xfff5dc);
        text(79,35,name.substr(0,14),20);
        text(79,59,L"OBJ   /   "+std::to_wstring(triangles)+L" 三角形",13,0xb7c9d6);
        const wchar_t* titles[]={L"1  主光",L"2  左灯",L"3  右灯"};
        box(w-286,24,262,39,19,0x101a25,.78f);
        for (int i=0;i<3;++i) {
            int x=w-269+84*i;
            box(x,39,9,9,4.5f,lights[i]?(i?0xffae58:0xbce7ff):0x515e69);
            text(x+15,43,titles[i],14,lights[i]?0xf6f4eb:0x8b97a1);
        }
    }
    if (w>=700 && h>=240) {
        int x=(w-664)/2,y=h-41;
        box(x,y-21,664,42,21,0x0c151f,.85f);
        text(x+20,y,fly?L"自由漫游":L"模型观察",14,0xffb87f);
        box(x+95,y-8,1,16,0,0x495564);
        text(x+111,y,fly?L"左键 转向     WASD 移动     E / Q 升降     Tab 观察":
                         L"左键 旋转     右键 平移     滚轮 缩放     Tab 漫游",14);
        text(x+474,y,L"F 街景    R 复位    H 隐藏",14,0xb7c9d6);
    } else if (w>=190) text(12,h-22,fly?L"自由漫游   Tab 切换":L"模型观察   Tab 切换");
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST);
}
} // namespace hud
