// Windows / OpenGL compatibility profile. See README.md for the UCRT64 build.
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <GL/freeglut.h>
#include <GL/glext.h>
#include <cctype>
#include "mesh.hpp"
#include "hud.hpp"

// Load extensions through freeglut because Windows opengl32 exports only GL 1.1.
#define GL_API(X) \
    X(PFNGLCREATESHADERPROC, glCreateShader) \
    X(PFNGLSHADERSOURCEPROC, glShaderSource) \
    X(PFNGLCOMPILESHADERPROC, glCompileShader) \
    X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
    X(PFNGLDELETESHADERPROC, glDeleteShader) \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
    X(PFNGLATTACHSHADERPROC, glAttachShader) \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
    X(PFNGLUSEPROGRAMPROC, glUseProgram) \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
    X(PFNGLUNIFORM1IPROC, glUniform1i) \
    X(PFNGLUNIFORM3FPROC, glUniform3f) \
    X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv) \
    X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) \
    X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
    X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) \
    X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers)
#define DECLARE(type,name) static type name;
GL_API(DECLARE)
#undef DECLARE

int width=1280, height=800, triangles;
std::wstring title;
GLuint program, model, depthMap;
Vec halfSize;
const Vec sun=Vec{-.55f,1.f,.72f}.unit();
float lightPV[16];
bool lights[]={true,true,true}, showUI=true, fly=false;
struct Camera {
    float yaw=.56f, pitch=.32f, distance=5.58f;
    float panX=0, panY=0;
    Vec eye;
    Vec back() const { return {sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)}; }
    Vec right() const { return {cosf(yaw),0,-sinf(yaw)}; }
};
Camera orbit, walk;
bool keys[256]{};
int button=-1, lastX, lastY;

GLuint compile(GLenum type,const fs::path& file) {
    std::ifstream in(file);
    if (!in) throw std::runtime_error("Cannot open shader: "+file.u8string());
    std::ostringstream data;
    data<<in.rdbuf();
    auto source=data.str();
    const char* src=source.c_str();
    GLuint shader=glCreateShader(type);
    glShaderSource(shader,1,&src,nullptr); glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char msg[4096]={};
        glGetShaderInfoLog(shader,sizeof(msg),nullptr,msg);
        throw std::runtime_error(file.u8string()+"\n"+msg);
    }
    return shader;
}
void initShaders(const fs::path& assets) {
#define LOAD(type,name) name=reinterpret_cast<type>(reinterpret_cast<void(*)()>(glutGetProcAddress(#name))); \
    if (!name) throw std::runtime_error("Missing OpenGL function: " #name);
    GL_API(LOAD)
#undef LOAD
    program=glCreateProgram();
    for (auto shader : {compile(GL_VERTEX_SHADER,assets/"model.vert"),compile(GL_FRAGMENT_SHADER,assets/"model.frag")}) {
        glAttachShader(program,shader);
        glDeleteShader(shader);
    }
    glLinkProgram(program);
    GLint ok;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if (!ok) {
        char msg[4096]={};
        glGetProgramInfoLog(program,sizeof(msg),nullptr,msg);
        throw std::runtime_error(msg);
    }
}
void upload(const Mesh& mesh) {
    triangles=int(mesh.vertices.size()/3);
    halfSize=mesh.half;
    model=glGenLists(1);
    if (!model) throw std::runtime_error("OpenGL compatibility context required");
    glNewList(model,GL_COMPILE);
    glBegin(GL_TRIANGLES);
    for (const Vertex& v : mesh.vertices) {
        Vec c=v.mat.color, e=v.mat.emission;
        glColor3f(c.x,c.y,c.z);
        glTexCoord3f(e.x,e.y,e.z);
        glNormal3f(v.n.x,v.n.y,v.n.z);
        glVertex3f(v.p.x,v.p.y,v.p.z);
    }
    glEnd(); glEndList();
}

// The viewer moves the camera, not the mesh or the sun: one depth pass suffices.
void makeShadow() {
    const int size=2048;
    glGenTextures(1,&depthMap); glBindTexture(GL_TEXTURE_2D,depthMap);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_R_TO_TEXTURE);
    GLuint fbo;
    glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depthMap,0);
    glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Cannot create shadow framebuffer");
    glViewport(0,0,size,size);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(-2,2,-2,2,1,9);
    gluLookAt(sun.x*5,sun.y*5,sun.z*5,0,0,0,0,1,0);
    glGetFloatv(GL_PROJECTION_MATRIX,lightPV);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glEnable(GL_DEPTH_TEST); glClear(GL_DEPTH_BUFFER_BIT);
    glCallList(model);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glDeleteFramebuffers(1,&fbo);
}

float aspect() { return float(width)/height; }
Vec orbitEye() {
    // Increase the fitting distance for portrait windows.
    return orbit.back()*(orbit.distance*std::max(1.f,1.15f/aspect()));
}
Vec setView() {
    const Camera& c=fly?walk:orbit;
    Vec eye=fly?c.eye:orbitEye(), target=eye-c.back();
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    if (!fly) glTranslatef(c.panX,c.panY+.115f,0); // screen translation preserves the rotation pivot
    gluPerspective(fly?62:32,aspect(),.012,120);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(eye.x,eye.y,eye.z,target.x,target.y,target.z,0,1,0);
    return eye;
}
GLint loc(const char* s) { return glGetUniformLocation(program,s); }
void uniform(const char* s,Vec v) { glUniform3f(loc(s),v.x,v.y,v.z); }
void render() {
    glViewport(0,0,width,height);
    glClearColor(.105f,.145f,.192f,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    Vec eye=setView();
    glUseProgram(program);
    uniform("eye",eye); uniform("sun",sun); uniform("halfSize",halfSize);
    glUniform3f(loc("enabled"),lights[0],lights[1],lights[2]);
    glUniformMatrix4fv(loc("lightPV"),1,GL_FALSE,lightPV);
    glBindTexture(GL_TEXTURE_2D,depthMap);
    glUniform1i(loc("depthMap"),0);
    glUniform1i(loc("floorPass"),0);
    glCallList(model);
    if (eye.y>-halfSize.y) {
        glUniform1i(loc("floorPass"),1);
        float y=-halfSize.y-.001f;
        glBegin(GL_QUADS);
        glNormal3f(0,1,0);
        glVertex3f(-16,y,-16); glVertex3f(-16,y,16);
        glVertex3f(16,y,16); glVertex3f(16,y,-16);
        glEnd();
    }
    glUseProgram(0);
    if (showUI) hud::draw(width,height,title,triangles,fly,lights);
}
void display() { render(); glutSwapBuffers(); }
void reshape(int w,int h) { width=std::max(w,1); height=std::max(h,1); glutPostRedisplay(); }
void zoom(int direction) {
    if (fly) walk.eye=walk.eye-walk.back()*(.13f*direction);
    else orbit.distance=std::clamp(orbit.distance*powf(.90f,float(direction)),1.65f,24.f);
}
void mouse(int b,int state,int x,int y) {
    if (b==3 || b==4) { if (state==GLUT_DOWN) zoom(b==3?1:-1); }
    else { button=state==GLUT_DOWN?b:-1; lastX=x; lastY=y; }
    glutPostRedisplay();
}
void motion(int x,int y) {
    float dx=float(x-lastX),dy=float(y-lastY);
    lastX=x; lastY=y;
    if (button==GLUT_LEFT_BUTTON) {
        Camera& c=fly?walk:orbit;
        c.yaw-=dx*.006f;
        c.pitch=std::clamp(c.pitch+dy*.006f,-1.54f,1.54f);
    } else if (!fly && (button==GLUT_RIGHT_BUTTON || button==GLUT_MIDDLE_BUTTON)) {
        orbit.panX+=2*dx/width; orbit.panY-=2*dy/height;
    }
    glutPostRedisplay();
}
void release(unsigned char k,int,int) { keys[std::tolower(k)]=false; }
void key(unsigned char k,int,int) {
    k=static_cast<unsigned char>(std::tolower(k));
    keys[k]=true;
    switch (k) {
    case 27: glutLeaveMainLoop(); return;
    case '1': case '2': case '3': lights[k-'1']=!lights[k-'1']; break;
    case 'h': showUI=!showUI; break;
    case '\t':
        if (!fly) { walk=orbit; walk.eye=orbitEye(); }
        fly=!fly;
        break;
    case 'f':
        fly=true; walk.eye={-.38f,-.41f,2.34f}; walk.yaw=-.21f; walk.pitch=-.11f;
        break;
    case 'r':
        fly=false; orbit=Camera{}; showUI=true;
        lights[0]=lights[1]=lights[2]=true;
        std::fill_n(keys,256,false); button=-1;
        break;
    }
    glutPostRedisplay();
}
bool moveCamera(float dt) {
    if (!fly) return false;
    Vec delta=walk.back()*float(keys['s']-keys['w']) + walk.right()*float(keys['d']-keys['a'])
             + Vec{0,float(keys['e']-keys['q']),0};
    if (delta.length()==0) return false;
    walk.eye=walk.eye+delta.unit()*(1.45f*dt);
    return true;
}
void timer(int last) {
    int now=glutGet(GLUT_ELAPSED_TIME);
    if (moveCamera(std::clamp((now-last)*.001f,0.f,.05f))) glutPostRedisplay();
    glutTimerFunc(16,timer,now);
}
void initScene(const fs::path& assets,const fs::path& file) {
    initShaders(assets);
    title=file.stem()==L"Ramen"?L"拉面屋":file.stem().wstring();
    upload(loadObj(file));
    makeShadow();
}
int main(int argc,char** argv) {
    try {
        SetProcessDPIAware();
        wchar_t exe[MAX_PATH];
        if (GetModuleFileNameW(nullptr,exe,MAX_PATH)>=MAX_PATH) throw std::runtime_error("Path too long");
        fs::path assets=fs::path(exe).parent_path()/"assets";
        int count=0;
        wchar_t** args=CommandLineToArgvW(GetCommandLineW(),&count);
        fs::path file=count>1?fs::path(args[1]):assets/"Ramen.obj";
        LocalFree(args);
        glutInit(&argc,argv);
        glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE,GLUT_ACTION_GLUTMAINLOOP_RETURNS);
        glutSetOption(GLUT_MULTISAMPLE,4);
        glutInitDisplayMode(GLUT_RGBA|GLUT_DEPTH|GLUT_DOUBLE|GLUT_MULTISAMPLE);
        if (!glutGet(GLUT_DISPLAY_MODE_POSSIBLE)) glutInitDisplayMode(GLUT_RGBA|GLUT_DEPTH|GLUT_DOUBLE);
        glutInitWindowSize(std::min(width,GetSystemMetrics(SM_CXSCREEN)-60),
                           std::min(height,GetSystemMetrics(SM_CYSCREEN)-100));
        glutCreateWindow("OBJ Viewer  |  Homework 03");
        initScene(assets,file);
        glutDisplayFunc(display); glutReshapeFunc(reshape);
        glutIgnoreKeyRepeat(1); glutKeyboardFunc(key); glutKeyboardUpFunc(release);
        glutMouseFunc(mouse); glutMotionFunc(motion);
        glutTimerFunc(16,timer,glutGet(GLUT_ELAPSED_TIME));
        glutMainLoop();
        return 0;
    } catch (const std::exception& e) {
        MessageBoxW(nullptr,fs::u8path(e.what()).c_str(),L"OBJ Viewer",MB_ICONERROR);
        return 1;
    }
}
