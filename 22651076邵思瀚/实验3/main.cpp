#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <algorithm>
#include <cstddef>
#include <sstream>
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <imm.h>
#else
#include <sys/stat.h>
#endif

// 22651076 邵思瀚 | 实验三 机械腕表
// 单位为毫米，表盘位于 XY 平面，十二点朝 +Y。默认装载 assets/watch.obj。

// Wavefront OBJ + MTL. Preserve object coordinates so pivots stay in model space.
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#endif

namespace obj {
using std::string;
using std::vector;
struct V { float x,y,z; };
struct Material { string name; V kd,ks; float ns; V ke; };
struct Vertex { V p,n; };
struct Batch { string object; int material; vector<Vertex> vertices; };
struct Model {
    vector<Material> materials; vector<Batch> batches;
    V lo,hi; int positions; bool missingMTL;
    Model():lo(),hi(),positions(0),missingMTL(false) {}
};

static FILE *openFile(const string &path) {
#ifdef _WIN32
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path.c_str(),-1,NULL,0);
    if (!n) return NULL;
    vector<wchar_t> wide(n);
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path.c_str(),-1,&wide[0],n);
    return _wfopen(&wide[0],L"rb");
#else
    return std::fopen(path.c_str(),"rb");
#endif
}

static char *skip(char *p) { while (*p==' ' || *p=='\t') ++p; return p; }
static bool endToken(char c) { return !c || c==' ' || c=='\t'; }

// The buffer owns the lines. Terminate each field in place instead of making a
// stringstream for every vertex. Accept CRLF, LF and an optional UTF-8 BOM.
struct File {
    string path,op;
    vector<char> buf;
    char *cursor,*p;
    int line;
    explicit File(const string &name,bool allowMissing=false):path(name),cursor(NULL),p(NULL),line(0) {
        errno=0;
        FILE *f=openFile(path);
        if (!f && allowMissing && errno==ENOENT) return;
        if (!f) fail("cannot open file");
        long size=std::fseek(f,0,SEEK_END)==0 ? std::ftell(f) : -1;
        if (size<=0 || size>128*1024*1024) { std::fclose(f); fail("invalid file size"); }
        std::rewind(f);
        try { buf.resize(size+1); } catch (...) { std::fclose(f); throw; }
        size_t n=std::fread(&buf[0],1,size,f);
        std::fclose(f);
        if (n!=size_t(size) || std::memchr(&buf[0],0,n)) fail("invalid text file");
        cursor=&buf[0];
        if (n>=3 && !std::memcmp(cursor,"\xef\xbb\xbf",3)) cursor+=3;
    }
    void fail(const char *what) const {
        char number[32]; std::sprintf(number,":%d: ",line);
        throw std::runtime_error(path+number+what);
    }
    bool next() {
        while (*cursor) {
            ++line;
            char *first=cursor;
            cursor+=std::strcspn(cursor,"\r\n");
            char *last=cursor;
            if (*cursor=='\r') ++cursor;
            if (*cursor=='\n') ++cursor;
            *last=0;
            char *hash=std::strchr(first,'#');
            if (hash) last=hash;
            while (last>first && endToken(last[-1])) --last;
            *last=0;
            first=skip(first);
            if (!*first) continue;
            p=first+std::strcspn(first," \t");
            op.assign(first,p-first);
            p=skip(p);
            return true;
        }
        return false;
    }
    float number() {
        char *end;
        double x=std::strtod(p,&end);
        if (end==p || !endToken(*end) || !(x>=-1e12 && x<=1e12)) fail("bad number");
        p=skip(end);
        return float(x);
    }
    V value() { V v; v.x=number(); v.y=number(); v.z=number(); return v; }
    int index(int count) {
        if (endToken(*p)) fail("missing index");
        char *end;
        long i=std::strtol(p,&end,10);
        if (end==p || i==0 || i>count || i < -count) fail("index out of bounds");
        p=end;
        return i<0 ? count+int(i) : int(i)-1;
    }
};

static V unit(V v) {
    double len=std::sqrt(double(v.x)*v.x+double(v.y)*v.y+double(v.z)*v.z);
    if (len>0) { v.x=float(v.x/len); v.y=float(v.y/len); v.z=float(v.z/len); }
    return v;
}
static bool zero(V v) { return v.x==0 && v.y==0 && v.z==0; }
static int material(Model &m,const string &name) {
    for (size_t i=0;i<m.materials.size();++i)
        if (m.materials[i].name==name) return int(i);
    Material a={name,{.65f,.68f,.72f},{.28f,.28f,.28f},32,{0,0,0}};
    m.materials.push_back(a);
    return int(m.materials.size())-1;
}
static void readMTL(Model &m,const string &path,bool allowMissing) {
    File f(path,allowMissing);
    // Missing libraries leave usemtl entries at their default material values.
    if (!f.cursor) { m.missingMTL=true; return; }
    int id=-1;
    while (f.next()) {
        if (f.op=="newmtl") {
            if (!*f.p) f.fail("missing material name");
            id=material(m,f.p);
        } else if (id>=0) {
            Material &a=m.materials[id];
            if (f.op=="Kd") a.kd=f.value();
            else if (f.op=="Ks") a.ks=f.value();
            else if (f.op=="Ke") a.ke=f.value();
            else if (f.op=="Ns") { a.ns=f.number(); if (a.ns<0) f.fail("negative Ns"); }
        }
    }
}

// Project onto the dominant plane and clip ears. Unlike a fan this also works
// on concave faces. Preserve winding and use the polygon normal if vn is absent.
static double turn(V a,V b,V c,int axis) {
    double x=b.x-a.x,y=b.y-a.y,z=b.z-a.z, u=c.x-a.x,v=c.y-a.y,w=c.z-a.z;
    return axis==0 ? y*w-z*v : axis==1 ? z*u-x*w : x*v-y*u;
}
static void triangulate(vector<Vertex> &face,vector<Vertex> &out,const File &f) {
    int n=int(face.size());
    if (n<3) f.fail("face needs at least three vertices");
    double area[3]={0,0,0};
    for (int j=1;j+1<n;++j)
        for (int k=0;k<3;++k) area[k]+=turn(face[0].p,face[j].p,face[j+1].p,k);
    V norm={float(area[0]),float(area[1]),float(area[2])};
    if (zero(norm)) return;
    norm=unit(norm);
    int axis=std::fabs(area[1])>std::fabs(area[0]) ? 1 : 0;
    if (std::fabs(area[2])>std::fabs(area[axis])) axis=2;
    double sign=area[axis]>0 ? 1. : -1.;
    for (int i=0;i<n;++i) if (zero(face[i].n)) face[i].n=norm;
    while (n>2) {
        int i,previous=n;
        for (i=0;i<n;++i) {
            int a=i,b=(i+1)%n,c=(i+2)%n;
            V A=face[a].p,B=face[b].p,C=face[c].p;
            if (turn(A,B,C,axis)*sign<=0) continue;
            int j;
            for (j=0;j<n;++j) {
                if (j==a || j==b || j==c) continue;
                V P=face[j].p;
                if (turn(A,B,P,axis)*sign>=0 && turn(B,C,P,axis)*sign>=0 &&
                    turn(C,A,P,axis)*sign>=0) break;
            }
            if (j!=n) continue;
            out.push_back(face[a]); out.push_back(face[b]); out.push_back(face[c]);
            if (n==3) return;
            face.erase(face.begin()+b); --n;
            break;
        }
        if (previous==n) f.fail("non-simple polygon");
    }
}

bool load(const string &path,Model &out,string &error,bool allowMissingMTL=false) {
    error.clear();
    try {
        File f(path);
        Model m;
        vector<V> pos,norm;
        vector<Vertex> face;
        typedef std::pair<string,int> Key;
        std::map<Key,int> ids;
        string object,group,folder=path.substr(0,path.find_last_of("/\\")+1);
        int tex=0,batch=-1,mat=material(m,"");
        while (f.next()) {
            if (f.op=="v") {
                V v=f.value();
                if (pos.empty()) m.lo=m.hi=v;
                if (v.x<m.lo.x) m.lo.x=v.x;
                if (v.y<m.lo.y) m.lo.y=v.y;
                if (v.z<m.lo.z) m.lo.z=v.z;
                if (v.x>m.hi.x) m.hi.x=v.x;
                if (v.y>m.hi.y) m.hi.y=v.y;
                if (v.z>m.hi.z) m.hi.z=v.z;
                pos.push_back(v);
            } else if (f.op=="vn") norm.push_back(unit(f.value()));
            else if (f.op=="vt") { f.number(); if (*f.p) f.number(); ++tex; }
            else if (f.op=="o") { object=f.p; group.clear(); batch=-1; }
            else if (f.op=="g") { group=f.p; batch=-1; }
            else if (f.op=="mtllib") {
                string name=f.p;
                if (name.size()>1 && name[0]=='"' && name[name.size()-1]=='"')
                    name=name.substr(1,name.size()-2);
                if (name.empty() || name[0]=='/' || name[0]=='\\' || name.find(':')!=string::npos)
                    f.fail("expected a relative MTL filename");
                readMTL(m,folder+name,allowMissingMTL);
            } else if (f.op=="usemtl") {
                if (!*f.p) f.fail("missing material name");
                mat=material(m,f.p); batch=-1;
            } else if (f.op=="f") {
                if (batch<0) {
                    Key key(object.empty()?group:object,mat);
                    int &id=ids[key];
                    if (!id) {
                        Batch b; b.object=key.first; b.material=mat;
                        m.batches.push_back(b); id=int(m.batches.size());
                    }
                    batch=id-1;
                }
                face.clear();
                while (*f.p) {
                    Vertex v={};
                    v.p=pos[f.index(int(pos.size()))];
                    if (*f.p=='/') {
                        ++f.p;
                        if (*f.p!='/') f.index(tex);
                        if (*f.p=='/') { ++f.p; v.n=norm[f.index(int(norm.size()))]; }
                    }
                    if (!endToken(*f.p)) f.fail("invalid face corner");
                    f.p=skip(f.p);
                    if (face.size()>=4096) f.fail("polygon too large");
                    face.push_back(v);
                }
                triangulate(face,m.batches[batch].vertices,f);
            }
        }
        size_t count=0;
        for (size_t i=0;i<m.batches.size();++i) count+=m.batches[i].vertices.size();
        if (!count) f.fail("no drawable triangles");
        out.positions=int(pos.size()); out.lo=m.lo; out.hi=m.hi; out.missingMTL=m.missingMTL;
        out.materials.swap(m.materials); out.batches.swap(m.batches);
        return true;
    } catch (const std::exception &e) { error=e.what(); return false; }
}
} // namespace obj

using namespace std;
using obj::V;
const float RAD=0.01745329252f;
V vec(float x,float y,float z){ V a={x,y,z}; return a; }
V operator+(V a,V b){return vec(a.x+b.x,a.y+b.y,a.z+b.z);}
V operator-(V a,V b){return vec(a.x-b.x,a.y-b.y,a.z-b.z);}
V operator*(V a,float s){return vec(a.x*s,a.y*s,a.z*s);}
float limit(float x,float lo,float hi){return max(lo,min(x,hi));}

static int W=1440,H=900,selectedView=0,prevTime;
static bool lights[3]={true,true,true},paused=false,wire=false,hud=true,watch=true;
static bool keys[256]={};
static double elapsed=0;
static bool guides=false,exploded=false;
static float separation=0;
static string assets;
static GLuint program=0,shadowFBO=0,shadowTex=0;
static GLfloat shadowMat[16];
struct Draw {
    GLuint buffer; int count,kind;
    string object;
    obj::Material mat;
};
static vector<Draw> parts;
static int triangles,vertices;
static float modelScale=1;
static V center;
static string basenameOf(const string &s){return s.substr(s.find_last_of("/\\")+1);}
static string fileName;
static bool missingMTL=false;
#ifdef _WIN32
static HWND viewport=NULL;
static string utf8(const wchar_t *w){
    int n=WideCharToMultiByte(CP_UTF8,0,w,-1,NULL,0,NULL,NULL);
    vector<char> v(n);
    if(!n)return "";
    WideCharToMultiByte(CP_UTF8,0,w,-1,&v[0],n,NULL,NULL);
    return &v[0];
}
static wstring wide(const string &s){
    int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,NULL,0);
    if(!n)return L"";
    vector<wchar_t> buf(n);
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,&buf[0],n);
    return &buf[0];
}
static bool fileInfo(const string &path,BY_HANDLE_FILE_INFORMATION &info){
    HANDLE file=CreateFileW(wide(path).c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                            NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return false;
    BOOL ok=GetFileInformationByHandle(file,&info);
    CloseHandle(file);
    return ok!=0;
}
#endif
// Only the supplied model has the pivots required by the watch animation.
// Compare file identities so relative paths work and other watch.obj files stay generic.
static bool isWatch(const string &path){
    string bundled=assets+"watch.obj";
    if(path==bundled)return true;
#ifdef _WIN32
    BY_HANDLE_FILE_INFORMATION a,b;
    return fileInfo(path,a) && fileInfo(bundled,b) &&
           a.dwVolumeSerialNumber==b.dwVolumeSerialNumber &&
           a.nFileIndexHigh==b.nFileIndexHigh && a.nFileIndexLow==b.nFileIndexLow;
#else
    struct stat a,b;
    return stat(path.c_str(),&a)==0 && stat(bundled.c_str(),&b)==0 &&
           a.st_dev==b.st_dev && a.st_ino==b.st_ino;
#endif
}
static void alert(const string &msg){
    cerr<<msg<<endl;
#ifdef _WIN32
    MessageBoxW(NULL,wide(msg).c_str(),L"机械腕表  /  OBJ Viewer",MB_OK|MB_ICONWARNING);
#endif
}

// Orbit keeps the target fixed. Fly keeps the eye fixed when looking around.
struct Camera {
    V eye,target,front,right,up;
    float yaw,pitch,roll,distance;
    bool fly;
    V pivot,focusStart;
    float presetDistance,startDistance,endDistance,progress;
    float panX,panY,startPanX,startPanY;
    void sync(){
        float a=yaw*RAD,b=pitch*RAD,r=roll*RAD;
        front=vec(-sinf(a)*cosf(b),-sinf(b),-cosf(a)*cosf(b));
        V h=vec(cosf(a),0,-sinf(a)),v=vec(-sinf(a)*sinf(b),cosf(b),-cosf(a)*sinf(b));
        right=h*cosf(r)+v*sinf(r); up=v*cosf(r)-h*sinf(r);
        if(fly)target=eye+front*distance;else eye=target-front*distance;
    }
    void preset(int i){
        panX=panY=0;
        if(i!=5){exploded=false;separation=0;}
        guides=(i==5);selectedView=i;fly=false;roll=0;target=vec(0,0,-4);
        if(!watch){target=vec(0,0,0);yaw=pitch=0;distance=148;}
        else if(i==0){yaw=28;pitch=-17;roll=21;distance=134;target=vec(1,-5,-14);}
        else if(i==1){yaw=0;pitch=0;distance=83;target=vec(0,0,0);}
        else if(i==2){yaw=-10;pitch=9;distance=29;target=vec(0,-8.35f,-1);}
        else if(i==3){yaw=180;pitch=0;distance=41;target=vec(0,0,-8);}
        else if(i==5){yaw=49;pitch=-10;roll=-7;distance=186;target=vec(0,0,15);}
        else if(i==6){yaw=-13;pitch=10;distance=20;target=vec(0,-8.35f,-1);}
        else {yaw=53;pitch=-19;roll=-18;distance=179;target=vec(0,0,-25);}
        pivot=target;presetDistance=distance;progress=1;
        sync();
        if(i==6)fly=true;
    }
    // Preserve the first frame when leaving free flight. Slide the orbit target
    // back onto the selected part, retaining the depth seen from the new eye.
    void focus(bool fit){
        guides=false;fly=false;
        V delta=pivot-eye;
        float depth=delta.x*front.x+delta.y*front.y+delta.z*front.z;
        focusStart=target;startDistance=distance;progress=0;
        startPanX=panX;startPanY=panY;
        // Pure strafing should not introduce a tiny zoom from rounding errors.
        if(!fit && fabsf(depth-distance)<.001f)endDistance=distance;
        else endDistance=fit||depth<presetDistance*.24f||depth>560 ? presetDistance:depth;
    }
    void refocus(float dt){
        if(progress>=1)return;
        progress=min(1.f,progress+dt/.32f);
        float s=progress*progress*(3-2*progress);
        panX=startPanX*(1-s);panY=startPanY*(1-s);
        target=focusStart*(1-s)+pivot*s;
        distance=startDistance*(1-s)+endDistance*s;
        sync();
    }
    void toggleMode(){
        if(fly)focus(false);
        else {guides=false;progress=1;fly=true;sync();}
    }
    void move(V delta){eye=eye+delta;target=target+delta;}
    void zoom(float steps){
        refocus(1);
        guides=false;
        if(fly)move(front*(steps*(selectedView==6?.45f:1.8f)));
        else distance=limit(distance*powf(.90f,steps),3,560);
        sync();
    }
    void walk(float dt){
        if(!fly)return;
        float x=float(keys['d']-keys['a']),y=float(keys['e']-keys['q']),z=float(keys['w']-keys['s']);
        float len=sqrtf(x*x+y*y+z*z);
        if(len==0)return;
        float speed=selectedView==6?2.8f:limit(distance*.31f,6,48);
        move((front*z+right*x+up*y)*(dt*speed/len));
    }
} cam;

static int materialType(const string &s){
    if(s=="dial_sunray")return 2;
    if(s.find("case_leather")==0)return 3;
    if(s=="dial_lume"||s=="dial_ink"||s=="dial_enamel")return 4;
    if(s=="case_metal_brushed"||s=="mech_metal_satin")return 5;
    return s.find("_metal_")!=string::npos?1:0;
}

static bool loadModel(const string &path){
    obj::Model m;string reason;
    if(!obj::load(path,m,reason,true)){alert(reason);return false;}
    V span=m.hi-m.lo;
    float extent=max(span.x,max(span.y,span.z));
    if(extent<1e-6f){alert("Empty bounding box");return false;}
    watch=isWatch(path);
    missingMTL=m.missingMTL;
    fileName=basenameOf(path);
#ifdef _WIN32
    wstring caption=L"SIHAN   |   22651076   |   ";
    caption+=watch?L"Mechanical Watch   -   ":L"OBJ Viewer   -   ";
    caption+=wide(fileName);
    if(missingMTL)caption+=L"   [Missing MTL]";
    if(viewport)SetWindowTextW(viewport,caption.c_str());
#endif
    center=watch?vec(0,0,0):(m.hi+m.lo)*.5f;
    modelScale=watch?1.f:54.f/extent;
    for(size_t i=0;i<parts.size();++i)glDeleteBuffers(1,&parts[i].buffer);
    parts.clear();triangles=0;vertices=m.positions;
    for(size_t i=0;i<m.batches.size();++i){
        const obj::Batch &b=m.batches[i]; if(b.vertices.empty())continue;
        Draw d;
        d.object=b.object;d.mat=m.materials[b.material];d.kind=watch?materialType(d.mat.name):0;
        d.count=int(b.vertices.size());triangles+=d.count/3;
        glGenBuffers(1,&d.buffer); glBindBuffer(GL_ARRAY_BUFFER,d.buffer);
        glBufferData(GL_ARRAY_BUFFER,d.count*sizeof(obj::Vertex),&b.vertices[0],GL_STATIC_DRAW);
        parts.push_back(d);
    }
    glBindBuffer(GL_ARRAY_BUFFER,0);
    cam.preset(0);elapsed=0;
    prevTime=glutGet(GLUT_ELAPSED_TIME);
    return true;
}

static GLuint shader(GLenum type,const string &file){
    FILE *f=obj::openFile(assets+file);
    if(!f)throw runtime_error("Missing shader "+file);
    vector<char> bytes(65536);
    size_t len=fread(&bytes[0],1,bytes.size()-1,f);fclose(f);
    bytes[len]=0;
    const char *source=&bytes[0];
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&source,NULL);glCompileShader(id);
    GLint ok=0;glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[4096];glGetShaderInfoLog(id,sizeof(log),NULL,log);throw runtime_error(file+"\n"+log);}
    return id;
}
static GLint uniform(const char *s){return glGetUniformLocation(program,s);}
static void bindV(const char *s,V v){glUniform3f(uniform(s),v.x,v.y,v.z);}
static void initRender(){
    GLuint vs=shader(GL_VERTEX_SHADER,"studio.vert"),fs=shader(GL_FRAGMENT_SHADER,"studio.frag");
    program=glCreateProgram();
    glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
    glDeleteShader(vs);glDeleteShader(fs);
    GLint ok;glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){char log[4096];glGetProgramInfoLog(program,sizeof(log),NULL,log);throw runtime_error(log);}
    // Optional depth pass for shadows cast by the key light.
    if(!GLEW_EXT_framebuffer_object)return;
    glGenTextures(1,&shadowTex);glBindTexture(GL_TEXTURE_2D,shadowTex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,2048,2048,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,NULL);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glGenFramebuffersEXT(1,&shadowFBO);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,shadowFBO);
    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT,GL_DEPTH_ATTACHMENT_EXT,GL_TEXTURE_2D,shadowTex,0);
    glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
    bool complete=glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT)==GL_FRAMEBUFFER_COMPLETE_EXT;
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,0);glBindTexture(GL_TEXTURE_2D,0);
    if(!complete){glDeleteFramebuffersEXT(1,&shadowFBO);shadowFBO=0;}
}

// The hands share an axis, the balance wheel has its own pivot below the dial.
static void animate(const string &name){
    // Exploded view: separate four assemblies along the spindle.
    if(separation>0 && name.find("case_")!=0){
        float dz=31;
        if(name=="Midnight_Dial"||name=="Chapter"||name=="Open_Heart"||name=="Signature")dz=55;
        if(name=="Hour"||name=="Minute"||name=="Second"||name=="Pin")dz=73;
        glTranslatef(0,0,dz*separation*separation*(3-2*separation));
    }
    const double t=elapsed; // OBJ hands start at 10:09:38
    if(name=="Hour")glRotated(-fmod(t/120.,360.),0,0,1);
    if(name=="Minute")glRotated(-fmod(t/10.,360.),0,0,1);
    if(name=="Second")glRotated(-fmod(t*6.,360.),0,0,1);
    if(name=="OscillatingWeight")glRotated(19*sin(elapsed*1.1),0,0,1);
    if(name=="Balance"){
        glTranslatef(0,-8.35f,0);glRotated(22*sin(elapsed*12.5663706),0,0,1);
        glTranslatef(0,8.35f,0);
    }
}
static void mesh(bool shaded){
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glScalef(modelScale,modelScale,modelScale);glTranslatef(-center.x,-center.y,-center.z);
    glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_NORMAL_ARRAY);
    for(size_t i=0;i<parts.size();++i){
        const Draw &d=parts[i];
        glPushMatrix();
        if(watch)animate(d.object);
        if(shaded){
            bindV("kd",d.mat.kd);bindV("ks",d.mat.ks);bindV("ke",d.mat.ke);
            glUniform1f(uniform("gloss"),limit(d.mat.ns,2,400));glUniform1i(uniform("kind"),d.kind);
        }
        glBindBuffer(GL_ARRAY_BUFFER,d.buffer);
        glVertexPointer(3,GL_FLOAT,sizeof(obj::Vertex),0);
        glNormalPointer(GL_FLOAT,sizeof(obj::Vertex),(void*)offsetof(obj::Vertex,n));
        glDrawArrays(GL_TRIANGLES,0,d.count);
        glPopMatrix();
    }
    glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_NORMAL_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER,0);glLoadIdentity();
}

static void shadowPass(){
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,shadowFBO);
    glViewport(0,0,2048,2048);glClear(GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    glOrtho(-59,59,-59,59,20,245);
    gluLookAt(-62,74,86,0,0,-12,0,1,0);
    glGetFloatv(GL_PROJECTION_MATRIX,shadowMat);
    glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.35f,2.f);
    mesh(false);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,0);
}
// Render geometry at double resolution, then resolve before drawing crisp labels.
static GLuint studio=0,paint=0,depth=0;
static int factor=1;
static void resizeTarget(){
    factor=1;
    if(!GLEW_EXT_framebuffer_object || W>2560 || H>1600 || W*H>3900000)return;
    if(!studio){
        glGenFramebuffersEXT(1,&studio);glGenTextures(1,&paint);glGenTextures(1,&depth);
    }
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,studio);
    for(int i=0;i<2;i++){
        GLuint tex=i?depth:paint;
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexImage2D(GL_TEXTURE_2D,0,i?GL_DEPTH_COMPONENT24:GL_RGBA8,W*2,H*2,0,
                     i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,NULL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,i?GL_NEAREST:GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,i?GL_NEAREST:GL_LINEAR);
        glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT,i?GL_DEPTH_ATTACHMENT_EXT:GL_COLOR_ATTACHMENT0_EXT,
                                  GL_TEXTURE_2D,tex,0);
    }
    if(glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT)==GL_FRAMEBUFFER_COMPLETE_EXT)factor=2;
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,0);glBindTexture(GL_TEXTURE_2D,0);
}
static void resolve(){
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,0);
    glViewport(0,0,W,H);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glUseProgram(program);
    glUniform1i(uniform("post"),1);
    glUniform2f(uniform("texel"),1.f/W,1.f/H);
    glUniform1i(uniform("imageRGB"),1);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,paint);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,depth);
    glRectf(-1,-1,1,1);
    glBindTexture(GL_TEXTURE_2D,0);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,0);glActiveTexture(GL_TEXTURE0);
    glUniform1i(uniform("post"),0);glUseProgram(0);
}
static void background();
static float guideX[4];
static void drawScene(){
    glEnable(GL_DEPTH_TEST);
    bool shadows=shadowFBO && lights[0] && !wire && separation==0;
    if(shadows)shadowPass();
    if(factor==2)glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,studio);
    glViewport(0,0,W*factor,H*factor);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);
    background();
    glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    double aspect=double(W)/H, fy=32.;
    if(aspect<1.)fy=atan(tan(16.*RAD)/aspect)*2./RAD;
    if(watch&&selectedView==3)fy=atan(tan(fy*.5*RAD)*1.62)*2./RAD;
    if(selectedView==5 && aspect<1.56)fy=atan(tan(16.*RAD)*1.56/aspect)*2./RAD;
    // Shift the projected image so the orbit pivot stays under the same pixel.
    glTranslatef(cam.panX,cam.panY,0);
    gluPerspective(fy,aspect,.15,950.);
    V e=cam.eye,t=cam.target,u=cam.up;
    gluLookAt(e.x,e.y,e.z,t.x,t.y,t.z,u.x,u.y,u.z);
    if(guides){
        // Project the shaft centres for the four exploded-view captions.
        double depth[]={73,55,31,-4},m[16];
        glGetDoublev(GL_PROJECTION_MATRIX,m);
        for(int i=0;i<4;i++)guideX[i]=float((1+(m[8]*depth[i]+m[12])/(m[11]*depth[i]+m[15]))*W*.5);
    }
    if(wire){
        glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1,1);
        glColor3f(.036f,.067f,.098f);mesh(false);glDisable(GL_POLYGON_OFFSET_FILL);
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);glLineWidth(factor==2?1.4f:1.f);
    }
    glUseProgram(program);
    glBindTexture(GL_TEXTURE_2D,shadowTex);
    glUniform1i(uniform("useShadow"),shadows);
    glUniform1i(uniform("depthMap"),0);
    glUniformMatrix4fv(uniform("lightVP"),1,GL_FALSE,shadowMat);
    glUniform1f(uniform("spread"),separation);
    glUniform1i(uniform("wire"),wire);bindV("eye",e);
    glUniform3f(uniform("enabled"),lights[0],lights[1],lights[2]);
    mesh(true);
    glUseProgram(0);glBindTexture(GL_TEXTURE_2D,0);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glDisable(GL_DEPTH_TEST);
    if(factor==2)resolve();
}

// Minimal presentation overlay; H leaves only the model.
static void ortho(){
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,W,H,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
}
static void color(unsigned rgb,float a=1){
    glColor4f(((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,a);
}
static void background(){
    ortho();glDisable(GL_DEPTH_TEST);
    glBegin(GL_TRIANGLE_FAN);
    color(0x455868);glVertex2f(W*.47f,H*.43f);
    for(int i=0;i<=80;++i){
        float a=i*RAD*4.5f;
        color(0x060F1C);glVertex2f(W*(.47f+.77f*cosf(a)),H*(.43f+1.09f*sinf(a)));
    }
    glEnd();
    glBegin(GL_QUADS);
    color(0x0A1420,.19f);glVertex2i(0,0);glVertex2i(W,0);
    color(0x05101A,.77f);glVertex2i(W,H);glVertex2i(0,H);
    glEnd();
}
static void rect(float x,float y,float w,float h,unsigned rgb,float alpha=1){
    color(rgb,alpha);glRectf(x,y,x+w,y+h);
}
#ifdef _WIN32
struct Label {GLuint tex; int w,h;};
static Label makeLabel(const wstring &s,int px){
    HDC dc=CreateCompatibleDC(NULL);
    HFONT font=CreateFontW(-2*px,0,0,0,px>21?600:400,FALSE,FALSE,FALSE,
       DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Microsoft YaHei UI");
    HGDIOBJ old=SelectObject(dc,font);
    SIZE extent;GetTextExtentPoint32W(dc,s.c_str(),int(s.size()),&extent);
    int w=(extent.cx+11)&~7, h=(extent.cy+5)&~1;
    BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
    unsigned char *bits=0;
    HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&bits,NULL,0);
    HGDIOBJ previous=SelectObject(dc,bmp);
    PatBlt(dc,0,0,w,h,BLACKNESS);SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
    TextOutW(dc,2,2,s.c_str(),int(s.size()));GdiFlush();
    vector<unsigned char> alpha(w*h);
    for(int i=0;i<w*h;++i)alpha[i]=bits[4*i];
    SelectObject(dc,previous);DeleteObject(bmp);SelectObject(dc,old);DeleteObject(font);DeleteDC(dc);
    Label a;a.w=w/2;a.h=h/2;
    glGenTextures(1,&a.tex);glBindTexture(GL_TEXTURE_2D,a.tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,w,h,0,GL_ALPHA,GL_UNSIGNED_BYTE,&alpha[0]);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    return a;
}
#endif
static void label(int x,int y,const string &text,int size,unsigned tint,float align=0){
    color(tint);
#ifdef _WIN32
    static map<pair<string,int>,Label> cache;
    pair<string,int> id(text,size);
    if(!cache.count(id)){
        if(cache.size()>160){
            for(map<pair<string,int>,Label>::iterator i=cache.begin();i!=cache.end();++i)
                glDeleteTextures(1,&i->second.tex);
            cache.clear();
        }
        cache[id]=makeLabel(wide(text),size);
    }
    Label a=cache[id];x-=int(a.w*align);y-=a.h/2;
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,a.tex);
    glBegin(GL_QUADS);
    glTexCoord2i(0,0);glVertex2i(x,y);glTexCoord2i(1,0);glVertex2i(x+a.w,y);
    glTexCoord2i(1,1);glVertex2i(x+a.w,y+a.h);glTexCoord2i(0,1);glVertex2i(x,y+a.h);
    glEnd();glDisable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,0);
#else
    void *font=size>=18?GLUT_BITMAP_HELVETICA_18:GLUT_BITMAP_HELVETICA_12;
    const unsigned char *s=(const unsigned char*)text.c_str();
    glRasterPos2i(x-int(align*glutBitmapLength(font,s)),y+5);glutBitmapString(font,s);
#endif
}
#ifdef _WIN32
#define LANGTEXT(c,e) utf8(L##c)
#else
#define LANGTEXT(c,e) string(e)
#endif
static const unsigned gold=0xF3CE8C, white=0xF4F5F7, mist=0xBDCEDA;
static void overlay(){
    if(!hud||W<400||H<260)return;
    ortho();
    // Keep the controls legible over close-ups.
    if(cam.fly || cam.distance<78 || wire || selectedView==3){
        glBegin(GL_QUADS);
        color(0x051019,.88f);glVertex2i(0,H);glVertex2i(W,H);
        color(0x051019,0);glVertex2i(W,H-130);glVertex2i(0,H-130);
        color(0x051019,.88f);glVertex2i(0,0);glVertex2i(W,0);
        color(0x051019,0);glVertex2i(W,160);glVertex2i(0,160);
        glEnd();
    }
    if(guides && separation>=.99f && W>=930 && H>=550){
        const string captions[]={LANGTEXT("指针","Hands"),LANGTEXT("表盘","Dial"),
                                  LANGTEXT("机芯","Calibre"),LANGTEXT("表壳与表带","Case and strap")};
        float start[]={.674f,.724f,.683f,.772f};
        for(int i=0;i<4;++i){
            float x=guideX[i],y=H*start[i];
            rect(x-2,y,4,4,gold);rect(x,y+4,1,H*.81f-y,gold,.64f);
            label(int(x),int(.81f*H)+21,captions[i],16,white,.5f);
        }
    }
    const string names[]={LANGTEXT("主光","Key"),LANGTEXT("补光","Fill"),LANGTEXT("轮廓光","Rim")};
    const string views[]={LANGTEXT("斜侧","Oblique"),LANGTEXT("正面","Front"),LANGTEXT("擒纵","Escapement"),
                         LANGTEXT("机芯","Movement"),LANGTEXT("全貌","Full"),LANGTEXT("分解","Exploded"),
                         LANGTEXT("摆轮近景","Balance")};
    string title=watch?LANGTEXT("机械腕表","Mechanical Watch"):fileName;
#ifdef _WIN32
    if(!watch){
        wstring shortName=wide(title);
        size_t limitChars=size_t(min(24,(W-(W>=770?406:70))/28));
        if(shortName.size()>limitChars){
            size_t n=limitChars-5;
            if(shortName[n-1]>=0xd800 && shortName[n-1]<=0xdbff)--n;
            title=utf8((shortName.substr(0,n)+L"….obj").c_str());
        }
    }
#endif
    rect(34,32,30,2,gold);
    label(75,33,"S I H A N    /    0 3",13,gold);
    label(32,70,title,27,white);
    ostringstream counts;
    counts<<vertices<<LANGTEXT(" 顶点    /    "," vertices    /    ")<<triangles<<LANGTEXT(" 三角形"," triangles");
    label(33,105,counts.str(),14,mist);
    if(missingMTL)label(33,130,LANGTEXT("缺少 MTL，使用默认材质","Missing MTL / default material"),14,gold);
    if(W>=770){
        const unsigned tint[]={0xFFCB81,0xA7D7FF,0xD8D1FF};
        for(int i=0;i<3;++i){
            int x=W-344+106*i;
            rect(float(x),27,96,36,0x06101D,.65f);
            rect(float(x),61,96,2,lights[i]?tint[i]:0x435161);
            label(x+13,44,string(1,char('1'+i)),15,lights[i]?tint[i]:0x7C8999);
            label(x+35,44,names[i],15,lights[i]?white:0x8A96A4);
        }
    }
    string status=cam.fly?LANGTEXT("视点漫游","Free flight"):LANGTEXT("模型观察","Orbit");
    if(watch) status+="    /    "+views[selectedView];
    if(wire)status+=LANGTEXT("    /    线框","    /    Wire");
    if(paused && watch)status+=LANGTEXT("    /    已暂停","    /    Paused");
    rect(34,float(H-83),3,17,gold);
    label(48,H-75,status,16,white);
    if(W>970){
        string tip=cam.fly?LANGTEXT("左键环顾    WASD 移动    Q / E 升降    Tab 模型观察","Drag look     WASD move     Q/E down/up     Tab orbit"):
            LANGTEXT("左键旋转    右键平移    滚轮缩放    Tab 漫游","Left orbit     Right pan     Wheel zoom     Tab fly");
        label(33,H-36,tip,14,mist);
#ifdef _WIN32
        string extra=watch?LANGTEXT("V 视角   M 机芯漫游   X 分解   空格 暂停   C 居中   F 线框   O 打开   R 复位   H 隐藏",""):
                             LANGTEXT("B 腕表    C 居中    F 线框    O 打开或拖入 OBJ    R 复位    H 隐藏","");
#else
        string extra=watch?"V view   M fly close   X split   Space pause   C center   F wire   R reset   H hide":
                           "B watch   C center   F wire   R reset   H hide";
#endif
        label(W-33,H-36,extra,14,mist,1);
    }else label(33,H-35,watch?"Tab   /   V   /   M   /   X   /   C   /   F   /   R   /   H":
                              "Tab   /   B   /   C   /   F   /   R   /   H",13,mist);
}
static void display(){
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    drawScene();
    glEnable(GL_BLEND);overlay();
    glutSwapBuffers();
}
static int button=-1,lastX,lastY;
static void resize(int w,int h){W=max(1,w);H=max(1,h);resizeTarget();glViewport(0,0,W,H);}
static void mouse(int b,int state,int x,int y){
    if(state==GLUT_DOWN && hud && W>=770 && H>=260 && b==GLUT_LEFT_BUTTON && y>=27 && y<63){
        for(int i=0;i<3;++i){
            int dx=x-(W-344+i*106);
            if(dx>=0 && dx<96){lights[i]=!lights[i];glutPostRedisplay();return;}
        }
    }
    button=state==GLUT_DOWN?b:-1;lastX=x;lastY=y;
}
static void drag(int x,int y){
    cam.refocus(1);
    guides=false;
    float dx=float(x-lastX),dy=float(y-lastY);lastX=x;lastY=y;
    if(button==GLUT_LEFT_BUTTON){
        float s=cam.fly?.18f:.35f,roll=cam.roll*RAD;
        cam.yaw-=s*(dx*cosf(roll)+dy*sinf(roll));
        cam.pitch=limit(cam.pitch+s*(dy*cosf(roll)-dx*sinf(roll)),-89,89);cam.sync();
    }else if(button==GLUT_RIGHT_BUTTON){
        if(cam.fly)cam.move((cam.up*dy-cam.right*dx)*(.574f*cam.distance/min(W,H))*(selectedView==3?1.62f:1.f));
        else {cam.panX+=2*dx/W;cam.panY-=2*dy/H;}
    }
    glutPostRedisplay();
}
static void wheel(int,int d,int,int){cam.zoom(float(d));glutPostRedisplay();}
static void reset(){
    cam.preset(0);lights[0]=lights[1]=lights[2]=true;
    wire=false;hud=true;elapsed=0;
    memset(keys,0,sizeof(keys));button=-1;
}
#ifdef _WIN32
// Queue the drop. FreeGLUT's timer consumes it with a current OpenGL context.
static WNDPROC previousProc=NULL;
static string pendingOBJ;
static LRESULT CALLBACK viewerProc(HWND window,UINT msg,WPARAM wp,LPARAM lp){
    if(msg!=WM_DROPFILES)return CallWindowProcW(previousProc,window,msg,wp,lp);
    HDROP drop=reinterpret_cast<HDROP>(wp);
    UINT count=DragQueryFileW(drop,0xffffffff,NULL,0);
    for(UINT i=0;i<count;++i){
        wchar_t path[4096];
        UINT n=DragQueryFileW(drop,i,NULL,0);
        if(n>4 && n<4096 && DragQueryFileW(drop,i,path,4096)==n &&
           !_wcsicmp(path+n-4,L".obj")){
            pendingOBJ=utf8(path);
            break;
        }
    }
    DragFinish(drop);
    return 0;
}
static void openModel(){
    wchar_t path[4096]={0};OPENFILENAMEW f={0};f.lStructSize=sizeof(f);
    f.hwndOwner=GetActiveWindow();f.lpstrFilter=L"Wavefront OBJ\0*.obj\0\0";
    f.lpstrFile=path;f.nMaxFile=4096;f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    memset(keys,0,sizeof(keys));
    if(GetOpenFileNameW(&f) && loadModel(utf8(path)))reset();
    prevTime=glutGet(GLUT_ELAPSED_TIME);
}
#endif
static void key(unsigned char code,int,int){
    int k=tolower(code);keys[k]=true;
    if(k>='1'&&k<='3')lights[k-'1']=!lights[k-'1'];
    if(k=='\t')cam.toggleMode();
    if(k=='c')cam.focus(true);
    if(k=='v'&&watch)cam.preset(selectedView>=4?0:selectedView+1);
    if(k=='m'&&watch)cam.preset(6);
    if(k=='x'&&watch){
        exploded=!exploded;
        if(selectedView!=5)cam.preset(5);
    }
    if(k=='f')wire=!wire;
    if(k=='h')hud=!hud;
    if(k==' '&&watch)paused=!paused;
    if(k=='r')reset();
    if(k=='b'&&loadModel(assets+"watch.obj"))reset();
#ifdef _WIN32
    if(k=='o')openModel();
#endif
    if(k==27)glutLeaveMainLoop();
    glutPostRedisplay();
}
static void release(unsigned char k,int,int){keys[tolower(k)]=false;}
static void entry(int state){if(state==GLUT_LEFT){memset(keys,0,sizeof(keys));button=-1;}}
static void tick(int){
#ifdef _WIN32
    if(!pendingOBJ.empty()){
        string path;path.swap(pendingOBJ);
        memset(keys,0,sizeof(keys));button=-1;
        if(loadModel(path))reset();
        prevTime=glutGet(GLUT_ELAPSED_TIME);
        glutPostRedisplay();
    }
#endif
    int now=glutGet(GLUT_ELAPSED_TIME);
    float dt=limit((now-prevTime)*.001f,0,.1f);prevTime=now;
    if(!paused && watch)elapsed+=dt;
    if(selectedView==5 && (!exploded||separation<1)){
        separation=limit(separation+(exploded?1:-1)*dt*.91f,0,1);
        if(!exploded&&separation==0)cam.preset(0);
        glutPostRedisplay();
    }
    if(cam.fly)cam.walk(dt);
    if(cam.progress<1){cam.refocus(dt);glutPostRedisplay();}
    if(cam.fly||(!paused&&watch))glutPostRedisplay();
    glutTimerFunc(16,tick,0);
}
int main(int argc,char **argv){
    string exe=argv[0],requested;
#ifdef _WIN32
    wchar_t path[4096];
    if(GetModuleFileNameW(NULL,path,4096))exe=utf8(path);
    int n=0;LPWSTR *args=CommandLineToArgvW(GetCommandLineW(),&n);
    if(args&&n>1)requested=utf8(args[1]);
    if(args)LocalFree(args);
    DWORD processIds[2];
    if(GetConsoleProcessList(processIds,2)==1)ShowWindow(GetConsoleWindow(),SW_HIDE);
#else
    if(argc>1)requested=argv[1];
#endif
    assets=exe.substr(0,exe.find_last_of("/\\")+1)+"assets/";
    glutInit(&argc,argv);glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH|GLUT_MULTISAMPLE);
    glutSetOption(GLUT_MULTISAMPLE,4);
    W=min(W,glutGet(GLUT_SCREEN_WIDTH)-90);H=min(H,glutGet(GLUT_SCREEN_HEIGHT)-135);
    glutInitWindowSize(W,H);glutCreateWindow("SIHAN   |   Mechanical Watch   -   OBJ Viewer   /   22651076");
#ifdef _WIN32
    // Keep WASD and other shortcuts out of the text input method in this viewport only.
    viewport=WindowFromDC(wglGetCurrentDC());
    if(viewport){
        ImmAssociateContext(viewport,NULL);
        previousProc=reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(viewport,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(viewerProc)));
        if(previousProc)DragAcceptFiles(viewport,TRUE);
    }
#endif
    if(glewInit()!=GLEW_OK||!GLEW_VERSION_2_1){alert("OpenGL 2.1 compatibility context required.");return 1;}
    try{
        initRender();
        if(requested.empty()||!loadModel(requested))
            if(!loadModel(assets+"watch.obj"))return 2;
    }catch(const exception &e){alert(e.what());return 3;}
    glutDisplayFunc(display);glutReshapeFunc(resize);
    glutMouseFunc(mouse);glutMotionFunc(drag);glutMouseWheelFunc(wheel);
    glutIgnoreKeyRepeat(1);glutKeyboardFunc(key);glutKeyboardUpFunc(release);
    glutEntryFunc(entry);
    prevTime=glutGet(GLUT_ELAPSED_TIME);glutTimerFunc(16,tick,0);
    glutMainLoop();return 0;
}
