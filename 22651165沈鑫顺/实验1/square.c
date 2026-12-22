#include "window.h"

static void myDisplay(GLFWwindow *window)
{
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    if (width == 0 || height == 0) return;

    glClearColor(0.08f, 0.13f, 0.21f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    const int side = width < height ? width : height;
    glViewport((width - side) / 2, (height - side) / 2, side, side);
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(-0.38f, -0.38f);
    glVertex2f( 0.38f, -0.38f);
    glVertex2f(-0.38f,  0.38f);
    glVertex2f( 0.38f,  0.38f);
    glEnd();
    glfwSwapBuffers(window);
}

static void onKey(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

int main(void)
{
    GLFWwindow *window = myInit(640, 480, "HW01 | Centered Square");
    if (!window) return 1;
    glfwSetKeyCallback(window, onKey);
    while (!glfwWindowShouldClose(window)) {
        myDisplay(window);
        glfwWaitEvents();
    }
    myClose(window);
    return 0;
}
