#include <GL/glew.h>
#include <GL/freeglut.h>
#include <math.h>
#include <stdio.h>

static const float PI = 3.14159265f;
static float t = 0, yaw = -18, pitch = 24, zoom = 1;
static int paused = 0, dragging = 0;
static int lastX, lastY, lastTime;

static void color(int rgb, float k) {
    glColor3f((rgb >> 16) * k / 255, ((rgb >> 8) & 255) * k / 255, (rgb & 255) * k / 255);
}

/* 围绕 Y 轴取点，相邻的两个点与上、下层连接成三角面。 */
static void ring(float r, float y, int i, int n) {
    float a = (i - 0.5f) * 2 * PI / n;
    glVertex3f(r * sinf(a), y, r * cosf(a));
}

static void island(void) {
    int i, j;
    const float radius[] = {2, 1.92f, 1.36f, 0};
    const float height[] = {0, -0.24f, -1.02f, -1.85f};
    const int rock[] = {0x96C443, 0x76698D, 0x534D72};
    glBegin(GL_TRIANGLES);
    for (i = 0; i < 12; ++i) {
        color(0xB4D956, 1 - 0.017f * (i % 3));
        glVertex3f(0, 0, 0);
        ring(2, 0, i, 12); ring(2, 0, i+1, 12);
        for (j = 0; j < 3; ++j) {
            float r = radius[j], s = radius[j+1], y = height[j], h = height[j+1];
            float light = 0.85f + 0.15f * cosf(i * PI / 6 + 0.8f);
            color(rock[j], light);
            ring(r,y,i,12); ring(r,y,i+1,12); ring(s,h,i,12);
            if (s > 0) {
                color(rock[j], light * 0.82f);
                ring(s,h,i,12); ring(s,h,i+1,12); ring(r,y,i+1,12);
            }
        }
    }
    glEnd();
}

static void pine(float x, float z, float size) {
    int i, j;
    const int green[] = {0x11765D, 0x12966A, 0x36B87A};
    glPushMatrix();
    glTranslatef(x, 0, z);
    glScalef(size, size, size);
    /* 树下的暗色小圆斑。 */
    color(0x85B547, 1.0f);
    glBegin(GL_POLYGON);
    for (i=0; i<10; ++i) ring(0.49f, 0.006f, i, 10);
    glEnd();
    color(0x915735, 1.0f);
    glPushMatrix();
    glTranslatef(0, 0.23f, 0);
    glScalef(0.17f, 0.46f, 0.17f);
    glutSolidCube(1);
    glPopMatrix();
    for (j = 0; j < 3; ++j) {
        float r = 0.58f - j*0.10f, y = 0.36f + j*0.37f;
        glBegin(GL_TRIANGLES);
        for (i = 0; i < 8; ++i) {
            color(green[j], 0.84f + 0.16f * cosf(i*PI/4 + 0.9f));
            ring(r,y,i,8); ring(r,y,i+1,8); glVertex3f(0,y+0.85f,0);
        }
        glEnd();
    }
    glPopMatrix();
}

static void waterfall(void) {
    int i;
    const float edge = 2*cosf(PI/12);
    /* 折线溪流的最后一段正好接在十二边形前缘。 */
    float x[] = {-0.91f, -0.74f, 0.12f, 0.12f, 0};
    float z[] = {-1.19f, -0.55f, 0.28f, 1.05f, 0};
    z[4] = edge;
    color(0x39CDD9, 1.0f);
    glPushMatrix();
    glTranslatef(x[0], 0.012f, z[0]);
    glBegin(GL_POLYGON);
    for (i=0; i<10; ++i) ring(0.38f, 0, i, 10);
    glEnd();
    glPopMatrix();
    glBegin(GL_QUAD_STRIP);
    for (i=0; i<5; ++i) {
        glVertex3f(x[i]-0.25f,0.014f,z[i]);
        glVertex3f(x[i]+0.25f,0.014f,z[i]);
    }
    glEnd();
    /* 五条水带错开摆动，亮色小段沿水带循环下落。 */
    for (i=0; i<5; ++i) {
        float left = -0.25f + 0.1f*i;
        float end = -1.55f + 0.12f*sinf(3*t+i*2);
        float y = -fmodf(1.65f*t + 0.43f*i, 1.93f);
        color(i%2 ? 0x5BE6EE : 0x35BEDE, 1.0f);
        glPushMatrix();
        glTranslatef(0,0,edge);
        glRectf(left,end,left+0.1f,0.014f);
        glPopMatrix();
        color(0xD7FFFF, 1.0f);
        glPushMatrix();
        glTranslatef(left+0.05f, y, edge+0.02f);
        glScalef(0.04f, 0.15f, 0.04f);
        glutSolidCube(1);
        glPopMatrix();
    }
}

static void myDisplay(void) {
    int w = glutGet(GLUT_WINDOW_WIDTH), hPixels = glutGet(GLUT_WINDOW_HEIGHT);
    float aspect, h = 2.96f / zoom;
    if (w <= 0 || hPixels <= 0) return;
    aspect = (float)w / hPixels;
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (aspect < 1) h /= aspect;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-h*aspect,h*aspect,-h,h,-10,10);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0, 0.04f + 0.12f*sinf(1.6f*t), 0);
    glRotatef(pitch,1,0,0);
    glRotatef(yaw,0,1,0);
    island();
    pine(-1.05f,0.52f,0.70f);
    pine(-0.08f,-0.90f,1.08f);
    pine(1.27f,0.34f,0.78f);
    waterfall();
    glutSwapBuffers();
}

static void tick(int value) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    (void)value;
    if (!paused) t += (now-lastTime)*0.001f;
    lastTime = now;
    glutPostRedisplay();
    glutTimerFunc(16, tick, 0);
}

static float limit(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        dragging = state == GLUT_DOWN;
        lastX=x; lastY=y;
    }
}

static void wheel(int number, int dir, int x, int y) {
    (void)number; (void)x; (void)y;
    zoom = limit(zoom * (dir > 0 ? 1.1f : 1/1.1f), 0.55f, 1.75f);
}

/* Esc 键和窗口关闭按钮均由 freeglut 结束事件循环并释放窗口。 */
static void myClose(void)
{
    glutLeaveMainLoop();
}

static void keyboard(unsigned char key, int x, int y) {
    (void)x; (void)y;
    if (key == 27) myClose();
    else if (key == ' ') paused = !paused;
}

static void drag(int x, int y) {
    if (!dragging) return;
    yaw += 0.5f*(x-lastX);
    pitch = limit(pitch + 0.5f*(y-lastY), 5, 85);
    lastX=x; lastY=y;
}

static int myInit(void)
{
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutSetOption(GLUT_MULTISAMPLE, 4);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(960,720);
    glutCreateWindow("Sky Island  |  Drag: orbit   Wheel: zoom   Space: pause");
    if (glewInit() != GLEW_OK) { fprintf(stderr,"GLEW init failed\n"); return 1; }
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glutDisplayFunc(myDisplay);
    glutMouseFunc(mouse);
    glutMouseWheelFunc(wheel);
    glutMotionFunc(drag);
    glutKeyboardFunc(keyboard);
    lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16,tick,0);
    return 0;
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    if (myInit() != 0) return 1;
    glutMainLoop();
    return 0;
}
