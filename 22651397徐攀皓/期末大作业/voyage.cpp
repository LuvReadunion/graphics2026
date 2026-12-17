// 海上小帆船  C++17 / GLFW / OpenGL
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <GLFW/glfw3.h>
#include <GL/glu.h>
#include <algorithm>
#include <cmath>

extern "C" {
__declspec(dllexport) DWORD NvOptimusEnablement=1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance=1;
}
GLFWwindow *win;
int W=1200,H=760;
const double pi=3.141592653589793;
struct State {
    double x=0,z=0,yaw=0,t=0;
    double azimuth=1.04,elevation=.25,distance=9.5;
    bool paused=false;
} boat;

double wave(double x,double z){
    return .13*sin(.86*x+.55*z+1.65*boat.t)+.075*cos(1.32*z-.4*x-1.2*boat.t);
}
void update(double dt,int forward,int turn){
    if(boat.paused)return;
    boat.t+=dt;
    boat.yaw+=turn*dt*1.4;
    boat.x+=forward*3*dt*sin(boat.yaw);
    boat.z-=forward*3*dt*cos(boat.yaw);
}
void color(unsigned c){glColor3ub((c>>16)&255,(c>>8)&255,c&255);}
void drawSea(){
    // 以小船附近的整数坐标为网格中心，航行时波形保持连续。
    int cx=int(floor(boat.x)),cz=int(floor(boat.z));
    for(int j=-64;j<64;j++){
        glBegin(GL_TRIANGLE_STRIP);
        for(int i=-64;i<=64;i++)for(int k=0;k<2;k++){
            double x=cx+i*.65,z=cz+(j+k)*.65,h=wave(x,z);
            double light=.47+1.65*h+.12*sin(x*.4+z*.32);
            glColor3d(.06+.12*light,.46+.31*light,.63+.2*light);
            glVertex3d(x,h,z);
        }
        glEnd();
    }
    // 在波峰附近画短小的反光。
    glBegin(GL_TRIANGLES);
    for(int i=cx-20;i<=cx+20;i++)for(int j=cz-20;j<=cz+20;j++){
        double x=i+.43*sin(i*17.+j*23.),z=j+.43*cos(i*7.-j*31.);
        double h=wave(x,z);
        if(h<.115)continue;
        double r=(h-.115)*4;
        color(0x99e9e1);
        glVertex3d(x-r,h+.025,z);glVertex3d(x+r,h+.025,z);glVertex3d(x,h+.03,z+.07);
    }
    glEnd();
}
// 同一圈轮廓按高度缩放，拼出船底、船舷和甲板。
void hull(double y1,double y2,double s1,double s2,unsigned paint){
    const double edge[][2]={{0,-2.62},{.77,-1.36},{.91,.65},{.70,1.97},
                            {-.70,1.97},{-.91,.65},{-.77,-1.36}};
    glBegin(GL_QUADS);
    for(int i=0;i<7;i++){
        int j=(i+1)%7;
        color(paint);glVertex3d(edge[i][0]*s1,y1,edge[i][1]*s1);
        glVertex3d(edge[j][0]*s1,y1,edge[j][1]*s1);
        glVertex3d(edge[j][0]*s2,y2,edge[j][1]*s2);
        glVertex3d(edge[i][0]*s2,y2,edge[i][1]*s2);
    }
    glEnd();
    glBegin(GL_POLYGON);color(paint);
    for(auto &p:edge)glVertex3d(p[0]*s2,y2,p[1]*s2);
    glEnd();
}
void drawBoat(){
    double dx=sin(boat.yaw),dz=-cos(boat.yaw);
    double nose=wave(boat.x+dx,boat.z+dz),tail=wave(boat.x-dx,boat.z-dz);
    glPushMatrix();
    glTranslated(boat.x,wave(boat.x,boat.z),boat.z);
    glRotated(-boat.yaw*180/pi,0,1,0);
    glRotated(atan((nose-tail)/2)*180/pi,1,0,0);
    glRotated(3.5*sin(boat.t*1.6),0,0,1);
    hull(-.49,.28,.64,.96,0x173957);
    hull(.28,.4,.96,.99,0xfff1d2);
    hull(.4,.63,.99,1.04,0xd74c2d);
    hull(.63,.69,1.04,1.04,0xffe7bd);
    hull(.69,.71,.95,.95,0xc88a52);
    glBegin(GL_LINES);color(0x895136);
    for(int i=-5;i<=5;i++){
        double w=.79-.20*std::abs(i)/5.;
        glVertex3d(-w,.715,i*.32);glVertex3d(w,.715,i*.32);
    }
    glEnd();
    // 桅杆、两片三角帆和随风摆动的小旗。
    glBegin(GL_QUAD_STRIP);
    for(int i=0;i<=10;i++){
        double a=i*pi/5;
        color(i<5?0x945333:0x643c29);
        glVertex3d(.055*cos(a),.71,.055*sin(a));
        glVertex3d(.055*cos(a),4.29,.055*sin(a));
    }
    glEnd();
    glBegin(GL_TRIANGLES);
    color(0xfff2d3);glVertex3d(0,3.96,.09);glVertex3d(.48,1.06,1.92);glVertex3d(0,1.06,.09);
    color(0xffad43);glVertex3d(0,3.66,-.09);glVertex3d(-.19,1.02,-2.2);glVertex3d(0,1.02,-.09);
    color(0xe63c27);glVertex3d(0,4.29,0);glVertex3d(0,4.00,0);
    glVertex3d(.16*sin(boat.t*5),4.14+.054*cos(boat.t*4),.73);
    glEnd();
    glPopMatrix();
}
void render(){
    glfwGetFramebufferSize(win,&W,&H);
    if(W<=0||H<=0)return;
    glViewport(0,0,W,H);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    gluPerspective(46,double(W)/H,.1,90);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    double r=boat.distance*cos(boat.elevation);
    gluLookAt(boat.x+r*sin(boat.azimuth),1.74+boat.distance*sin(boat.elevation),
              boat.z+r*cos(boat.azimuth),boat.x,1.74,boat.z,0,1,0);
    drawSea();drawBoat();
}
void onKey(GLFWwindow*,int key,int,int action,int){
    if(action!=GLFW_PRESS)return;
    if(key==GLFW_KEY_ESCAPE)glfwSetWindowShouldClose(win,1);
    if(key==GLFW_KEY_SPACE)boat.paused=!boat.paused;
    if(key==GLFW_KEY_R)boat=State{};
}
void drag(GLFWwindow *w,double x,double y){
    static double lastX=0,lastY=0;
    if(glfwGetMouseButton(w,GLFW_MOUSE_BUTTON_LEFT)){
        boat.azimuth-=(x-lastX)*.008;
        boat.elevation=std::clamp(boat.elevation+(y-lastY)*.006,.05,1.32);
    }
    lastX=x;lastY=y;
}
bool setup(){
    if(!glfwInit())return false;
    glfwWindowHint(GLFW_SAMPLES,4);
    win=glfwCreateWindow(W,H,"Sailboat",nullptr,nullptr);
    if(!win){glfwTerminate();return false;}
    glfwMakeContextCurrent(win);glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);
    float sky[]={.70f,.87f,.96f,1};
    glClearColor(sky[0],sky[1],sky[2],1);
    glEnable(GL_FOG);glFogfv(GL_FOG_COLOR,sky);glFogi(GL_FOG_MODE,GL_LINEAR);
    glFogf(GL_FOG_START,14);glFogf(GL_FOG_END,34);
    glfwSetKeyCallback(win,onKey);glfwSetCursorPosCallback(win,drag);
    glfwSetScrollCallback(win,[](GLFWwindow*,double,double dy){
        boat.distance=std::clamp(boat.distance-dy*.65,6.,16.);
    });
    double x,y;glfwGetCursorPos(win,&x,&y);drag(win,x,y);
    return true;
}
int main(){
    if(!setup())return 1;
    double last=glfwGetTime();
    while(!glfwWindowShouldClose(win)){
        glfwPollEvents();
        double now=glfwGetTime();
        int forward=glfwGetKey(win,GLFW_KEY_UP)-glfwGetKey(win,GLFW_KEY_DOWN);
        int turn=glfwGetKey(win,GLFW_KEY_RIGHT)-glfwGetKey(win,GLFW_KEY_LEFT);
        update(std::min(.05,now-last),forward,turn);last=now;
        render();glfwSwapBuffers(win);
    }
    glfwTerminate();
    return 0;
}
