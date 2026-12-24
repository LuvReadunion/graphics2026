#include "window.h"

static void myInit(void)
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
}

static void myDisplay(int width, int height)
{
    int side = width < height ? width : height;
    glViewport((width - side) / 2, (height - side) / 2, side, side);
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(-0.5f, -0.5f);
    glVertex2f( 0.5f, -0.5f);
    glVertex2f( 0.5f,  0.5f);
    glVertex2f(-0.5f,  0.5f);
    glEnd();
}

int main(void)
{
    const Scene scene = {.myInit = myInit, .myDisplay = myDisplay};
    return runWindow(L"Lab 1 | White Square", 640, 480, &scene);
}
