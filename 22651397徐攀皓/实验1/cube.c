#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>

static float pitch = 24.0f, yaw = -32.0f;
static double last_x, last_y;
static int dragging;

/* Eight corners; six quadrilateral faces, each with its own color. */
static const GLfloat vertices[8][3] = {
    {-0.7f,-0.7f,-0.7f}, {0.7f,-0.7f,-0.7f},
    { 0.7f, 0.7f,-0.7f}, {-0.7f,0.7f,-0.7f},
    {-0.7f,-0.7f, 0.7f}, {0.7f,-0.7f,0.7f},
    { 0.7f, 0.7f, 0.7f}, {-0.7f,0.7f,0.7f}
};
static const int faces[6][4] = {
    {4,5,6,7}, {1,0,3,2}, {0,4,7,3},
    {5,1,2,6}, {7,6,2,3}, {0,1,5,4}
};
static const GLfloat colors[6][3] = {
    {0.94f,0.28f,0.25f}, /* front: red */
    {0.24f,0.72f,0.40f}, /* back: green */
    {0.24f,0.49f,0.92f}, /* left: blue */
    {1.00f,0.66f,0.22f}, /* right: orange */
    {1.00f,0.86f,0.30f}, /* top: yellow */
    {0.65f,0.36f,0.85f}  /* bottom: purple */
};

static void mouse_button(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    dragging = action == GLFW_PRESS;
    glfwGetCursorPos(window, &last_x, &last_y);
}

static void mouse_move(GLFWwindow *window, double x, double y)
{
    (void)window;
    if (!dragging) return;
    yaw = fmodf(yaw + (float)(x - last_x) * 0.5f, 360.0f);
    pitch = fmodf(pitch + (float)(y - last_y) * 0.5f, 360.0f);
    last_x = x; last_y = y;
}

static void focus_changed(GLFWwindow *window, int focused)
{
    (void)window;
    if (!focused) dragging = 0;
}

static void key(GLFWwindow *window, int code, int scan, int action, int mods)
{
    (void)scan; (void)mods;
    if (action != GLFW_PRESS) return;
    if (code == GLFW_KEY_R) { pitch = 24.0f; yaw = -32.0f; dragging = 0; }
    if (code == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GLFW_TRUE);
}

static void draw_cube(GLFWwindow *window)
{
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    if (width <= 0 || height <= 0) return;
    double aspect = (double)width / height;
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* Orthographic projection preserves proportions in a rectangular window. */
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if (aspect >= 1.0) glOrtho(-1.6*aspect, 1.6*aspect, -1.6, 1.6, -5, 5);
    else glOrtho(-1.6, 1.6, -1.6/aspect, 1.6/aspect, -5, 5);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);

    glBegin(GL_QUADS);
    for (int face = 0; face < 6; ++face) {
        glColor3fv(colors[face]);
        for (int corner = 0; corner < 4; ++corner)
            glVertex3fv(vertices[faces[face][corner]]);
    }
    glEnd();
    glfwSwapBuffers(window);
}

int main(void)
{
    if (!glfwInit()) { fputs("GLFW initialization failed.\n", stderr); return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow *window = glfwCreateWindow(640, 480,
        "Lab 1 - Color Cube | Left drag: rotate | R: reset | Esc: exit", NULL, NULL);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetMouseButtonCallback(window, mouse_button);
    glfwSetCursorPosCallback(window, mouse_move);
    glfwSetWindowFocusCallback(window, focus_changed);
    glfwSetKeyCallback(window, key);
    glClearColor(0.07f, 0.09f, 0.14f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    while (!glfwWindowShouldClose(window)) {
        draw_cube(window);
        glfwPollEvents();
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
