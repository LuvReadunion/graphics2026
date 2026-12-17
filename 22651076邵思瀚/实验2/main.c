/* 日地月系统 | 22651076 邵思瀚
 * Maps: Solar System Scope (INOVE), https://www.solarsystemscope.com/textures/
 * CC BY 4.0 https://creativecommons.org/licenses/by/4.0/
 * Sun and Moon: resized to 1024x512 and converted to BMP.
 * Earth: Day Map RGB + Night Map red channel packed in one 32-bit BMP.
 */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS 1
#endif
#if defined(_WIN32) && !defined(_WIN32_WINNT)
#define _WIN32_WINNT 0x0501
#endif
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define PI 3.14159265f
#define RAD (PI/180.0f)
typedef struct { float x, y, z; } Vec;
static const float radius[] = {1.78f, 1.12f, .43f};
static const float orbit[] = {0, 6.6f, 2.28f};
static Vec center[3];
static int zoomTarget=-1;
static int width=1280, height=720, lightOn=1, textureOn=1, paused, selected=-1;
static int lastTime, pressed, dragging, downX, downY, lastX, lastY;
static float seconds, yaw, tilt=29, zoom=1, scale=1;
static GLuint program, sphere, stars, texture[3];
static GLint bodyId;

static float clamp(float v, float a, float b) { return v<a?a:(v>b?b:v); }
static Vec add(Vec a, Vec b, float k) {
    Vec p = {a.x+b.x*k, a.y+b.y*k, a.z+b.z*k};
    return p;
}

/* 优先从可执行文件旁读取资源，支持含中文的 Windows 路径。 */
static FILE *asset(const char *file) {
    char relative[128];
    FILE *fp = NULL;
    sprintf(relative, "assets/%s", file);
#ifdef _WIN32
    {
        wchar_t path[MAX_PATH], *leaf;
        DWORD len = GetModuleFileNameW(NULL, path, MAX_PATH);
        if (len && len<MAX_PATH && (leaf=wcsrchr(path,L'\\'))!=NULL) {
            ++leaf;
            if (MultiByteToWideChar(CP_ACP,0,relative,-1,leaf,MAX_PATH-(int)(leaf-path)))
                fp = _wfopen(path,L"rb");
        }
    }
#endif
    if (!fp) fp=fopen(relative,"rb");
    if (!fp) {
#ifdef _WIN32
        MessageBoxA(NULL,relative,"Missing resource - keep the assets folder next to Solar.exe",MB_ICONERROR);
#endif
        fprintf(stderr,"Cannot open %s\n",relative); exit(1);
    }
    return fp;
}

/* BMP 自底向上。地球的第 4 个分量存储夜景亮度，不作透明度使用。 */
static GLuint loadMap(const char *name) {
    FILE *f=asset(name);
    unsigned char header[54], *pixels;
    unsigned int offset, w, h, size, channels;
    GLuint id;
    if (fread(header,1,54,f)!=54 || memcmp(header,"BM",2) ||
        (header[28]!=24 && header[28]!=32) || header[29] || memcmp(header+30,"\0\0\0",4)) goto invalid;
    memcpy(&offset,header+10,4);
    memcpy(&w,header+18,4);
    memcpy(&h,header+22,4);
    if (!w || !h || w>8192 || h>8192 || fseek(f,offset,SEEK_SET)) goto invalid;
    channels=header[28]/8;
    size=((channels*w+3)&~3u)*h;
    pixels=(unsigned char*)malloc(size);
    if (!pixels || fread(pixels,1,size,f)!=size) goto invalid;
    fclose(f);
    glGenTextures(1,&id);
    glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    if (gluBuild2DMipmaps(GL_TEXTURE_2D,channels==4?GL_RGBA:GL_RGB,
                          w,h,channels==4?GL_BGRA:GL_BGR,GL_UNSIGNED_BYTE,pixels))
        goto invalid;
    free(pixels);
    return id;
invalid:
    fprintf(stderr,"Invalid bitmap: %s\n",name);
    exit(1);
}

static GLuint shader(GLenum stage, const char *name) {
    FILE *f=asset(name);
    char src[16384], log[2048];
    const char *ptr=src;
    GLint ok;
    GLuint id=glCreateShader(stage);
    size_t n=fread(src,1,sizeof(src)-1,f);
    src[n]=0; fclose(f);
    glShaderSource(id,1,&ptr,NULL);
    glCompileShader(id);
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        glGetShaderInfoLog(id,sizeof(log),NULL,log);
        fprintf(stderr,"%s: %s\n",name,log); exit(2);
    }
    return id;
}

static void initLight(void) {
    GLint ok;
    char log[2048];
    GLuint vs=shader(GL_VERTEX_SHADER,"lighting.vert");
    GLuint fs=shader(GL_FRAGMENT_SHADER,"lighting.frag");
    program=glCreateProgram();
    glAttachShader(program,vs); glAttachShader(program,fs);
    glLinkProgram(program);
    glDeleteShader(vs); glDeleteShader(fs);
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if (!ok) {
        glGetProgramInfoLog(program,sizeof(log),NULL,log);
        fprintf(stderr,"Link: %s\n",log); exit(2);
    }
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program,"surface"),0);
    glUniform1f(glGetUniformLocation(program,"sunRadius"),radius[0]);
    bodyId=glGetUniformLocation(program,"body");
    glUseProgram(0);
}

/* 沿经纬线构造单位球；接缝处位置相同，u 分别取 0 和 1。 */
static void makeSphere(void) {
    int i,j,k;
    sphere=glGenLists(1);
    glNewList(sphere,GL_COMPILE);
    for (j=0; j<80; ++j) {
        glBegin(GL_QUAD_STRIP);
        for (i=0; i<=160; ++i) {
            for (k=1; k>=0; --k) {
                float u=i/160.f, v=(j+k)/80.f;
                float a=(2*u-1)*PI, b=(v-.5f)*PI;
                float x=cosf(b)*sinf(a), y=sinf(b), z=cosf(b)*cosf(a);
                glTexCoord2f(u,v);
                glNormal3f(x,y,z);
                glVertex3f(x,y,z);
            }
        }
        glEnd();
    }
    glEndList();
}

/* 先算公转，再把两个轨道平面变换到观察空间。 */
static Vec offset(int i, float angle) {
    float a=(angle+yaw)*RAD, b=(tilt+(i==2?5.1f:0))*RAD;
    float x=orbit[i]*cosf(a), y=orbit[i]*sinf(a)*sinf(b);
    Vec p={.984808f*x-.173648f*y, .173648f*x+.984808f*y, orbit[i]*sinf(a)*cosf(b)};
    return p;
}

static void locate(void) {
    Vec earth=offset(1,-43+2.4f*seconds);
    Vec moon=offset(2,30+12*seconds);
    Vec zero={0,0,0}, focus;
    int i;
    /* 相机跟随日地系统的运动，给月球留出空间。 */
    focus=add(zero,earth,.54f);
    focus.y=earth.y*.47f;
    center[0]=add(zero,focus,-1);
    center[1]=add(center[0],earth,1);
    center[2]=add(center[1],moon,1);
    scale=width/13.5f < height/7.6f ? width/13.5f : height/7.6f;
    /* 初始倍率下保留上下边距，放大时优先跟随选中的天体。 */
    for (i=0; i<3; ++i) {
        float limit=height*.421f/(fabsf(center[i].y)+radius[i]);
        if (scale>limit) scale=limit;
    }
    if (zoomTarget>=0 && zoom>1) {
        Vec shift=center[zoomTarget];
        for(i=0;i<3;++i) center[i]=add(center[i],shift,1/zoom-1);
    }
    scale*=zoom;
}

static float random01(void) { return (float)rand()/RAND_MAX; }

static void makeStars(void) {
    int i,j;
    stars=glGenLists(1);
    srand(76);
    glNewList(stars,GL_COMPILE);
    for (j=0; j<3; ++j) {
        glPointSize(1.f+j*.65f);
        glBegin(GL_POINTS);
        for (i=0; i<(j==0?2000:(j==1?245:40)); ++i) {
            float x=random01(), y=random01(), b=random01();
            float k=.14f+.44f*b*b+.13f*j;
            glColor4f(.76f+.22f*b,.85f+.10f*b,1,k);
            glVertex2f(x,y);
        }
        glEnd();
    }
    glEndList();
}

static void drawSky(void) {
    float w=width/(2*scale), h=height/(2*scale);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(program);
    glUniform3f(glGetUniformLocation(program,"sun"),center[0].x,center[0].y,center[0].z);
    glUniform1i(glGetUniformLocation(program,"lighting"),lightOn);
    glUniform1i(glGetUniformLocation(program,"textured"),textureOn);
    glUniform1i(bodyId,-1);
    glBegin(GL_QUADS);
    glVertex2f(-w,-h); glVertex2f(w,-h); glVertex2f(w,h); glVertex2f(-w,h);
    glEnd();
    glUseProgram(0);
    glPushMatrix(); glTranslatef(-w,-h,0); glScalef(2*w,2*h,1);
    glEnable(GL_POINT_SMOOTH); glCallList(stars); glDisable(GL_POINT_SMOOTH);
    glPopMatrix();
    glEnable(GL_DEPTH_TEST);
}

static void drawBodies(void) {
    int i,j;
    float spin[3]={-seconds*1.5f,-44-seconds*7,-25-seconds*12};
    glUseProgram(program);
    for (i=0;i<3;++i) {
        glUniform1i(bodyId,i);
        glBindTexture(GL_TEXTURE_2D,texture[i]);
        glPushMatrix();
        glTranslatef(center[i].x,center[i].y,center[i].z);
        glScalef(radius[i],radius[i],radius[i]);
        glRotatef(10,0,0,1);
        glRotatef(-tilt-(i==2?5.1f:0),1,0,0);
        glRotatef(-yaw,0,1,0);
        glRotatef(i==1?23.4f:0,1,0,0);
        glRotatef(spin[i],0,1,0);
        glCallList(sphere);
        glPopMatrix();
    }
    glUseProgram(0);
    glDepthMask(GL_FALSE);
    glDepthRange(.98,1); /* 轨道作参考线，避免盖住球面纹理。 */
    for (i=1;i<=2;++i) {
        glColor4f(.59f,.74f,.92f,i==1?.27f:.34f);
        glBegin(GL_LINE_LOOP);
        for (j=0;j<360;++j) {
            Vec q=add(center[i-1],offset(i,(float)j),1);
            glVertex3f(q.x,q.y,q.z);
        }
        glEnd();
    }
    glDepthRange(0,1);
    glDepthMask(GL_TRUE);
}

/* Windows 用系统字体生成一次中文标签纹理，其他平台显示英文。 */
#ifndef _WIN32
static const char *english[]={"Sun","Earth","Moon","Sun   Earth   Moon",
    "Playing","Paused","Light on","Light off",
    "Click: select     Drag: orbit     Scroll: zoom     Space: pause     L: light     T: maps     R: reset",
    "Maps on","Maps off"};
static void makeLabels(void) {}
#else
#define LABEL_COUNT 11
static GLuint labels[LABEL_COUNT];
static int lengths[LABEL_COUNT];
static void makeLabels(void) {
    static const wchar_t *words[]={L"太阳  /  SUN",L"地球  /  EARTH",L"月球  /  MOON",
        L"日地月系统",L"运行中",L"已暂停",L"光照开启",L"光照关闭",
        L"单击  选择      拖动  旋转      滚轮  缩放      空格  暂停 / 继续      L  光照      T  纹理      R  复位",
        L"纹理开启",L"纹理关闭"};
    BITMAPINFO info={0};
    HDC dc=CreateCompatibleDC(NULL);
    HBITMAP bitmap, old;
    unsigned char *bits, *alpha;
    int i,j;
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=2048; info.bmiHeader.biHeight=-80;
    info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
    bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&bits,NULL,0);
    alpha=(unsigned char*)malloc(2048*80);
    if (!bitmap || !alpha) exit(3);
    old=(HBITMAP)SelectObject(dc,bitmap);
    SetTextColor(dc,RGB(255,255,255)); SetBkMode(dc,TRANSPARENT);
    glGenTextures(LABEL_COUNT,labels);
    for (i=0;i<LABEL_COUNT;++i) {
        int size=i==3?48:(i>=4?28:36);
        HFONT font=CreateFontW(-size,0,0,0,i<=3?600:400,0,0,0,DEFAULT_CHARSET,
            0,0,ANTIALIASED_QUALITY,0,L"Microsoft YaHei UI");
        HFONT prev=(HFONT)SelectObject(dc,font);
        SIZE s;
        int n=(int)wcslen(words[i]);
        GetTextExtentPoint32W(dc,words[i],n,&s);
        lengths[i]=(s.cx+1)/2;
        memset(bits,0,2048*80*4);
        TextOutW(dc,0,(80-s.cy)/2,words[i],n);
        GdiFlush();
        for (j=0;j<2048*80;++j) alpha[j]=bits[j*4];
        glBindTexture(GL_TEXTURE_2D,labels[i]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,2048,80,0,GL_ALPHA,GL_UNSIGNED_BYTE,alpha);
        SelectObject(dc,prev); DeleteObject(font);
    }
    free(alpha); SelectObject(dc,old); DeleteObject(bitmap); DeleteDC(dc);
}
#endif

static void textAt(int i, float x, float y, float align) {
#ifdef _WIN32
    float w=(float)lengths[i], u=w/1024.f;
    x=floorf(x-align*w); y=floorf(y);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,labels[i]);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0); glVertex2f(x,y-20);
    glTexCoord2f(u,0); glVertex2f(x+w,y-20);
    glTexCoord2f(u,1); glVertex2f(x+w,y+20);
    glTexCoord2f(0,1); glVertex2f(x,y+20);
    glEnd();
    glDisable(GL_TEXTURE_2D);
#else
    const unsigned char *s=(const unsigned char*)english[i];
    glRasterPos2f(x-align*glutBitmapLength(GLUT_BITMAP_HELVETICA_18,s),y+6);
    glutBitmapString(GLUT_BITMAP_HELVETICA_18,s);
#endif
}

static void circle(float x,float y,float r,int filled) {
    int i;
    glBegin(filled?GL_TRIANGLE_FAN:GL_LINE_LOOP);
    for(i=0;i<180;++i) glVertex2f(x+r*cosf(i*2*RAD),y+r*sinf(i*2*RAD));
    glEnd();
}

/* 标签优先放在球体下方，遇到另一个天体或窗口边缘时换位。 */
static int freeLabel(float x,float y) {
    int j;
    if (x<76 || x>width-76 || y<66 || y>height-53) return 0;
    for (j=0;j<3;++j) {
        float dx=fabsf(x-(width*.5f+center[j].x*scale))-72;
        float dy=fabsf(y-(height*.5f-center[j].y*scale))-16;
        float r=radius[j]*scale+3;
        if (dx<0) dx=0;
        if (dy<0) dy=0;
        if (dx*dx+dy*dy<r*r) return 0;
    }
    return 1;
}

static void overlay(void) {
    int i=selected;
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0,width,height,0,-1,1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    if (i>=0) {
        float x=width*.5f+center[i].x*scale, y=height*.5f-center[i].y*scale;
        float r=radius[i]*scale+7, labelY=y+r+24;

        glColor4f(1,.84f,.51f,.9f);
        circle(x,y,r,0);
        if (!freeLabel(x,labelY)) {
            if (freeLabel(x,y-r-24)) labelY=y-r-24;
            else if (freeLabel(x-r-82,y)) { x-=r+82; labelY=y; }
            else if (freeLabel(x+r+82,y)) { x+=r+82; labelY=y; }
            else if (labelY>height-53) labelY=y-r-24;
        }
        x=clamp(x,78.f,width-78.f);
        labelY=clamp(labelY,67.f,height-56.f);
        glColor4f(.01f,.02f,.04f,.82f);
        glRectf(x-72,labelY-16,x+72,labelY+16);
        glColor3f(1,.84f,.51f);
        textAt(i,x,labelY,.5f);
    }
    if(width>475 && height>240) {
        glColor3f(1,.72f,.32f);
        circle(43,44,5,1); circle(43,44,13,0); circle(54,37,3,1);
        glColor3f(.94f,.96f,1); textAt(3,72,43,0);
        glColor3f(1,.74f,.37f); circle(width-258.f,44,3,1);
        glColor3f(.77f,.82f,.9f);
        textAt(paused?5:4,width-247.f,44,0);
        textAt(lightOn?6:7,width-118.f,44,1);
        textAt(textureOn?9:10,width-32.f,44,1);
        if(width>760) textAt(8,width*.5f,height-32.f,.5f);
    }
}

static void display(void) {
    float w,h;
    locate();
    w=width/(2*scale); h=height/(2*scale);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(-w,w,-h,h,-25,25);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    drawSky();
    drawBodies();
    overlay();
    glutSwapBuffers();
}

/* 正交投影下点击射线与屏幕垂直，选择交点 z 最大的球。 */
static int pick(int x,int y) {
    float best=-25;
    int i,hit=-1;
    for(i=0;i<3;++i) {
        float dx=(x-width*.5f)/scale-center[i].x;
        float dy=(height*.5f-y)/scale-center[i].y;
        float d=radius[i]*radius[i]-dx*dx-dy*dy;
        if (d>=0 && center[i].z+sqrtf(d)>best) {
            best=center[i].z+sqrtf(d); hit=i;
        }
    }
    return hit;
}

static void mouse(int button,int state,int x,int y) {
    if(button!=GLUT_LEFT_BUTTON) return;
    if(state==GLUT_DOWN) {
        pressed=1; dragging=0;
        lastX=downX=x; lastY=downY=y;
    } else {
        if(pressed && !dragging) selected=pick(x,y);
        pressed=0;
    }
    glutPostRedisplay();
}

static void motion(int x,int y) {
    if(!pressed) return;
    if(!dragging && abs(x-downX)+abs(y-downY)<5) return;
    dragging=1;
    yaw+=(x-lastX)*.35f;
    tilt=clamp(tilt+(y-lastY)*.3f,-85,85);
    lastX=x; lastY=y; glutPostRedisplay();
}

static void wheel(int index,int direction,int x,int y) {
    if (selected>=0 && direction>0) zoomTarget=selected;
    zoom=clamp(zoom*(direction>0?1.1f:1/1.1f),.5f,2.8f);
    if (zoom<=1) zoomTarget=-1;
    glutPostRedisplay();
}

static void keyboard(unsigned char key,int x,int y) {
    switch(key) {
        case ' ': paused=!paused; break;
        case 'l': case 'L': lightOn=!lightOn; break;
        case 't': case 'T': textureOn=!textureOn; break;
        case 'r': case 'R':
            seconds=yaw=0; tilt=29; zoom=1; selected=zoomTarget=-1; lightOn=textureOn=1;
            lastTime=glutGet(GLUT_ELAPSED_TIME); break;
        case 27: glutLeaveMainLoop(); break;
    }
    glutPostRedisplay();
}

static void resize(int w,int h) {
    width=w>0?w:1; height=h>0?h:1;
    glViewport(0,0,width,height);
}

static void tick(int unused) {
    int now=glutGet(GLUT_ELAPSED_TIME);
    if(!paused) {
        seconds+=(now-lastTime)*.001f;
        glutPostRedisplay();
    }
    lastTime=now;
    glutTimerFunc(16,tick,0);
}

int main(int argc,char **argv) {
#ifdef _WIN32
    /* Only hide a private console created by a double-click. */
    DWORD processIds[2];
    if (GetConsoleProcessList(processIds,2)==1) ShowWindow(GetConsoleWindow(),SW_HIDE);
#endif
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH|GLUT_MULTISAMPLE);
    glutSetOption(GLUT_MULTISAMPLE,4);
    glutInitWindowSize(width,height);
    glutCreateWindow("Sun, Earth & Moon  |  OpenGL  -  22651076");
    if (glewInit()!=GLEW_OK || !GLEW_VERSION_2_1) {
#ifdef _WIN32
        MessageBoxW(NULL,L"需要支持 OpenGL 2.1 的显卡驱动。",L"日地月系统",MB_ICONERROR);
#endif
        fprintf(stderr,"OpenGL 2.1 or newer compatibility context required.\n");
        return 1;
    }
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    texture[0]=loadMap("sun.bmp");
    texture[1]=loadMap("earth.bmp");
    texture[2]=loadMap("moon.bmp");
    initLight(); makeSphere(); makeStars(); makeLabels();
    glutDisplayFunc(display); glutReshapeFunc(resize);
    glutIgnoreKeyRepeat(1);
    glutKeyboardFunc(keyboard); glutMouseFunc(mouse);
    glutMotionFunc(motion); glutMouseWheelFunc(wheel);
    lastTime=glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16,tick,0);
    glutMainLoop();
    return 0;
}
