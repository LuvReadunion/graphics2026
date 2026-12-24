#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GLFW/glfw3.h>
#include <GL/glu.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Image credits: NASA/Goddard Space Flight Center Scientific Visualization Studio.
   Earth (Blue Marble, Reto Stockli): https://svs.gsfc.nasa.gov/2915/
   Moon (LROC, Ernie Wright): https://svs.gsfc.nasa.gov/4720
   The supplied maps were converted to 24-bit BMP without changing their pixels. */
#define PI 3.14159265358979323846
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

typedef struct { double x, y, z, radius; const char *name; } Body;
static const Body bodies[] = {
    {-2.8, 0.0, 1.4, 1.25, "Sun"},
    { 0.5, 0.0, 0.2, 0.92, "Earth"},
    { 3.0, 0.0, 0.3, 0.43, "Moon"}
};
static GLuint textures[2], font;
static double view[16], projection[16];
static GLint viewport[4];
static float pitch = 14, yaw = -12, distance = 11, spin;
static int lighting = 1, textured = 1, playing = 1, selected = -1, dragging;
static double last_x, last_y, start_x, start_y, drag_distance;

/* Read the two uncompressed, 24-bit BMP images supplied with the program. */
static GLuint load_texture(const wchar_t *name)
{
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return 0;
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash || (size_t)(slash-path+1) + wcslen(name) >= MAX_PATH) return 0;
    wcscpy(slash+1, name);
    FILE *file = _wfopen(path, L"rb");
    if (!file) return 0;
    BITMAPFILEHEADER header;
    BITMAPINFOHEADER info;
    if (fread(&header, sizeof header, 1, file) != 1 ||
        fread(&info, sizeof info, 1, file) != 1 || header.bfType != 0x4d42 ||
        info.biSize != 40 || info.biPlanes != 1 || info.biBitCount != 24 ||
        info.biCompression != BI_RGB || info.biWidth <= 0 || info.biWidth > 8192 ||
        info.biHeight == 0 || info.biHeight < -4096 || info.biHeight > 4096) {
        fclose(file); return 0;
    }
    int w = info.biWidth, h = abs(info.biHeight), stride = (w*3+3)&~3;
    unsigned char *row = malloc((size_t)stride), *rgb = malloc((size_t)w*h*3);
    if (!row || !rgb || fseek(file, (long)header.bfOffBits, SEEK_SET) != 0) {
        free(row); free(rgb); fclose(file); return 0;
    }
    for (int y = 0; y < h; ++y) {
        if (fread(row, 1, (size_t)stride, file) != (size_t)stride) {
            free(row); free(rgb); fclose(file); return 0;
        }
        int dest_y = info.biHeight > 0 ? y : h-1-y;
        for (int x = 0; x < w; ++x) {
            size_t k = ((size_t)dest_y*w+x)*3;
            rgb[k] = row[x*3+2]; rgb[k+1] = row[x*3+1]; rgb[k+2] = row[x*3];
        }
    }
    fclose(file); free(row);
    GLuint texture;
    glGenTextures(1, &texture); glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    free(rgb);
    return texture;
}

/* Latitude-longitude mesh: outward unit normal also gives the sphere position. */
static void sphere(double radius, int sun)
{
    const int slices = 96, stacks = 48;
    for (int j = 0; j < stacks; ++j) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= slices; ++i) {
            double u = (double)i/slices, longitude = 2*PI*u;
            for (int k = 0; k < 2; ++k) {
                double v = (double)(j+k)/stacks, latitude = PI*(v-0.5);
                double x = cos(latitude)*cos(longitude), y = sin(latitude);
                double z = cos(latitude)*sin(longitude);
                if (sun) {
                    double grain=0.5+0.5*sin(18*x+5*sin(13*y))*sin(21*y+7*z);
                    glColor3d(0.92+0.08*z,0.30+0.22*grain,0.025);
                }
                glNormal3d(x,y,z); glTexCoord2d(u,v); glVertex3d(radius*x,radius*y,radius*z);
            }
        }
        glEnd();
    }
}

static void make_font(void)
{
    HDC dc = wglGetCurrentDC();
    HFONT f = CreateFontA(-17,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,
                          OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,
                          DEFAULT_PITCH,"Segoe UI");
    HGDIOBJ previous = SelectObject(dc,f);
    font = glGenLists(96);
    if (!wglUseFontBitmapsA(dc,32,96,font)) { glDeleteLists(font,96); font=0; }
    SelectObject(dc,previous); DeleteObject(f);
}

static void text(float x, float y, const char *value)
{
    if (!font) return;
    glRasterPos2f(x,y); glListBase(font-32);
    glCallLists((GLsizei)strlen(value),GL_UNSIGNED_BYTE,value);
}

static void overlay(int w, int h)
{
    char line[160];
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(0,w,0,h,-1,1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glColor3f(0.9f,0.94f,1.0f);
    text(22,(float)h-32,"SUN - EARTH - MOON");
    snprintf(line,sizeof line,"Sun light: %s    Texture: %s    Rotation: %s",
             lighting?"ON":"OFF",textured?"ON":"OFF",playing?"ON":"PAUSED");
    text(22,(float)h-57,line);
    glColor3f(1.0f,0.78f,0.38f);
    snprintf(line,sizeof line,"Selected: %s",selected<0?"click a sphere":bodies[selected].name);
    text(22,(float)h-82,line);
    glColor3f(0.65f,0.72f,0.82f);
    text(22,23,"Drag: view   Scroll: zoom   Space: pause   L: light   T: texture   R: reset   Esc: exit");
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
}

static void draw(GLFWwindow *window)
{
    int w,h; glfwGetFramebufferSize(window,&w,&h); if (w<=0 || h<=0) return;
    glViewport(0,0,w,h); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(42.0,(double)w/h,0.1,80.0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glTranslatef(0,0,-distance); glRotatef(pitch,1,0,0); glRotatef(yaw,0,1,0);
    glGetDoublev(GL_MODELVIEW_MATRIX,view); glGetDoublev(GL_PROJECTION_MATRIX,projection);
    glGetIntegerv(GL_VIEWPORT,viewport);

    /* Set the positional light in scene space, before any planet transforms. */
    const GLfloat light_position[] = {-2.8f,0,1.4f,1};
    glLightfv(GL_LIGHT0,GL_POSITION,light_position);
    if (lighting) glEnable(GL_LIGHT0); else glDisable(GL_LIGHT0);
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glColor3f(0.13f,0.20f,0.29f);
    glBegin(GL_LINES);
    for (int i=-7;i<=7;++i) {
        glVertex3f((float)i,-1.4f,-5); glVertex3f((float)i,-1.4f,5);
    }
    for (int i=-5;i<=5;++i) {
        glVertex3f(-7,-1.4f,(float)i); glVertex3f(7,-1.4f,(float)i);
    }
    glEnd();

    for (int i=0;i<3;++i) {
        glPushMatrix(); glTranslated(bodies[i].x,bodies[i].y,bodies[i].z);
        if (i==0) {
            /* The Sun stays luminous even when the light is switched off. */
            glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glColor3f(1.0f,0.46f,0.055f);
        } else {
            glEnable(GL_LIGHTING); glColor3f(1,1,1);
            if (textured) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,textures[i-1]); }
            else glDisable(GL_TEXTURE_2D);
            glRotatef(i==1?23.4f:6.7f,0,0,1);
            glRotatef((i==1?spin:spin*0.25f)+90,0,1,0);
        }
        sphere(bodies[i].radius,i==0); glPopMatrix();
    }
    overlay(w,h); glfwSwapBuffers(window);
}

/* Unproject the cursor and intersect its ray with each sphere; choose the nearest. */
static void pick(GLFWwindow *window, double x, double y)
{
    int w,h; glfwGetWindowSize(window,&w,&h); if (w<=0 || h<=0 || viewport[2]<=0) return;
    double a[3],b[3],d[3],length=0,nearest=1e30;
    double px=x*viewport[2]/w, py=viewport[3]-y*viewport[3]/h;
    if (!gluUnProject(px,py,0,view,projection,viewport,&a[0],&a[1],&a[2]) ||
        !gluUnProject(px,py,1,view,projection,viewport,&b[0],&b[1],&b[2])) return;
    for (int k=0;k<3;++k) { d[k]=b[k]-a[k]; length+=d[k]*d[k]; }
    length=sqrt(length); if (length<1e-9) return;
    for (int k=0;k<3;++k) d[k]/=length;
    selected=-1;
    for (int i=0;i<3;++i) {
        double q[]={a[0]-bodies[i].x,a[1]-bodies[i].y,a[2]-bodies[i].z};
        double dot=q[0]*d[0]+q[1]*d[1]+q[2]*d[2];
        double disc=dot*dot-(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]-bodies[i].radius*bodies[i].radius);
        if (disc<0) continue;
        double t=-dot-sqrt(disc);
        if (t<0) t=-dot+sqrt(disc);
        if (t>=0 && t<nearest) { nearest=t; selected=i; }
    }
    char title[100];
    snprintf(title,sizeof title,"Lab 2 - Sun, Earth and Moon | Selected: %s",
             selected<0?"None":bodies[selected].name);
    glfwSetWindowTitle(window,title);
}

static void mouse_button(GLFWwindow *w,int button,int action,int mods)
{
    (void)mods; if (button!=GLFW_MOUSE_BUTTON_LEFT) return;
    /* Use event coordinates: glfwGetCursorPos can already contain a later move
       when several input events arrive during the same frame. */
    double x=last_x,y=last_y;
    if (action==GLFW_PRESS) {
        dragging=1; last_x=start_x=x; last_y=start_y=y; drag_distance=0;
    } else {
        if (dragging && drag_distance<5) pick(w,x,y);
        dragging=0;
    }
}

static void motion(GLFWwindow *w,double x,double y)
{
    (void)w;
    if (!dragging) { last_x=x; last_y=y; return; }
    drag_distance=fmax(drag_distance,hypot(x-start_x,y-start_y));
    if (drag_distance>=5) {
        yaw+=(float)(x-last_x)*0.35f; pitch+=(float)(y-last_y)*0.35f;
        if (pitch>80) pitch=80;
        if (pitch<-80) pitch=-80;
        yaw=fmodf(yaw,360);
    }
    last_x=x; last_y=y;
}

static void scroll(GLFWwindow *w,double dx,double dy)
{
    (void)w; (void)dx;
    distance-=(float)dy*0.6f; if (distance<8) distance=8; if (distance>22) distance=22;
}

static void focus(GLFWwindow *w,int focused) { (void)w; if (!focused) dragging=0; }
static void key(GLFWwindow *w,int code,int scan,int action,int mods)
{
    (void)scan; (void)mods; if (action!=GLFW_PRESS) return;
    if (code==GLFW_KEY_SPACE) playing=!playing;
    if (code==GLFW_KEY_L) lighting=!lighting;
    if (code==GLFW_KEY_T) textured=!textured;
    if (code==GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w,1);
    if (code==GLFW_KEY_R) {
        pitch=14; yaw=-12; distance=11; spin=0;
        lighting=textured=playing=1; selected=-1; dragging=0;
        glfwSetWindowTitle(w,"Lab 2 - Sun, Earth and Moon");
    }
}

int main(void)
{
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,2); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
    glfwWindowHint(GLFW_DEPTH_BITS,24); glfwWindowHint(GLFW_SAMPLES,4);
    GLFWwindow *window=glfwCreateWindow(1000,650,"Lab 2 - Sun, Earth and Moon",NULL,NULL);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window); glfwSwapInterval(1);
    textures[0]=load_texture(L"earth.bmp"); textures[1]=load_texture(L"moon.bmp");
    if (!textures[0] || !textures[1]) {
        MessageBoxA(NULL,"Place earth.bmp and moon.bmp beside solar.exe.\nUse the supplied 24-bit BMP files.","Texture loading failed",MB_OK|MB_ICONERROR);
        glDeleteTextures(2,textures); glfwDestroyWindow(window); glfwTerminate(); return 1;
    }
    make_font(); glClearColor(0.018f,0.027f,0.045f,1);
    glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE); glEnable(GL_MULTISAMPLE);
    glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    const GLfloat ambient[]={0.22f,0.22f,0.22f,1}, diffuse[]={1.2f,1.17f,1.10f,1};
    const GLfloat zero[]={0,0,0,1}, specular[]={0.12f,0.12f,0.12f,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);
    glLightfv(GL_LIGHT0,GL_AMBIENT,zero); glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);
    glLightfv(GL_LIGHT0,GL_SPECULAR,specular);
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,specular);
    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,20);
    glfwSetMouseButtonCallback(window,mouse_button); glfwSetCursorPosCallback(window,motion);
    glfwSetScrollCallback(window,scroll); glfwSetKeyCallback(window,key); glfwSetWindowFocusCallback(window,focus);
    glfwGetCursorPos(window,&last_x,&last_y);
    double previous=glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        double now=glfwGetTime(),dt=fmin(now-previous,0.05); previous=now;
        if (playing) spin=fmodf(spin+(float)dt*12,360);
        draw(window); glfwPollEvents();
        if (glfwGetWindowAttrib(window,GLFW_ICONIFIED)) glfwWaitEventsTimeout(0.1);
    }
    glDeleteTextures(2,textures); if (font) glDeleteLists(font,96);
    glfwDestroyWindow(window); glfwTerminate(); return 0;
}
