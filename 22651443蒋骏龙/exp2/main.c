#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>

typedef struct {
    double yaw;
    double pitch;
    double last_x;
    double last_y;
    int dragging;
} OrbitView;

static void report_error(int code, const char *description)
{
    fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

static void on_mouse_button(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) {
        return;
    }

    OrbitView *view = glfwGetWindowUserPointer(window);
    view->dragging = action == GLFW_PRESS;
    if (view->dragging) {
        // 记录按下时的坐标，避免开始拖动时视角跳变。
        glfwGetCursorPos(window, &view->last_x, &view->last_y);
    }
}

static void on_cursor_move(GLFWwindow *window, double x, double y)
{
    OrbitView *view = glfwGetWindowUserPointer(window);
    if (!view->dragging) {
        return;
    }

    const double degrees_per_pixel = 0.35;
    view->yaw = fmod(view->yaw + (x - view->last_x) * degrees_per_pixel, 360.0);
    view->pitch += (y - view->last_y) * degrees_per_pixel;
    view->pitch = fmax(-89.0, fmin(89.0, view->pitch));
    view->last_x = x;
    view->last_y = y;
}

static void on_key(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

static void draw_tetrahedron(void)
{
    // 第一个顶点是锥顶，其余三个顶点组成底面。
    static const GLfloat vertices[][3] = {
        { 0.00f,  1.19f,  0.00f},
        { 0.00f, -0.40f,  1.12f},
        {-0.97f, -0.40f, -0.56f},
        { 0.97f, -0.40f, -0.56f},
    };
    static const unsigned int faces[][3] = {
        {0, 2, 1}, {0, 3, 2}, {0, 1, 3}, {1, 2, 3},
    };
    // 颜色与顶点编号一一对应，相邻面共享同一条边上的渐变。
    static const GLfloat vertex_colors[][3] = {
        {0.98f, 0.37f, 0.34f}, // 红色锥顶
        {0.27f, 0.60f, 0.98f}, // 蓝色前底角
        {0.25f, 0.82f, 0.61f}, // 绿色左底角
        {0.98f, 0.86f, 0.24f}, // 黄色右底角
    };
    static const unsigned int edges[][2] = {
        {0, 1}, {0, 2}, {0, 3}, {1, 2}, {2, 3}, {3, 1},
    };

    // 将填充面的深度轻微后移，让轮廓线和面共用顶点时不会闪烁。
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    for (size_t face = 0; face < sizeof faces / sizeof faces[0]; ++face) {
        for (size_t corner = 0; corner < 3; ++corner) {
            unsigned int vertex = faces[face][corner];
            glColor3fv(vertex_colors[vertex]);
            glVertex3fv(vertices[vertex]);
        }
    }
    glEnd();
    glDisable(GL_POLYGON_OFFSET_FILL);

    glColor3f(0.10f, 0.14f, 0.21f);
    glBegin(GL_LINES);
    for (size_t edge = 0; edge < sizeof edges / sizeof edges[0]; ++edge) {
        glVertex3fv(vertices[edges[edge][0]]);
        glVertex3fv(vertices[edges[edge][1]]);
    }
    glEnd();
}

static void draw_scene(int width, int height, const OrbitView *view)
{
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 45 度垂直视角。用帧缓冲实际宽高比，防止缩放窗口时模型变形。
    const double near_plane = 0.1;
    const double far_plane = 30.0;
    const double half_height = near_plane * tan(3.141592653589793 / 8.0);
    const double half_width = half_height * width / height;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-half_width, half_width, -half_height, half_height, near_plane, far_plane);

    // 模型中心固定在原点。拖动改变交互视角，模型始终位于画面中心附近。
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslated(0.0, 0.0, -5.0);
    glRotated(view->pitch, 1.0, 0.0, 0.0);
    glRotated(view->yaw, 0.0, 1.0, 0.0);
    draw_tetrahedron();
}

int main(void)
{
    glfwSetErrorCallback(report_error);
    if (!glfwInit()) {
        return 1;
    }

    // 固定管线绘图需要支持旧版 OpenGL 调用的上下文。
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow *window = glfwCreateWindow(800, 600, "Color Tetrahedron | Drag to Orbit", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    OrbitView view = {.yaw = 22.0, .pitch = 18.0};
    glfwSetWindowUserPointer(window, &view);
    glfwSetMouseButtonCallback(window, on_mouse_button);
    glfwSetCursorPosCallback(window, on_cursor_move);
    glfwSetKeyCallback(window, on_key);
    glfwMakeContextCurrent(window);

    glClearColor(0.065f, 0.085f, 0.13f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);

    while (!glfwWindowShouldClose(window)) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width > 0 && height > 0) {
            draw_scene(width, height, &view);
            glfwSwapBuffers(window);
        }
        glfwWaitEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
