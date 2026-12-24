#include "window.h"

static void onKey(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

int main(void)
{
    GLFWwindow *window = myInit(640, 480, "Hello World | OpenGL");
    if (!window) return 1;
    glfwSetKeyCallback(window, onKey);
    glClearColor(0.08f, 0.13f, 0.21f, 1.0f);
    while (!glfwWindowShouldClose(window)) {
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);
        glfwWaitEvents();
    }
    myClose(window);
    return 0;
}
