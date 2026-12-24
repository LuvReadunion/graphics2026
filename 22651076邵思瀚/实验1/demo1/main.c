#include <GL/freeglut.h>
#include <stdio.h>

/* 空格键切换显示内容，H 和 S 可直接选择。 */
static int showSquare = 1;

static void reshape(int w, int h)
{
    int side = w < h ? w : h;
    glViewport((w - side) / 2, (h - side) / 2, side, side);
}

static void myDisplay(void)
{
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3ub(255, 255, 255);
    if (showSquare) {
        /* 逆时针指定四个顶点，填充居中的白色正方形。 */
        glBegin(GL_POLYGON);
        glVertex2f(-0.5f, -0.5f);
        glVertex2f( 0.5f, -0.5f);
        glVertex2f( 0.5f,  0.5f);
        glVertex2f(-0.5f,  0.5f);
        glEnd();
    } else {
        const unsigned char text[] = "Hello World";
        void *font = GLUT_BITMAP_HELVETICA_18;
        glRasterPos2f(0, 0);
        glBitmap(0, 0, 0, 0, -glutBitmapLength(font, text) / 2.0f, -6, NULL);
        glutBitmapString(font, text);
    }
    glutSwapBuffers();
}

/* Esc 键和窗口关闭按钮均由 freeglut 结束事件循环并释放窗口。 */
static void myClose(void)
{
    glutLeaveMainLoop();
}

static void keyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    switch (key) {
        case 27: myClose(); return;
        case ' ': showSquare = !showSquare; break;
        case 'h': case 'H': showSquare = 0; break;
        case 's': case 'S': showSquare = 1; break;
        default: return;
    }
    glutSetWindowTitle(showSquare ? "Centered Square" : "Hello World");
    glutPostRedisplay();
}

static int myInit(void)
{
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(720, 480);
    glutCreateWindow("Centered Square");
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    puts("Space: switch view   H: Hello World   S: Square   Esc: exit");
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutDisplayFunc(myDisplay);
    return 0;
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    if (myInit() != 0) return 1;
    glutMainLoop();
    return 0;
}
