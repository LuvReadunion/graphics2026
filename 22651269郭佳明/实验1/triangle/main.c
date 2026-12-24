/*
 * 实验一 · 鼠标交互程序
 * 在 640x480 的 GLFW 窗口中绘制一个顶点为红 / 绿 / 蓝三色的渐变三角形，
 * 按住鼠标左键拖动可让三角形绕自身重心旋转。
 *
 * 设计要点：
 *   1. 三个顶点坐标之和为 (0, 0)，重心正好落在窗口中心；
 *   2. 重心位置绘制白色圆点，顶点绘制发光圆点，旋转时重心保持不动；
 *   3. T 键显示 / 隐藏红色顶点的旋转轨迹弧线，R 键复位，ESC 退出；
 *   4. 标题栏实时显示累计旋转角度，方便截图对照。
 */

#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>

/* glfw3.h 不保证暴露多重采样枚举，缺失时按 OpenGL 规范补上 */
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

#define WINDOW_WIDTH  640
#define WINDOW_HEIGHT 480

#define PI 3.14159265358979323846
#define DEG2RAD(d) ((d) * PI / 180.0)
#define RAD2DEG(r) ((r) * 180.0 / PI)

/* 三个顶点：重心 (0,0)，外接半径 0.72 */
#define TRI_RED_X    0.00
#define TRI_RED_Y    0.72
#define TRI_GREEN_X -0.6235    /* 0.72 * cos(210°) */
#define TRI_GREEN_Y -0.36      /* 0.72 * sin(210°) */
#define TRI_BLUE_X   0.6235    /* 0.72 * cos(-30°) */
#define TRI_BLUE_Y  -0.36

#define RED_R   1.00f
#define RED_G   0.23f
#define RED_B   0.18f
#define GREEN_R 0.20f
#define GREEN_G 0.91f
#define GREEN_B 0.43f
#define BLUE_R  0.20f
#define BLUE_G  0.48f
#define BLUE_B  1.00f

static GLFWwindow *g_window = NULL;

static double g_rotation = 0.0;      /* 累计旋转角度（弧度） */
static double g_lastAngle = 0.0;     /* 上一次鼠标相对重心的极角 */
static int    g_tracking = 0;        /* 是否已开始跟踪拖动 */
static int    g_showTrail = 1;       /* 是否显示红色顶点轨迹（默认开启） */
static int    g_titleTenths = -1000; /* 已写入标题的角度（0.1° 单位） */

/* ------------------------------------------------------------------------- */
/* 绘制辅助                                                                  */
/* ------------------------------------------------------------------------- */
static void drawCircle(float cx, float cy, float r, int segments)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; ++i) {
        double a = 2.0 * PI * (double)i / (double)segments;
        glVertex2f(cx + r * (float)cos(a), cy + r * (float)sin(a));
    }
    glEnd();
}

/* 顶点处的小圆点，让旋转方向一眼可见 */
static void drawVertexDot(float x, float y, float r, float cr, float cg, float cb)
{
    glColor3f(cr, cg, cb);
    drawCircle(x, y, r + 0.018f, 24);
    glColor3f(1.0f, 1.0f, 1.0f);
    drawCircle(x, y, r, 24);
    glColor3f(cr, cg, cb);
    drawCircle(x, y, r * 0.55f, 24);
}

/* 红色顶点的旋转轨迹：以重心为圆心的圆弧，半径等于外接半径 */
static void drawTrail(double rotation)
{
    if (fabs(rotation) < 0.01) {
        return;
    }

    const int kSegments = 96;
    const double r = 0.72;
    double start = DEG2RAD(90.0);
    double total = fabs(rotation);
    int segments = (int)(total / (2.0 * PI) * (double)kSegments);
    if (segments < 8) segments = 8;
    if (segments > 240) segments = 240;

    /* 半透明加粗弧线，不遮挡三角形本身 */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 0.83f, 0.30f, 0.85f);
    glLineWidth(2.2f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= segments; ++i) {
        double a = start + rotation * (double)i / (double)segments;
        glVertex2f((float)(r * cos(a)), (float)(r * sin(a)));
    }
    glEnd();
    glDisable(GL_BLEND);

    /* 弧线末端标记当前红色顶点位置 */
    double end = start + rotation;
    glColor3f(1.0f, 0.83f, 0.30f);
    drawCircle((float)(r * cos(end)), (float)(r * sin(end)), 0.024f, 20);
}

/* 重心标记：中心小白点 + 一圈细环 */
static void drawCentroidMarker(void)
{
    glColor3f(0.95f, 0.96f, 1.0f);
    drawCircle(0.0f, 0.0f, 0.032f, 28);
    glColor3f(0.10f, 0.12f, 0.16f);
    drawCircle(0.0f, 0.0f, 0.016f, 24);
}

/* ------------------------------------------------------------------------- */
/* 交互回调                                                                  */
/* ------------------------------------------------------------------------- */
static void updateTitle(void)
{
    int tenths = (int)lround(RAD2DEG(g_rotation) * 10.0);
    if (tenths == g_titleTenths) {
        return;
    }
    g_titleTenths = tenths;

    char title[128];
    snprintf(title, sizeof(title),
             "Lab 1 - Color Triangle (%.1f deg)  [Drag: Rotate | T: Trail | R: Reset | ESC: Quit]",
             (double)tenths / 10.0);
    glfwSetWindowTitle(g_window, title);
}

static void trackDrag(GLFWwindow *window, double x, double y)
{
    int width = 0;
    int height = 0;
    glfwGetWindowSize(window, &width, &height);

    /* 鼠标相对窗口中心（即重心）的极角，屏幕 y 轴向下故取反 */
    double dx = x - (double)width * 0.5;
    double dy = (double)height * 0.5 - y;
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS ||
        dx * dx + dy * dy < 25.0) {
        g_tracking = 0;
        return;
    }

    double angle = atan2(dy, dx);
    if (g_tracking) {
        double delta = angle - g_lastAngle;
        /* 归一化到 (-π, π]，避免跨越 ±π 时角度跳变 */
        delta = remainder(delta, 2.0 * PI);
        g_rotation = remainder(g_rotation + delta, 2.0 * PI);
        updateTitle();
    }
    g_lastAngle = angle;
    g_tracking = 1;
}

static void myMouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) {
        return;
    }

    g_tracking = 0;
    if (action == GLFW_PRESS) {
        double x = 0.0;
        double y = 0.0;
        glfwGetCursorPos(window, &x, &y);
        trackDrag(window, x, y);
    }
}

static void myCursorPosCallback(GLFWwindow *window, double xpos, double ypos)
{
    trackDrag(window, xpos, ypos);
}

static void myKeyCallback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (action != GLFW_PRESS) {
        return;
    }

    switch (key) {
    case GLFW_KEY_T:
        g_showTrail = !g_showTrail;
        break;
    case GLFW_KEY_R:
        g_rotation = 0.0;
        g_tracking = 0;
        updateTitle();
        break;
    case GLFW_KEY_ESCAPE:
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------------- */
/* 生命周期                                                                  */
/* ------------------------------------------------------------------------- */
static int myInit(void)
{
    if (!glfwInit()) {
        fprintf(stderr, "Error: failed to initialize GLFW.\n");
        return -1;
    }

    glfwWindowHint(GLFW_SAMPLES, 4);

    g_window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
                                "Lab 1 - Color Triangle", NULL, NULL);
    if (!g_window) {
        fprintf(stderr, "Error: failed to create GLFW window.\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);

    glfwSetMouseButtonCallback(g_window, myMouseButtonCallback);
    glfwSetCursorPosCallback(g_window, myCursorPosCallback);
    glfwSetKeyCallback(g_window, myKeyCallback);

    glClearColor(0.05f, 0.07f, 0.11f, 1.0f);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glShadeModel(GL_SMOOTH);

    updateTitle();
    return 0;
}

static void myDisplay(void)
{
    int fbWidth = 0;
    int fbHeight = 0;
    glfwGetFramebufferSize(g_window, &fbWidth, &fbHeight);
    if (fbWidth <= 0 || fbHeight <= 0) {
        return;
    }

    /* 正方形视口保证三角形在任何窗口比例下都不变形 */
    int side = (fbWidth < fbHeight) ? fbWidth : fbHeight;
    glViewport((fbWidth - side) / 2, (fbHeight - side) / 2, side, side);
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* 轨迹画在未旋转的世界坐标里，展示红色顶点实际走过的圆弧 */
    glRotated(RAD2DEG(g_rotation), 0.0, 0.0, 1.0);

    /* 三色渐变三角形：顶点坐标之和为 0，重心即窗口中心 */
    glBegin(GL_TRIANGLES);
        glColor3f(RED_R, RED_G, RED_B);
        glVertex2f(TRI_RED_X, TRI_RED_Y);
        glColor3f(GREEN_R, GREEN_G, GREEN_B);
        glVertex2f(TRI_GREEN_X, TRI_GREEN_Y);
        glColor3f(BLUE_R, BLUE_G, BLUE_B);
        glVertex2f(TRI_BLUE_X, TRI_BLUE_Y);
    glEnd();

    if (g_showTrail) {
        glLoadIdentity();
        drawTrail(g_rotation);
        glRotated(RAD2DEG(g_rotation), 0.0, 0.0, 1.0);
    }

    /* 顶点标记与重心标记跟随旋转 */
    drawVertexDot(TRI_RED_X, TRI_RED_Y, 0.030f, RED_R, RED_G, RED_B);
    drawVertexDot(TRI_GREEN_X, TRI_GREEN_Y, 0.030f, GREEN_R, GREEN_G, GREEN_B);
    drawVertexDot(TRI_BLUE_X, TRI_BLUE_Y, 0.030f, BLUE_R, BLUE_G, BLUE_B);

    /* 重心不随旋转移动，因旋转中心就在 (0,0)，无需额外变换 */
    drawCentroidMarker();
}

static void myClose(void)
{
    if (g_window) {
        glfwDestroyWindow(g_window);
        g_window = NULL;
    }
    glfwTerminate();
}

int main(void)
{
    if (myInit() != 0) {
        return -1;
    }

    while (!glfwWindowShouldClose(g_window)) {
        myDisplay();
        glfwSwapBuffers(g_window);
        glfwWaitEvents();  /* 无交互时静止等待，不空转 CPU */
    }

    myClose();
    return 0;
}