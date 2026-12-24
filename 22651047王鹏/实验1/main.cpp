#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GLFW/glfw3.h>
#include <cstdio>
#include "diamond.hpp"

namespace {
int scene=2;
float pitch=22,yaw=-18,distance=4.6f;
bool dragging=false,autoRotate=true,wireframe=false;
double lastX=0,lastY=0;
const std::vector<diamond::Face> mesh=diamond::makeDiamond();
void title(GLFWwindow* window)
{
    glfwSetWindowTitle(window,scene==2
        ? "Crystal Diamond | Drag: Rotate | Scroll: Zoom | Space: Spin | R: Reset | W: Edges | 1/2: Scene"
        : "Color Triangle | 2: Diamond | Esc: Exit");
}
void onKey(GLFWwindow* window,int key,int,int action,int)
{
    if(action!=GLFW_PRESS)return;
    switch(key){
    case GLFW_KEY_ESCAPE:glfwSetWindowShouldClose(window,GLFW_TRUE);break;
    case GLFW_KEY_1:scene=1;dragging=false;title(window);break;
    case GLFW_KEY_2:scene=2;title(window);break;
    case GLFW_KEY_SPACE:autoRotate=!autoRotate;break;
    case GLFW_KEY_W:wireframe=!wireframe;break;
    case GLFW_KEY_R:
        pitch=22;yaw=-18;distance=4.6f;wireframe=false;autoRotate=false;dragging=false;break;
    default:break;
    }
}
void onMouse(GLFWwindow* window,int button,int action,int)
{
    if(button!=GLFW_MOUSE_BUTTON_LEFT)return;
    dragging=action==GLFW_PRESS && scene==2;
    if(dragging){autoRotate=false;glfwGetCursorPos(window,&lastX,&lastY);}
}
void onMove(GLFWwindow*,double x,double y)
{
    if(!dragging)return;
    yaw=std::fmod(yaw+static_cast<float>(x-lastX)*0.45f,360.0f);
    pitch=diamond::clamp(pitch+static_cast<float>(y-lastY)*0.45f,-85,85);
    lastX=x;lastY=y;
}
void onScroll(GLFWwindow*,double,double y)
{
    if(scene==2)distance=diamond::clamp(distance-static_cast<float>(y)*0.25f,3.0f,8.0f);
}
void background(float aspect)
{
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(-aspect,aspect,-1,1,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glBegin(GL_QUADS);
    glColor3f(0.018f,0.032f,0.060f);glVertex2f(-aspect,-1);glVertex2f(aspect,-1);
    glColor3f(0.065f,0.105f,0.16f);glVertex2f(aspect,1);glVertex2f(-aspect,1);
    glEnd();
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    // 背景柔光与下方椭圆光晕，为透明切面提供对比。
    for(int layer=0;layer<2;++layer){
        glBegin(GL_TRIANGLE_FAN);
        if(layer==0)glColor4f(0.14f,0.29f,0.43f,0.48f);else glColor4f(0.24f,0.57f,0.68f,0.18f);
        float y=layer==0?0.12f:-0.71f;
        glVertex2f(0,y);glColor4f(0.06f,0.16f,0.25f,0);
        for(int i=0;i<=96;++i){
            float a=2*diamond::pi*static_cast<float>(i)/96;
            glVertex2f(std::cos(a)*(layer==0?1.12f:0.54f),y+std::sin(a)*(layer==0?0.95f:0.075f));
        }
        glEnd();
    }
    glDisable(GL_BLEND);
}
void triangle(int width,int height)
{
    int side=std::min(width,height);
    glViewport((width-side)/2,(height-side)/2,side,side);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(-1,1,-1,1,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);
    glBegin(GL_TRIANGLES);
    glColor3f(1,0.25f,0.2f);glVertex2f(0,0.70f);
    glColor3f(0.2f,0.85f,0.4f);glVertex2f(-0.606218f,-0.35f);
    glColor3f(0.2f,0.45f,1);glVertex2f(0.606218f,-0.35f);
    glEnd();
}
void display(GLFWwindow* window)
{
    int width=0,height=0;glfwGetFramebufferSize(window,&width,&height);
    if(width<=0 || height<=0)return;
    float aspect=static_cast<float>(width)/static_cast<float>(height);
    glViewport(0,0,width,height);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    background(aspect);
    if(scene==1)triangle(width,height);
    else{
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        // 窄窗口扩大竖直视野，保持比例并避免横向裁切。
        double top=0.1*std::tan(19.0*diamond::pi/180)/std::min(1.0f,aspect);
        glFrustum(-top*aspect,top*aspect,-top,top,0.1,100);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        diamond::draw(mesh,pitch,yaw,distance,wireframe);
    }
    glfwSwapBuffers(window);
}
} // namespace
int main()
{
    glfwSetErrorCallback([](int code,const char* message){std::fprintf(stderr,"GLFW error %d: %s\n",code,message);});
    if(!glfwInit())return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,2);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
    glfwWindowHint(GLFW_DEPTH_BITS,24);glfwWindowHint(GLFW_SAMPLES,4);
    GLFWwindow* window=glfwCreateWindow(960,720,"Crystal Diamond",nullptr,nullptr);
    if(!window){glfwTerminate();return 1;}
    glfwMakeContextCurrent(window);glfwSwapInterval(1);
    glfwSetKeyCallback(window,onKey);glfwSetMouseButtonCallback(window,onMouse);
    glfwSetCursorPosCallback(window,onMove);glfwSetScrollCallback(window,onScroll);
    glfwSetWindowFocusCallback(window,[](GLFWwindow*,int focused){if(!focused)dragging=false;});
    title(window);glClearColor(0.02f,0.035f,0.06f,1);glEnable(GL_MULTISAMPLE);glShadeModel(GL_SMOOTH);
    std::printf("GLFW: %s\nOpenGL: %s\nRenderer: %s\nDiamond faces: %zu\n",glfwGetVersionString(),glGetString(GL_VERSION),glGetString(GL_RENDERER),mesh.size());
    std::puts("Drag: rotate | Scroll: zoom | Space: spin | R: reset | W: edges | 1: triangle | 2: diamond | Esc: exit");
    std::fflush(stdout);
    double lastTime=glfwGetTime();
    while(!glfwWindowShouldClose(window)){
        double now=glfwGetTime();float dt=static_cast<float>(std::min(now-lastTime,0.1));lastTime=now;
        if(scene==2 && autoRotate && !dragging)yaw=std::fmod(yaw+dt*12.0f,360.0f);
        display(window);
        if(scene==2 && autoRotate && !glfwGetWindowAttrib(window,GLFW_ICONIFIED))glfwWaitEventsTimeout(1.0/60.0);
        else glfwWaitEvents();
    }
    glfwDestroyWindow(window);glfwTerminate();return 0;
}
