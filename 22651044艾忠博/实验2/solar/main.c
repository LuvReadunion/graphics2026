#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <CoreText/CoreText.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <mach-o/dyld.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.141592653589793
typedef struct { double x,y,z; } Vec;
typedef struct {
    const char *name, *file;
    double radius;
    Vec center, eye;
    GLuint texture;
} Body;
static Body bodies[] = {
    {"太阳  Sun", "textures/sun.jpg", 1.15, {0}, {0}, 0},
    {"地球  Earth", "textures/earth_daymap.jpg", .59, {0}, {0}, 0},
    {"月球  Moon", "textures/moon.jpg", .25, {0}, {0}, 0}
};
static int width=1080, height=640, selected=-1, lastTime;
static double yaw, pitch=29, elapsed, scale, zoom=1;
static bool paused, lighting=true, textured=true, dragging, moved;
static int startX, startY;
static double startYaw, startPitch;
static GLuint program, sphere, stars;
static bool cities=true, focus;
static double offsetX, offsetY;
static char directory[PATH_MAX];

static void fail(const char *message)
{
    fprintf(stderr, "Cannot load %s\n", message);
    exit(EXIT_FAILURE);
}

static const char *asset(const char *name)
{
    static char path[PATH_MAX];
    if (snprintf(path,sizeof path,"%s%s",directory,name) >= (int)sizeof path)
        fail(name);
    return path;
}

static GLuint shader(GLenum type, const char *file)
{
    FILE *fp=fopen(asset(file),"rb");
    if (!fp) fail(file);
    char source[16384];
    size_t len=fread(source,1,sizeof source-1,fp);
    if (!feof(fp)) fail(file);
    fclose(fp);
    source[len]=0;
    const char *code=source;
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&code,NULL);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(id,sizeof log,NULL,log);
        fprintf(stderr,"%s\n",log);
        fail(file);
    }
    return id;
}

static GLuint loadTexture(const char *file)
{
    const char *path=asset(file);
    CFURLRef url=CFURLCreateFromFileSystemRepresentation(NULL,(const UInt8 *)path,strlen(path),false);
    CGImageSourceRef src=CGImageSourceCreateWithURL(url,NULL);
    CFRelease(url);
    if (!src) fail(file);
    CGImageRef image=CGImageSourceCreateImageAtIndex(src,0,NULL);
    CFRelease(src);
    if (!image) fail(file);
    size_t w=CGImageGetWidth(image), h=CGImageGetHeight(image);
    CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(NULL,w,h,8,4*w,rgb,kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(rgb);
    if (!ctx) fail(file);
    CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);
    CGImageRelease(image);
    GLuint id;
    glGenTextures(1,&id);
    glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    gluBuild2DMipmaps(GL_TEXTURE_2D,GL_RGBA,(int)w,(int)h,GL_RGBA,GL_UNSIGNED_BYTE,CGBitmapContextGetData(ctx));
    CGContextRelease(ctx);
    return id;
}

// Rasterize bilingual labels once. Core Graphics stores rows top to bottom.
enum { LABEL_W=112, LABEL_H=28 };
static unsigned char labels[3][LABEL_W*LABEL_H*4];

static void makeLabel(int i)
{
    CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(labels[i],LABEL_W,LABEL_H,8,LABEL_W*4,
                                           rgb,kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(rgb);
    if (!ctx) fail("label bitmap");
    CGContextSetRGBFillColor(ctx,.035,.065,.11,.88);
    CGContextFillRect(ctx,CGRectMake(0,0,LABEL_W,LABEL_H));
    CTFontRef font=CTFontCreateWithName(CFSTR("PingFangSC-Medium"),16,NULL);
    CGColorRef color=CGColorCreateGenericRGB(1,.87,.55,1);
    const void *keys[]={kCTFontAttributeName,kCTForegroundColorAttributeName};
    const void *values[]={font,color};
    CFDictionaryRef attrs=CFDictionaryCreate(NULL,keys,values,2,
                            &kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
    CFStringRef name=CFStringCreateWithCString(NULL,bodies[i].name,kCFStringEncodingUTF8);
    CFAttributedStringRef str=CFAttributedStringCreate(NULL,name,attrs);
    CTLineRef line=CTLineCreateWithAttributedString(str);
    double length=CTLineGetTypographicBounds(line,NULL,NULL,NULL);
    CGContextSetTextPosition(ctx,(LABEL_W-length)/2,8);
    CTLineDraw(line,ctx);
    CFRelease(line);
    CFRelease(str);
    CFRelease(name);
    CFRelease(attrs);
    CGColorRelease(color);
    CFRelease(font);
    CGContextRelease(ctx);
}

static void init(void)
{
    char exe[PATH_MAX];
    uint32_t size=sizeof exe;
    if (_NSGetExecutablePath(exe,&size) || !realpath(exe,directory)) fail("executable path");
    strrchr(directory,'/')[1]=0;
    program=glCreateProgram();
    glAttachShader(program,shader(GL_VERTEX_SHADER,"body.vert"));
    glAttachShader(program,shader(GL_FRAGMENT_SHADER,"body.frag"));
    glLinkProgram(program);
    GLint ok;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if (!ok) fail("shader program");
    for (int i=0;i<3;i++) {
        bodies[i].texture=loadTexture(bodies[i].file);
        makeLabel(i);
    }
    glActiveTexture(GL_TEXTURE1);
    loadTexture("textures/earth_nightmap.jpg");
    glActiveTexture(GL_TEXTURE0);
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program,"surface"),0);
    glUniform1i(glGetUniformLocation(program,"nightMap"),1);
    glUseProgram(0);

    // JPEG row zero is the north pole. Duplicate the longitude seam at u=1.
    sphere=glGenLists(1);
    glNewList(sphere,GL_COMPILE);
    for (int j=0;j<80;j++) {
        glBegin(GL_QUAD_STRIP);
        for (int i=0;i<=160;i++) {
            double u=i/160.0, lon=(u-.5)*2*PI;
            for (int k=0;k<2;k++) {
                double v=(j+k)/80.0, lat=(.5-v)*PI;
                double x=sin(lon)*cos(lat), y=sin(lat), z=cos(lon)*cos(lat);
                glTexCoord2d(u,v);
                glNormal3d(x,y,z);
                glVertex3d(x,y,z);
            }
        }
        glEnd();
    }
    glEndList();
    stars=glGenLists(1);
    glNewList(stars,GL_COMPILE);
    glBegin(GL_POINTS);
    for (int i=0;i<4200;i++) {
        double b=.15+.75*(rand()%100)/100.;
        glColor3d(.78*b,.88*b,b);
        double x=rand()%20001/1000.-10;
        glVertex2d(x,rand()%20001/1000.-10);
    }
    glEnd();
    glEndList();
    glClearColor(.018,.032,.073,1);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
}

static Vec orbit(Vec parent, double radius, double angle)
{
    return (Vec){parent.x+radius*cos(angle),parent.y,parent.z-radius*sin(angle)};
}

static void ring(Vec center, double radius)
{
    glColor4f(.48,.66,.87,.32);
    glBegin(GL_LINE_LOOP);
    for (int i=0;i<360;i++) {
        Vec p=orbit(center,radius,i*PI/180);
        glVertex3d(p.x,p.y,p.z);
    }
    glEnd();
}

static void background(void)
{
    glDisable(GL_DEPTH_TEST);
    glCallList(stars);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i=0;i<=160;i++) {
        double x=cos(i*PI/80), y=sin(i*PI/80);
        for (int j=0;j<2;j++) {
            double r=bodies[0].radius+j*1.15;
            glColor4f(1,.39,.045,j?0:.34);
            glVertex2d(r*x,r*y);
        }
    }
    glEnd();
    glEnable(GL_DEPTH_TEST);
}

static void label(void)
{
    Body b=bodies[selected];
    glLoadIdentity();
    // Keep a constant gap in pixels. Closer bodies occlude the outline.
    glColor3f(1,.82,.38);
    glBegin(GL_QUAD_STRIP);
    for (int i=0;i<=180;i++) {
        double angle=i*PI/90;
        for (int k=0;k<2;k++) {
            double r=b.radius+(4+2*k)/scale;
            glVertex3d(b.eye.x+r*cos(angle),b.eye.y+r*sin(angle),b.eye.z);
        }
    }
    glEnd();
    double x=width*.5+(b.eye.x-offsetX)*scale;
    double y=height*.5+(b.eye.y-offsetY)*scale;
    double r=b.radius*scale;
    if (x < -r || x > width+r || y < -r || y > height+r) return;
    double top=y+r+12+LABEL_H;
    if (top>height-2) top=y-r-12;
    glDisable(GL_DEPTH_TEST);
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glWindowPos2d(fmax(0,fmin(width-LABEL_W,x-LABEL_W*.5)),
                  fmax(LABEL_H,fmin(height,top)));
    glPixelZoom(1,-1);
    glDrawPixels(LABEL_W,LABEL_H,GL_RGBA,GL_UNSIGNED_BYTE,labels[selected]);
    glPixelZoom(1,1);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
}

static void draw(void)
{
    bodies[1].center=orbit(bodies[0].center,4.2,elapsed*2*PI/40);
    bodies[2].center=orbit(bodies[1].center,1.42,elapsed*2*PI/8+.75);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotated(pitch,1,0,0);
    glRotated(yaw,0,1,0);
    for (int i=0;i<3;i++) {
        Vec c=bodies[i].center;
        glPushMatrix();
        glTranslated(c.x,c.y,c.z);
        GLdouble m[16];
        glGetDoublev(GL_MODELVIEW_MATRIX,m);
        bodies[i].eye=(Vec){m[12],m[13],m[14]};
        glPopMatrix();
    }

    // Move the projection window only, keeping lighting in eye coordinates.
    scale=fmin(width/12.8,height/7.6)*zoom;
    offsetX=offsetY=0;
    if (focus && selected>=0) {
        offsetX=bodies[selected].eye.x;
        offsetY=bodies[selected].eye.y;
        scale=.30*fmin(width,height)*zoom/bodies[selected].radius;
    }
    double w=width/(2*scale), h=height/(2*scale);
    glViewport(0,0,width,height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(offsetX-w,offsetX+w,offsetY-h,offsetY+h,-20,20);
    glMatrixMode(GL_MODELVIEW);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glPushMatrix();
    glLoadIdentity();
    background();
    glPopMatrix();
    // Orbit guides stay behind the opaque spheres, even when viewed edge-on.
    glDepthMask(GL_FALSE);
    ring(bodies[0].center,4.2);
    ring(bodies[1].center,1.42);
    glDepthMask(GL_TRUE);
    glUseProgram(program);
    glUniform3f(glGetUniformLocation(program,"sun"),0,0,0);
    glUniform1i(glGetUniformLocation(program,"lighting"),lighting);
    glUniform1i(glGetUniformLocation(program,"textured"),textured);
    glUniform1i(glGetUniformLocation(program,"cities"),cities);
    const double spin[]={6*elapsed,36*elapsed-32,45*elapsed-47};
    for (int i=0;i<3;i++) {
        Body *b=&bodies[i];
        glPushMatrix();
        glTranslated(b->center.x,b->center.y,b->center.z);
        if (i==1) glRotated(-23.4,0,0,1);
        glRotated(spin[i],0,1,0);
        glScaled(b->radius,b->radius,b->radius);
        glBindTexture(GL_TEXTURE_2D,b->texture);
        glUniform1i(glGetUniformLocation(program,"body"),i);
        glCallList(sphere);
        glPopMatrix();
    }
    glUseProgram(0);
    if (selected>=0) label();
    glutSwapBuffers();
}

// Orthographic rays run along -Z. Compare the front intersections, not centers.
static int pick(int x,int y)
{
    double closest=-20;
    int hit=-1;
    for (int i=0;i<3;i++) {
        Body b=bodies[i];
        double dx=(x-width*.5)/scale+offsetX-b.eye.x, dy=(height*.5-y)/scale+offsetY-b.eye.y;
        double d=b.radius*b.radius-dx*dx-dy*dy;
        if (d>=0 && b.eye.z+sqrt(d)>closest) {
            closest=b.eye.z+sqrt(d);
            hit=i;
        }
    }
    return hit;
}

static void motion(int x,int y)
{
    if (!dragging) return;
    if (!moved && hypot(x-startX,y-startY)<4) return;
    moved=true;
    yaw=startYaw+.4*(x-startX);
    pitch=fmax(-89,fmin(89,startPitch+.4*(y-startY)));
    glutPostRedisplay();
}

static void mouse(int button,int state,int x,int y)
{
    if (button!=GLUT_LEFT_BUTTON) return;
    if (state==GLUT_DOWN) {
        dragging=true;
        moved=false;
        startX=x; startY=y;
        startYaw=yaw; startPitch=pitch;
    } else if (dragging) {
        motion(x,y);
        dragging=false;
        if (!moved) {
            selected=pick(x,y);
            if (selected<0) focus=false;
        }
        glutPostRedisplay();
    }
}

static void update(void)
{
    int now=glutGet(GLUT_ELAPSED_TIME);
    if (!paused) elapsed+=(now-lastTime)/1000.;
    lastTime=now;
}

static void key(unsigned char k,int x,int y)
{
    (void)x; (void)y;
    update();
    switch (k) {
        case ' ': paused=!paused; break;
        case 'l': case 'L': lighting=!lighting; break;
        case 't': case 'T': textured=!textured; break;
        case 'n': case 'N': cities=!cities; break;
        case 'f': case 'F':
            if (selected>=0) { focus=!focus; zoom=1; }
            break;
        case '+': case '=': zoom=fmin(3,zoom*1.15); break;
        case '-': zoom=fmax(.6,zoom/1.15); break;
        case 'r': case 'R':
            yaw=elapsed=0; pitch=29; zoom=1; selected=-1;
            lighting=textured=cities=true; paused=focus=false; break;
        case 27: exit(0);
    }
    glutPostRedisplay();
}

static void timer(int unused)
{
    (void)unused;
    update();
    if (!paused) glutPostRedisplay();
    glutTimerFunc(16,timer,0);
}

static void resize(int w,int h)
{
    width=w>0?w:1;
    height=h>0?h:1;
    glutPostRedisplay();
}

int main(int argc,char **argv)
{
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(width,height);
    glutCreateWindow("Sun / Earth / Moon");
    init();
    glutDisplayFunc(draw);
    glutReshapeFunc(resize);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(key);
    lastTime=glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16,timer,0);
    glutMainLoop();
    return 0;
}
