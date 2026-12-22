#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>

static void resize(int width, int height)
{
    int side = width < height ? width : height;
    glViewport((width - side) / 2, (height - side) / 2, side, side);
}

static void draw(void)
{
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(-0.5f, -0.5f);
    glVertex2f( 0.5f, -0.5f);
    glVertex2f( 0.5f,  0.5f);
    glVertex2f(-0.5f,  0.5f);
    glEnd();
    glutSwapBuffers();
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE);
    glutInitWindowSize(640, 480);
    glutCreateWindow("OpenGL Square");
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glutReshapeFunc(resize);
    glutDisplayFunc(draw);
    glutMainLoop();
    return 0;
}
