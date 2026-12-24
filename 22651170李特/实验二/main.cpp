#define NOMINMAX
#include <windows.h>
#include <GLFW/glfw3.h>
#include <GL/glext.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#include "stb_image.h"
#include <algorithm>
#include <cmath>

#include <fstream>
#include <random>
#include <stdexcept>
#include <vector>
using namespace std;

constexpr double pi=3.141592653589793;
struct Vec { double x,y,z; };
Vec operator+(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec operator-(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec operator*(Vec a,double k){return {a.x*k,a.y*k,a.z*k};}

#define GL_PROCS(X) \
 X(CreateShader,CREATESHADER) X(ShaderSource,SHADERSOURCE) \
 X(CompileShader,COMPILESHADER) X(GetShaderiv,GETSHADERIV) \
 X(GetShaderInfoLog,GETSHADERINFOLOG) X(CreateProgram,CREATEPROGRAM) \
 X(AttachShader,ATTACHSHADER) X(LinkProgram,LINKPROGRAM) \
 X(GetProgramiv,GETPROGRAMIV) X(GetProgramInfoLog,GETPROGRAMINFOLOG) \
 X(UseProgram,USEPROGRAM) X(GetUniformLocation,GETUNIFORMLOCATION) \
 X(Uniform1i,UNIFORM1I) X(Uniform3f,UNIFORM3F) X(DeleteShader,DELETESHADER)
#define DECL(name,type) PFNGL##type##PROC gl##name;
GL_PROCS(DECL)
GLuint program,mesh,font,stars;
wstring assets;
string readAsset(string file){
    wstring path=assets+wstring(file.begin(),file.end());
    FILE* f=_wfopen(path.c_str(),L"rb");
    if(!f) throw runtime_error(file);
    fseek(f,0,SEEK_END);
    string data(ftell(f),0);
    rewind(f);
    auto n=fread(data.data(),1,data.size(),f);
    fclose(f);
    if(n!=data.size()) throw runtime_error(file);
    return data;
}
GLuint shader(GLenum type,const char* file){
    string text=readAsset(file);
    if(text.empty()) throw runtime_error(file);
    const char* src=text.c_str();
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&src,nullptr);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char log[2048]={}; glGetShaderInfoLog(id,sizeof log,nullptr,log);
        throw runtime_error(string(file)+log);
    }
    return id;
}
GLuint texture(const char* file){
    string bytes=readAsset(string("textures/")+file);
    int w,h,n;
    auto pixels=stbi_load_from_memory((const unsigned char*)bytes.data(),int(bytes.size()),&w,&h,&n,3);
    if(!pixels) throw runtime_error(file);
    GLuint id;
    glGenTextures(1,&id);
    glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,pixels);
    stbi_image_free(pixels);
    return id;
}
struct Body {const char* name; double radius,spin,tilt; GLuint map; Vec p;};
Body bodies[]={{"SUN",1.68,2,0,0,{}},{"EARTH",.94,12,23.4,0,{}},{"MOON",.39,8,6,0,{}}};
void initialize(){
#define LOAD(name,type) gl##name=(PFNGL##type##PROC)glfwGetProcAddress("gl" #name); if(!gl##name) throw runtime_error(#name);
    GL_PROCS(LOAD)
    program=glCreateProgram();
    for(auto s:{shader(GL_VERTEX_SHADER,"body.vert"),shader(GL_FRAGMENT_SHADER,"body.frag")}){
        glAttachShader(program,s); glDeleteShader(s);
    }
    glLinkProgram(program);
    GLint ok; glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){
        char log[2048]={}; glGetProgramInfoLog(program,sizeof log,nullptr,log);
        throw runtime_error(log);
    }
    bodies[1].map=texture("earth.jpg");
    bodies[2].map=texture("moon.jpg");
    mesh=glGenLists(1);
    glNewList(mesh,GL_COMPILE);
    for(int j=0;j<96;j++){
        glBegin(GL_TRIANGLE_STRIP);
        for(int i=0;i<=192;i++) for(int k:{0,1}){
            double u=i/192.,v=(j+k)/96.,lon=(u-.5)*2*pi,lat=(.5-v)*pi;
            double x=cos(lat)*sin(lon),y=sin(lat),z=cos(lat)*cos(lon);
            glTexCoord2d(u,v); glNormal3d(x,y,z); glVertex3d(x,y,z);
        }
        glEnd();
    }
    glEndList();
    mt19937 rng(2026);
    uniform_real_distribution<double> rand01(0,1);
    stars=glGenLists(1);
    glNewList(stars,GL_COMPILE);
    for(int j=1;j<=3;j++){
        glPointSize(j*.8f);
        glBegin(GL_POINTS);
        for(int i=0;i<1800/(j*j*j);i++){
            double c=.11+.6*pow(rand01(rng),3);
            glColor3d(c*.86,c,c*1.2); glVertex2d(rand01(rng),rand01(rng));
        }
        glEnd();
    }
    glEndList();
    HDC dc=wglGetCurrentDC();
    HFONT face=CreateFontA(-18,0,0,0,FW_MEDIUM,0,0,0,ANSI_CHARSET,0,0,0,0,"Consolas");
    auto old=SelectObject(dc,face);
    font=glGenLists(128);
    if(!wglUseFontBitmapsA(dc,32,95,font+32)) throw runtime_error("font");
    SelectObject(dc,old); DeleteObject(face);
}

double elapsed=0,yaw=0,pitch=.39,zoom=1,scale=1,lastX,lastY;
int width,height,selected=-1;
bool paused=false,lit=true,mapped=true,orbits=true,drag=false,help=true;
Vec orbit(double r,double angle){return {r*cos(angle),0,r*sin(angle)};}
// Rotate world coordinates into an orthographic camera centred between Sun and Earth.
Vec camera(Vec p){
    p=p-bodies[1].p*.46;
    double z=p.z*cos(yaw)-p.x*sin(yaw);
    return {p.x*cos(yaw)+p.z*sin(yaw),p.y*cos(pitch)-z*sin(pitch),p.y*sin(pitch)+z*cos(pitch)};
}
Vec screen(Vec p){return camera(p)*scale+Vec{width*.5,height*.5,0};}
int pick(double x,double y){
    int hit=-1;
    double nearest=-1e9;
    for(int i=0;i<3;i++){
        Vec c=screen(bodies[i].p);
        double dz2=pow(scale*bodies[i].radius,2)-pow(x-c.x,2)-pow(y-c.y,2);
        if(dz2>=0 && c.z+sqrt(dz2)>nearest){
            nearest=c.z+sqrt(dz2); hit=i;
        }
    }
    return hit;
}
void mouse(GLFWwindow* w,int button,int action,int){
    glfwGetCursorPos(w,&lastX,&lastY);
    if(button==GLFW_MOUSE_BUTTON_RIGHT) drag=action==GLFW_PRESS;
    if(button==GLFW_MOUSE_BUTTON_LEFT && action==GLFW_PRESS){
        int a,b; glfwGetWindowSize(w,&a,&b);
        if(a && b) selected=pick(lastX*width/a,height-lastY*height/b);
    }
}
void key(GLFWwindow* w,int k,int,int action,int){
    if(action!=GLFW_PRESS) return;
    switch(k){
        case GLFW_KEY_SPACE: paused=!paused; break;
        case GLFW_KEY_L: lit=!lit; break;
        case GLFW_KEY_T: mapped=!mapped; break;
        case GLFW_KEY_O: orbits=!orbits; break;
        case GLFW_KEY_H: help=!help; break;
        case GLFW_KEY_R: yaw=elapsed=0; pitch=.39; zoom=1; selected=-1; break;
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(w,true); break;
    }
}
void textAt(double x,double y,string s){
    glRasterPos2d(x,y); glListBase(font); glCallLists(int(s.size()),GL_UNSIGNED_BYTE,s.data());
}
void drawOrbit(Vec center,double radius){
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<360;i++){
        Vec p=camera(center+orbit(radius,i*pi/180));
        glVertex3d(p.x,p.y,-24);
    }
    glEnd();
}
void draw(){
    scale=min(width/11.8,height/6.8)*zoom;
    bodies[1].p=orbit(5.1,elapsed*.075-.50);
    bodies[2].p=bodies[1].p+orbit(1.87,elapsed*.32+.51);
    glViewport(0,0,width,height);
    glClearColor(.012,.022,.052,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0,width,0,height,-32,32);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glPushMatrix(); glScaled(width,height,1); glCallList(stars); glPopMatrix();
    glPushMatrix();
    glTranslated(width*.5,height*.5,0); glScaled(scale,scale,1);
    Vec sun=camera({});
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    for(int j=0;j<60;j++){
        glBegin(GL_TRIANGLE_STRIP);
        for(int k=0;k<=160;k++) for(int i:{j,j+1}){
            double r=1.66+i*.044,a=k*pi/80;
            glColor4d(1,.38,.07,.62*exp(-i*.24)+.15*exp(-i*.075));
            glVertex2d(sun.x+r*cos(a),sun.y+r*sin(a));
        }
        glEnd();
    }
    glDisable(GL_BLEND);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(-width/(2*scale),width/(2*scale),-height/(2*scale),height/(2*scale),-32,32);
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    if(orbits){
        glColor3f(.16,.24,.32); drawOrbit({},5.1); drawOrbit(bodies[1].p,1.87);
    }
    glUseProgram(program);
    auto uniform=[](const char* name){return glGetUniformLocation(program,name);};
    glUniform3f(uniform("sun"),sun.x,sun.y,sun.z);
    glUniform1i(uniform("lighting"),lit); glUniform1i(uniform("textured"),mapped);
    for(int i=0;i<3;i++){
        auto& b=bodies[i]; Vec p=camera(b.p);
        glUniform1i(uniform("body"),i); glBindTexture(GL_TEXTURE_2D,b.map);
        glPushMatrix();
        glTranslated(p.x,p.y,p.z);
        glRotated(pitch*180/pi,1,0,0); glRotated(yaw*180/pi,0,1,0);
        glRotated(-b.tilt,0,0,1); glRotated(elapsed*b.spin-(i==1?90:0),0,1,0);
        glScaled(b.radius,b.radius,b.radius); glCallList(mesh); glPopMatrix();
    }
    glUseProgram(0); glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0,width,0,height,-1,1);
    glMatrixMode(GL_MODELVIEW);
    if(selected>=0){
        auto& b=bodies[selected]; Vec c=screen(b.p);
        double r=b.radius*scale+8;
        glColor3f(.46,.94,1); glBegin(GL_LINE_LOOP);
        for(int i=0;i<180;i++) glVertex2d(c.x+r*cos(i*pi/90),c.y+r*sin(i*pi/90));
        glEnd();
        textAt(max(8.,min(width-65.,c.x-5*strlen(b.name))),max(44.,min(height-65.,c.y+r+13)),b.name);
    }
    if(help && width>=1150){
        glColor3f(.94,.96,1); textAt(26,height-38,"SUN  /  EARTH  /  MOON");
        glColor3f(.59,.72,.83);
        textAt(width-400,height-38,string(lit?"LIGHT ON ":"LIGHT OFF")+"    "+(mapped?"TEXTURE ON ":"TEXTURE OFF")+"    "+(paused?"PAUSED":"PLAYING"));
        textAt(26,24,"Click: select   RMB: rotate   Wheel: zoom   Space: pause   L: light   T: texture   O: orbits   R: reset   H: hide");
    }
}
void capture(const char* file){
    vector<unsigned char> rgb(width*height*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
    ofstream out(file,ios::binary);
    out<<"P6\n"<<width<<" "<<height<<"\n255\n";
    for(int y=height-1;y>=0;y--) out.write((char*)rgb.data()+3*y*width,3*width);
    if(!out || glGetError()!=GL_NO_ERROR) throw runtime_error("capture failed");
}
int main(int argc,char** argv) try {
    bool test=argc>1 && string(argv[1])=="--test";
    wchar_t exe[32768]; GetModuleFileNameW(nullptr,exe,32768);
    assets=wstring(exe);
    assets.resize(assets.find_last_of(L"\\")+1);
    if(GetFileAttributesW((assets+L"body.vert").c_str())==INVALID_FILE_ATTRIBUTES)
        assets+=L"../";
    glfwSetErrorCallback([](int,const char* s){fprintf(stderr,"%s\n",s);});
    if(!glfwInit()) return 1;
    glfwWindowHint(GLFW_SAMPLES,4);
    glfwWindowHint(GLFW_VISIBLE,!test);
    auto w=glfwCreateWindow(1280,720,"OpenGL Lab 02 | Sun, Earth & Moon",nullptr,nullptr);
    if(!w) return 2;
    glfwMakeContextCurrent(w); glfwSwapInterval(1);
    printf("%s\n",glGetString(GL_RENDERER));
    initialize();
    glfwSetWindowSizeLimits(w,720,400,GLFW_DONT_CARE,GLFW_DONT_CARE);
    glfwSetKeyCallback(w,key); glfwSetMouseButtonCallback(w,mouse);
    glfwSetCursorPosCallback(w,[](GLFWwindow*,double x,double y){
        if(drag){ yaw+=(x-lastX)*.006; pitch=clamp(pitch+(y-lastY)*.006,-1.55,1.55); }
        lastX=x; lastY=y;
    });
    glfwSetScrollCallback(w,[](GLFWwindow*,double,double y){zoom=clamp(zoom*exp(y*.11),.4,3.);});
    double last=glfwGetTime();
    while(!glfwWindowShouldClose(w)){
        glfwGetFramebufferSize(w,&width,&height);
        double now=glfwGetTime();
        if(!paused && !test) elapsed+=min(.1,now-last);
        last=now;
        if(!width || !height){glfwWaitEvents();continue;}
        draw();
        if(test){
            capture("scene.ppm");
            for(int i=0;i<3;i++){
                Vec p=screen(bodies[i].p);
                selected=pick(p.x,p.y);
                if(selected!=i) throw runtime_error("pick failed");
                draw(); capture((string(bodies[i].name)+".ppm").c_str());
            }
            if(pick(0,0)!=-1) throw runtime_error("background");
            selected=-1; lit=false; draw(); capture("dark.ppm");
            lit=true; mapped=false; draw(); capture("plain.ppm");
            break;
        }
        glfwSwapBuffers(w); glfwPollEvents();
    }
    glfwDestroyWindow(w); glfwTerminate();
    return 0;
} catch(const exception& e){fprintf(stderr,"%s\n",e.what());return 3;}

