#include <GLFW/glfw3.h>
#include <stdio.h>

static GLFWwindow *g_window = NULL;

static void myKeyCallback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

int myInit(void)
{
    if (!glfwInit())
    {
        fprintf(stderr, "Failed to initialize GLFW.\n");
        return -1;
    }

    g_window = glfwCreateWindow(640, 480, "OpenGL Square", NULL, NULL);
    if (!g_window)
    {
        fprintf(stderr, "Failed to create GLFW window.\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);
    glfwSetKeyCallback(g_window, myKeyCallback);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    return 0;
}

void myDisplay(void)
{
    int fbWidth = 0;
    int fbHeight = 0;
    glfwGetFramebufferSize(g_window, &fbWidth, &fbHeight);
    if (fbWidth <= 0 || fbHeight <= 0)
    {
        return;
    }

    /* 先对全窗口清屏，避免非正方形窗口边缘残留 */
    glViewport(0, 0, fbWidth, fbHeight);
    glClear(GL_COLOR_BUFFER_BIT);

    /* 取窗口短边构造居中正方形视口，确保正方形保持 1:1 等比 */
    int side = (fbWidth < fbHeight) ? fbWidth : fbHeight;
    glViewport((fbWidth - side) / 2, (fbHeight - side) / 2, side, side);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_POLYGON);
        glVertex2f(-0.5f, -0.5f);
        glVertex2f( 0.5f, -0.5f);
        glVertex2f( 0.5f,  0.5f);
        glVertex2f(-0.5f,  0.5f);
    glEnd();
}

void myClose(void)
{
    if (g_window)
    {
        glfwDestroyWindow(g_window);
        g_window = NULL;
    }
    glfwTerminate();
}

int main(void)
{
    if (myInit() != 0)
    {
        return -1;
    }

    while (!glfwWindowShouldClose(g_window))
    {
        myDisplay();
        glfwSwapBuffers(g_window);
        glfwPollEvents();
    }

    myClose();
    return 0;
}
