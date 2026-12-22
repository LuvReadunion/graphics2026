#ifndef HW01_WINDOW_H
#define HW01_WINDOW_H

#include <stdio.h>
#include <GLFW/glfw3.h>

static GLFWwindow *myInit(int width, int height, const char *title)
{
    if (!glfwInit()) {
        fputs("Unable to initialize GLFW.\n", stderr);
        return NULL;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow *window = glfwCreateWindow(width, height, title, NULL, NULL);
    if (!window) {
        fputs("Unable to create an OpenGL window.\n", stderr);
        glfwTerminate();
        return NULL;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    const GLubyte *renderer = glGetString(GL_RENDERER);
    const GLubyte *version = glGetString(GL_VERSION);
    if (renderer && version) printf("OpenGL %s | %s\n", version, renderer);
    return window;
}

static void myClose(GLFWwindow *window)
{
    glfwDestroyWindow(window);
    glfwTerminate();
}

#endif
