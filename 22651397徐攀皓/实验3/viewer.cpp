#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <GLFW/glfw3.h>
#include <GL/glu.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

// Prefer the discrete GPU on switchable-graphics laptops.
extern "C" {
__declspec(dllexport) DWORD NvOptimusEnablement=1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance=1;
}

constexpr double PI=3.141592653589793;
struct V {
    double x=0,y=0,z=0;
    V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
    V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
    V operator*(double k)const{return {x*k,y*k,z*k};}
};
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double len(V a){return sqrt(dot(a,a));}
V unit(V a){return a*(1/max(1e-12,len(a)));}
V mixv(V a,V b,double f){return a*(1-f)+b*f;}
V rgb(unsigned c){return {double(c>>16&255)/255,double(c>>8&255)/255,double(c&255)/255};}
void color(V c,double a=1){glColor4d(c.x,c.y,c.z,a);}
void col(unsigned c,double a=1){color(rgb(c),a);}
void vertex(V p){glVertex3d(p.x,p.y,p.z);}
void moveTo(V p){glTranslated(p.x,p.y,p.z);}
GLFWwindow *win;
int W=1200,H=760;
bool held(int k){return glfwGetKey(win,k)==GLFW_PRESS;}
void openWindow(const char *name){
    if(!glfwInit())throw runtime_error("GLFW initialization failed");
    glfwWindowHint(GLFW_SAMPLES,4);
    glfwWindowHint(GLFW_DEPTH_BITS,24);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
    win=glfwCreateWindow(W,H,name,nullptr,nullptr);
    if(!win){
        glfwWindowHint(GLFW_SAMPLES,0);
        win=glfwCreateWindow(W,H,name,nullptr,nullptr);
    }
    if(!win){
        const char *why=nullptr;glfwGetError(&why);
        throw runtime_error(why?why:"OpenGL 2.1 required");
    }
    glfwMakeContextCurrent(win);
    glfwSetWindowSizeLimits(win,760,490,GLFW_DONT_CARE,GLFW_DONT_CARE);
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
}
void beginFrame(){
    glfwGetFramebufferSize(win,&W,&H);
    W=max(1,W);H=max(1,H);
    glViewport(0,0,W,H);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
}
void camera(V eye,V aim,double fov,double farplane){
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    gluPerspective(fov,double(W)/H,.035,farplane);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    gluLookAt(eye.x,eye.y,eye.z,aim.x,aim.y,aim.z,0,1,0);
    glEnable(GL_DEPTH_TEST);
}
void overlay(){
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,H,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
}
void gradient(double y0,double y1,V top,V bottom){
    glBegin(GL_QUADS);
    color(top);glVertex2d(0,y0);glVertex2d(W,y0);
    color(bottom);glVertex2d(W,y1);glVertex2d(0,y1);
    glEnd();
}
void panel(double x,double y,double w,double h,double r,unsigned tint,double alpha){
    col(tint,alpha);glBegin(GL_TRIANGLE_FAN);
    for(int k=0;k<4;k++)for(int j=0;j<=8;j++){
        double t=(k+j/8.)*PI/2;
        glVertex2d(x+(k==0||k==3?w-r:r)+r*cos(t),y+(k<2?h-r:r)+r*sin(t));
    }
    glEnd();
}
// Rasterize short labels once using the system Chinese font. No font file is needed.
struct Label {GLuint id;int w,h;};
map<pair<wstring,int>,Label> cache;
void textAt(double x,double y,const wstring &s,int size,unsigned tint,bool center=false){
    auto key=make_pair(s,size);
    if(!cache.count(key)){
        if(cache.size()>240){
            for(auto &i:cache)glDeleteTextures(1,&i.second.id);
            cache.clear();
        }
        HDC dc=CreateCompatibleDC(nullptr);
        HFONT font=CreateFontW(-size,0,0,0,size>20?600:500,0,0,0,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,0,L"Microsoft YaHei UI");
        auto oldFont=SelectObject(dc,font);SIZE sz;
        GetTextExtentPoint32W(dc,s.data(),int(s.size()),&sz);
        int w=sz.cx+4,h=sz.cy+4;
        BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
        bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
        void *pixels=nullptr;
        HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
        auto prev=SelectObject(dc,bmp);
        PatBlt(dc,0,0,w,h,BLACKNESS);SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,RGB(255,255,255));TextOutW(dc,2,2,s.data(),int(s.size()));GdiFlush();
        vector<unsigned char> a(w*h);
        for(int i=0;i<w*h;++i)a[i]=((unsigned char*)pixels)[4*i+1];
        SelectObject(dc,prev);SelectObject(dc,oldFont);
        DeleteObject(bmp);DeleteObject(font);DeleteDC(dc);
        GLuint tex;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,w,h,0,GL_ALPHA,GL_UNSIGNED_BYTE,a.data());
        cache[key]={tex,w,h};
    }
    Label l=cache.at(key);if(center)x-=l.w*.5;
    x=round(x);y=round(y);
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,l.id);
    col(tint);glBegin(GL_QUADS);
    glTexCoord2i(0,0);glVertex2d(x,y);glTexCoord2i(1,0);glVertex2d(x+l.w,y);
    glTexCoord2i(1,1);glVertex2d(x+l.w,y+l.h);glTexCoord2i(0,1);glVertex2d(x,y+l.h);
    glEnd();glDisable(GL_TEXTURE_2D);
}
void quitOnEscape(int key){if(key==GLFW_KEY_ESCAPE)glfwSetWindowShouldClose(win,1);}



// OBJ geometry and materials. Faces may use v, v/vt, v//vn or v/vt/vn.
#include <GL/glext.h>
struct Material {V kd={.65,.73,.82};double spec=.28,shine=36;};
struct Corner {int v,n;};
struct Triangle {V p[3],n[3];int mat;};
struct Mesh {
    vector<Triangle> faces;
    vector<Material> mats{Material{}};
    map<string,int> ids;
    wstring name;
    double floorY;
    GLuint list=0;
};
Mesh mesh;
wstring wide(const string &s){
    int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    wstring a(n,L'\0');MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,&a[0],n);
    if(n)a.pop_back();
    return a;
}
wstring folder(const wstring &path){return path.substr(0,path.find_last_of(L"/\\")+1);}
string readFile(const wstring &path){
    FILE *f=_wfopen(path.c_str(),L"rb");
    if(!f)return {};
    string data;char buf[16384];size_t n;
    while((n=fread(buf,1,sizeof buf,f)))data.append(buf,n);
    fclose(f);return data;
}
void materials(Mesh &m,const wstring &path){
    istringstream file(readFile(path));string line,op,id;
    int i=0;
    while(getline(file,line)){
        istringstream row(line);if(!(row>>op))continue;
        if(op=="newmtl"&&row>>id){
            i=int(m.mats.size());m.ids[id]=i;m.mats.push_back(Material{});
        }else if(op=="Kd")row>>m.mats[i].kd.x>>m.mats[i].kd.y>>m.mats[i].kd.z;
        else if(op=="Ks")row>>m.mats[i].spec;
        else if(op=="Ns")row>>m.mats[i].shine;
    }
}
int objIndex(const string &s,int n){
    int k=stoi(s);
    k=k<0?n+k:k-1;
    if(k<0||k>=n)throw runtime_error("Bad OBJ index");
    return k;
}
void loadOBJ(const wstring &path){
    Mesh m;m.name=path.substr(folder(path).size());
    vector<V> positions,normals;
    istringstream file(readFile(path));string line,op,id;
    int material=0;
    while(getline(file,line)){
        istringstream row(line);if(!(row>>op))continue;
        if(op=="mtllib"){
            getline(row>>ws,id);if(!id.empty()&&id.back()=='\r')id.pop_back();
            materials(m,folder(path)+wide(id));
        }else if(op=="usemtl"&&row>>id)material=m.ids.count(id)?m.ids[id]:0;
        else if(op=="v"||op=="vn"){
            V p;if(!(row>>p.x>>p.y>>p.z))throw runtime_error("Bad vertex");
            if(op=="v")positions.push_back(p);else normals.push_back(unit(p));
        }else if(op=="f"){
            vector<Corner> polygon;
            while(row>>id&&id[0]!='#'){
                size_t a=id.find('/'),b=id.rfind('/');
                int v=objIndex(id.substr(0,a),int(positions.size()));
                int n=(b!=a&&b+1<id.size())?objIndex(id.substr(b+1),int(normals.size())):-1;
                polygon.push_back({v,n});
            }
            for(size_t j=2;j<polygon.size();j++){
                Corner c[]={polygon[0],polygon[j-1],polygon[j]};
                Triangle t;t.mat=material;
                for(int k=0;k<3;k++)t.p[k]=positions[c[k].v];
                V normal=cross(t.p[1]-t.p[0],t.p[2]-t.p[0]);
                if(len(normal)<1e-14)continue;
                for(int k=0;k<3;k++)t.n[k]=c[k].n>=0?normals[c[k].n]:unit(normal);
                m.faces.push_back(t);
            }
        }
    }
    if(m.faces.empty())throw runtime_error("No valid OBJ faces");
    V lo=m.faces.front().p[0],hi=lo;
    for(auto &t:m.faces)for(V p:t.p){
        lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
        hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};
    }
    V mid=(lo+hi)*.5;double scale=4.8/max({hi.x-lo.x,hi.y-lo.y,hi.z-lo.z});
    m.floorY=(lo.y-mid.y)*scale;
    m.list=glGenLists(1);glNewList(m.list,GL_COMPILE);glBegin(GL_TRIANGLES);
    for(auto &t:m.faces){
        Material mat=m.mats[t.mat];color(mat.kd);
        glTexCoord2d(mat.spec,mat.shine);
        for(int k=0;k<3;k++){
            V n=t.n[k];glNormal3d(n.x,n.y,n.z);vertex((t.p[k]-mid)*scale);
        }
    }
    glEnd();glEndList();
    if(mesh.list)glDeleteLists(mesh.list,1);
    mesh=std::move(m);
}
// GLSL 1.20, compatibility profile. Light positions and normals share world space.
const char *vs=R"GLSL(
#version 120
varying vec3 P,N,base;
varying vec2 surface;
void main(){
    P=gl_Vertex.xyz; N=gl_Normal; base=gl_Color.rgb; surface=gl_MultiTexCoord0.xy;
    gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;
}
)GLSL";
const char *fs=R"GLSL(
#version 120
varying vec3 P,N,base;
varying vec2 surface;
uniform vec3 eye,onLight;
vec3 lamp(vec3 pos,vec3 tint,vec3 n,vec3 view){
    vec3 d=pos-P, l=normalize(d);
    float diffuse=max(dot(n,l),0.);
    float spec=pow(max(dot(n,normalize(l+view)),0.),clamp(surface.y,2.,200.));
    return tint*(base*diffuse+surface.x*spec*step(.001,diffuse))/(1.+.012*dot(d,d));
}
void main(){
    vec3 n=normalize(N),v=normalize(eye-P);
    if(dot(n,v)<0.) n=-n;
    vec3 c=base*(.23+.09*n.y);
    c+=onLight.x*lamp(vec3(-3.8,5.,4.),vec3(1.45,1.26,1.07),n,v);
    c+=onLight.y*lamp(vec3(4.,1.2,3.),vec3(.66,.94,1.23),n,v);
    c+=onLight.z*lamp(vec3(2.,4.,-4.),vec3(1.06,1.34,1.53),n,v);
    if(surface.x<.1) c*=.88+.22*fract(sin(dot(floor(P*150.),vec3(17.1,31.7,42.3)))*4152.);
    vec3 excess=max(c-.69,vec3(0.));
    gl_FragColor=vec4(min(c,vec3(.69))+.31*(1.-exp(-excess/.31)),1.);
}
)GLSL";
template<class T>T proc(const char *name){
    auto p=glfwGetProcAddress(name);if(!p)throw runtime_error(name);
    return reinterpret_cast<T>(p);
}
PFNGLUSEPROGRAMPROC useProgram;
PFNGLUNIFORM3FPROC uniform3;
GLuint program;GLint eyeLoc,lightsLoc;
void initShaders(){
    auto make=proc<PFNGLCREATESHADERPROC>("glCreateShader");
    auto source=proc<PFNGLSHADERSOURCEPROC>("glShaderSource");
    auto compile=proc<PFNGLCOMPILESHADERPROC>("glCompileShader");
    auto attach=proc<PFNGLATTACHSHADERPROC>("glAttachShader");
    auto status=proc<PFNGLGETSHADERIVPROC>("glGetShaderiv");
    program=proc<PFNGLCREATEPROGRAMPROC>("glCreateProgram")();
    for(int i=0;i<2;i++){
        GLuint s=make(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
        const char *code=i?fs:vs;source(s,1,&code,nullptr);compile(s);
        GLint ok;status(s,GL_COMPILE_STATUS,&ok);
        if(!ok){
            char log[2048]={};proc<PFNGLGETSHADERINFOLOGPROC>("glGetShaderInfoLog")(s,2047,nullptr,log);
            throw runtime_error(log);
        }
        attach(program,s);proc<PFNGLDELETESHADERPROC>("glDeleteShader")(s);
    }
    proc<PFNGLLINKPROGRAMPROC>("glLinkProgram")(program);
    GLint ok;proc<PFNGLGETPROGRAMIVPROC>("glGetProgramiv")(program,GL_LINK_STATUS,&ok);
    if(!ok)throw runtime_error("GLSL link failed");
    useProgram=proc<PFNGLUSEPROGRAMPROC>("glUseProgram");
    uniform3=proc<PFNGLUNIFORM3FPROC>("glUniform3f");
    auto location=proc<PFNGLGETUNIFORMLOCATIONPROC>("glGetUniformLocation");
    eyeLoc=location(program,"eye");lightsLoc=location(program,"onLight");
}


struct View {
    V center={},eye={};
    double yaw=.54,pitch=.32,radius=9;
    bool fly=false,wire=false,lights[3]={true,true,true};
    V forward()const{return {-sin(yaw)*cos(pitch),-sin(pitch),-cos(yaw)*cos(pitch)};}
    V right()const{return {cos(yaw),0,-sin(yaw)};}
    void align(){if(!fly)eye=center-forward()*radius;}
    void reset(){*this=View{};align();}
    void switchMode(){
        if(fly)center=eye+forward()*radius;
        fly=!fly;align();
    }
    void drag(double dx,double dy,bool pan){
        V delta=(right()*(-dx)+cross(right(),forward())*dy)*(radius*.66/H);
        if(pan){if(fly)eye=eye+delta;else center=center+delta;}
        else {
            yaw+=dx*(fly?-.005:-.007);
            pitch=clamp(pitch+dy*(fly?.005:.007),-1.54,1.54);
        }
        align();
    }
    void zoom(double ticks){
        if(fly)eye=eye+forward()*(ticks*.35);
        else radius=clamp(radius*exp(-ticks*.12),.4,50.);
        align();
    }
    void walk(double dt,V input){
        if(!fly)return;
        V delta=right()*input.x+V{0,input.y,0}+forward()*input.z;
        eye=eye+delta*(dt*3.5/max(1.,len(delta)));
    }
} view;
double mx,my;
void onKey(GLFWwindow*,int k,int,int action,int){
    if(action!=GLFW_PRESS)return;
    quitOnEscape(k);
    if(k==GLFW_KEY_TAB)view.switchMode();
    if(k==GLFW_KEY_R)view.reset();
    if(k==GLFW_KEY_F)view.wire=!view.wire;
    if(k>=GLFW_KEY_1&&k<=GLFW_KEY_3)view.lights[k-GLFW_KEY_1]^=true;
}
void cursor(GLFWwindow *w,double x,double y){
    bool pan=glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
    if(pan||glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS)view.drag(x-mx,y-my,pan);
    mx=x;my=y;
}
void dropped(GLFWwindow*,int n,const char **p){
    if(!n)return;
    try{loadOBJ(wide(p[0]));view.reset();}
    catch(const exception&){MessageBoxW(nullptr,L"未读到有效的 OBJ 网格，保留当前模型。",L"打开模型",MB_OK);}
}
void render(){
    beginFrame();overlay();
    gradient(0,H,rgb(0x132134),rgb(0x435a6d));
    V eye=view.eye;
    camera(eye,eye+view.forward(),38,130);
    if(eye.y>mesh.floorY){
        glDepthMask(GL_FALSE);
        double y=mesh.floorY-.04;
        for(int k=0;k<2;k++){
            glBegin(GL_TRIANGLE_FAN);
            col(0x060e1b,.48);glVertex3d(0,y,.05);
            for(int i=0;i<=96;i++){
                double a=i*PI/48;col(0x050914,0);
                glVertex3d((3.9-k*.9)*cos(a),y,(1.88-k*.58)*sin(a));
            }
            glEnd();
        }
        glDepthMask(GL_TRUE);
    }
    useProgram(program);uniform3(eyeLoc,eye.x,eye.y,eye.z);
    uniform3(lightsLoc,view.lights[0],view.lights[1],view.lights[2]);
    if(view.wire)glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
    glCallList(mesh.list);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);useProgram(0);
    overlay();
    textAt(28,21,view.fly?L"视点漫游":L"模型观察",25,0xf5f8ff);
    textAt(29,60,mesh.name.substr(0,32)+L"   /   "+to_wstring(mesh.faces.size())+L" 个三角形",15,0xb4c9dd);
    const wchar_t *names[]={L"1  主光",L"2  补光",L"3  轮廓光"};
    unsigned tints[]={0xffc686,0x8dd7fe,0xbfc2ff};
    for(int i=0;i<3;i++){
        int x=W-345+i*107;panel(x,27,100,36,10,0x0a1625,.65);
        panel(x+12,41,8,8,4,view.lights[i]?tints[i]:0x46556b,1);
        textAt(x+26,33,names[i],15,view.lights[i]?0xeff6ff:0x8292a5);
    }
    wstring hint=view.fly?L"左键环顾     WASD 移动     Q / E 升降     Tab 模型观察     F 线框     R 复位":
        L"左键旋转     右键平移     滚轮缩放     Tab 漫游     F 线框     R 复位     拖入 OBJ 换模型";
    panel(W/2-342,H-59,684,40,12,0x0a1625,.74);
    textAt(W*.5,H-51,hint,15,0xe5edf6,true);
}
void setup(){
    openWindow("OBJ Viewer");initShaders();
    wchar_t path[32768]={};GetModuleFileNameW(nullptr,path,32768);
    loadOBJ(folder(path)+L"camera.obj");view.reset();
    glfwSetDropCallback(win,dropped);glfwSetKeyCallback(win,onKey);
    glfwGetCursorPos(win,&mx,&my);glfwSetCursorPosCallback(win,cursor);
    glfwSetScrollCallback(win,[](GLFWwindow*,double,double dy){view.zoom(dy);});
}
int main(){
    try{
        setup();double last=glfwGetTime();
        while(!glfwWindowShouldClose(win)){
            glfwPollEvents();double t=glfwGetTime();
            view.walk(min(.05,t-last),{double(held('D')-held('A')),double(held('E')-held('Q')),double(held('W')-held('S'))});
            last=t;render();glfwSwapBuffers(win);
        }
    }catch(const exception &e){MessageBoxA(nullptr,e.what(),"OBJ Viewer",MB_ICONERROR);return 1;}
    glfwTerminate();return 0;
}
