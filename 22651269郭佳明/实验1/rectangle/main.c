/*
 * 实验一 · 基础图形程序
 * 在 640x480 的 GLFW 窗口中居中绘制一个蓝色实心方块。
 *
 * 设计要点：
 *   1. 使用正方形视口，窗口被拉伸成非 4:3 时方块仍保持正方形；
 *   2. 叠加十字参考线与中心点，直观验证“居中”；
 *   3. + / - 键调整边长，R 键复位，标题栏实时显示当前边长（像素）。
 */

#include <GLFW/glfw3.h>
#include <stdio.h>

#define WINDOW_WIDTH  640
#define WINDOW_HEIGHT 480

#define SIDE_MIN  0.15f   /* 半边长下限（归一化坐标） */
#define SIDE_MAX  0.95f   /* 半边长上限 */
#define SIDE_STEP 0.05f

static GLFWwindow *g_window = NULL;
static float g_halfSide = 0.42f;   /* 方块半边长，初始边长约 0.84 */

/* 窗口像素宽高比与参考线颜色 */
#define AXIS_R 0.34f
#define AXIS_G 0.38f
#define AXIS_B 0.46f

static void updateTitle(void)
{
    /* 正交投影 [-1,1] 映射到正方形视口，1 个归一化单位 = side/2 像素 */
    int fbWidth = 0;
    int fbHeight = 0;
    glfwGetFramebufferSize(g_window, &fbWidth, &fbHeight);
    int side = (fbWidth < fbHeight) ? fbWidth : fbHeight;
    int px = (int)(g_halfSide * 2.0f * (float)side * 0.5f);

    char title[128];
    snprintf(title, sizeof(title),
             "Lab 1 - Centered Square (side = %d px)  [+ / -: Resize | R: Reset | ESC: Quit]",
             px);
    glfwSetWindowTitle(g_window, title);
}

static void myKeyCallback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (action != GLFW_PRESS && action != GLFW_REPEAT) {
        return;
    }

    switch (key) {
    case GLFW_KEY_EQUAL:        /* 主键盘 + */
    case GLFW_KEY_KP_ADD:
        g_halfSide += SIDE_STEP;
        if (g_halfSide > SIDE_MAX) g_halfSide = SIDE_MAX;
        updateTitle();
        break;
    case GLFW_KEY_MINUS:        /* 主键盘 - */
    case GLFW_KEY_KP_SUBTRACT:
        g_halfSide -= SIDE_STEP;
        if (g_halfSide < SIDE_MIN) g_halfSide = SIDE_MIN;
        updateTitle();
        break;
    case GLFW_KEY_R:
        g_halfSide = 0.42f;
        updateTitle();
        break;
    case GLFW_KEY_ESCAPE:
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        break;
    default:
        break;
    }
}

static int myInit(void)
{
    if (!glfwInit()) {
        fprintf(stderr, "Error: failed to initialize GLFW.\n");
        return -1;
    }

    g_window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
                                "Lab 1 - Centered Square", NULL, NULL);
    if (!g_window) {
        fprintf(stderr, "Error: failed to create GLFW window.\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);
    glfwSetKeyCallback(g_window, myKeyCallback);

    glClearColor(0.05f, 0.07f, 0.11f, 1.0f);

    updateTitle();
    return 0;
}

/* 画一条从 (-1,0) 到 (1,0) 或 (0,-1) 到 (0,1) 的参考轴 */
static void drawAxes(void)
{
    glLineWidth(1.0f);
    glColor3f(AXIS_R, AXIS_G, AXIS_B);
    glBegin(GL_LINES);
        glVertex2f(-1.0f, 0.0f);
        glVertex2f( 1.0f, 0.0f);
        glVertex2f( 0.0f, -1.0f);
        glVertex2f( 0.0f,  1.0f);
    glEnd();
}

/* 中心点标记：小十字，用于确认方块中心与窗口中心重合 */
static void drawCenterMark(void)
{
    const float r = 0.045f;
    glLineWidth(2.0f);
    glColor3f(0.95f, 0.96f, 1.0f);
    glBegin(GL_LINES);
        glVertex2f(-r, 0.0f);
        glVertex2f( r, 0.0f);
        glVertex2f( 0.0f, -r);
        glVertex2f( 0.0f,  r);
    glEnd();
}

static void myDisplay(void)
{
    int fbWidth = 0;
    int fbHeight = 0;
    glfwGetFramebufferSize(g_window, &fbWidth, &fbHeight);
    if (fbWidth <= 0 || fbHeight <= 0) {
        return;
    }

    /* 用窗口短边构造居中的正方形视口，避免非正方形窗口把方块拉扁 */
    int side = (fbWidth < fbHeight) ? fbWidth : fbHeight;
    int offsetX = (fbWidth - side) / 2;
    int offsetY = (fbHeight - side) / 2;

    glViewport(offsetX, offsetY, side, side);
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* 蓝色实心方块，四顶点按逆时针顺序给出 */
    glColor3f(0.10f, 0.45f, 1.00f);
    glBegin(GL_QUADS);
        glVertex2f(-g_halfSide, -g_halfSide);
        glVertex2f( g_halfSide, -g_halfSide);
        glVertex2f( g_halfSide,  g_halfSide);
        glVertex2f(-g_halfSide,  g_halfSide);
    glEnd();

    /* 参考轴与中心标记画在方块之上，便于核对居中关系 */
    drawAxes();
    drawCenterMark();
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
        glfwPollEvents();
    }

    myClose();
    return 0;
}