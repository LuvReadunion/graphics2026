#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>

static float yaw = -18, pitch = 8, rotor = 0;
static bool dragging, spinning;
static int last_x, last_y, last_time;

static void draw(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(pitch, 1, 0, 0);
    glRotatef(yaw, 0, 1, 0);

    glColor3ub(223, 192, 150);
    glPushMatrix();
    glTranslatef(0, -1.08f, 0);
    glRotatef(-90, 1, 0, 0);
    glutSolidCone(0.46, 2.0, 40, 1);
    glPopMatrix();

    // Tower radius is at most 0.46. The folded blade reaches 0.08
    // behind the rotor, leaving 0.58 - 0.08 - 0.46 = 0.04 clearance.
    const float rotor_z = 0.58f;
    glColor3ub(160, 123, 82);
    glPushMatrix();
    glTranslatef(0, 0.36f, rotor_z / 2);
    glScalef(0.09f, 0.09f, rotor_z / 2);
    glutSolidSphere(1, 24, 16);
    glPopMatrix();

    glTranslatef(0, 0.36f, rotor_z);
    glRotatef(rotor, 0, 0, 1);
    const GLubyte colors[4][3] = {{250,112,75}, {255,199,89}, {83,201,192}, {122,163,246}};
    for (int i = 0; i < 4; ++i) {
        glColor3ubv(colors[i]);
        glBegin(GL_TRIANGLES);
        glNormal3f(0, 0, 1);
        glVertex3f(0, 0, 0);
        glVertex3f(0.30f, 0.82f, 0);
        glVertex3f(0, 1.0f, 0);
        glNormal3f(-0.5f, 0, 0.86f);
        glVertex3f(0, 0, 0);
        glVertex3f(0, 1, 0);
        glVertex3f(-0.13f, 0.70f, -0.08f);
        glEnd();
        glRotatef(90, 0, 0, 1);
    }
    glColor3ub(247, 230, 186);
    glutSolidSphere(0.12, 24, 16);
    glutSwapBuffers();
}

static void resize(int w, int h)
{
    int side = w < h ? w : h;
    glViewport((w-side)/2, (h-side)/2, side, side);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1.6, 1.6, -1.6, 1.6, -4, 4);
}

static void mouse(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) return;
    dragging = state == GLUT_DOWN;
    last_x = x;
    last_y = y;
}

static void motion(int x, int y)
{
    if (!dragging) return;
    yaw += 0.5f * (x - last_x);
    pitch = fmaxf(-80, fminf(80, pitch + 0.5f * (y - last_y)));
    last_x = x;
    last_y = y;
    glutPostRedisplay();
}

static void animate(void)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    rotor = fmodf(rotor + (now - last_time) * 0.075f, 360);
    last_time = now;
    glutPostRedisplay();
}

static void key(unsigned char k, int x, int y)
{
    (void)x;
    (void)y;
    if (k == ' ') {
        spinning = !spinning;
        last_time = glutGet(GLUT_ELAPSED_TIME);
        glutIdleFunc(spinning ? animate : NULL);
    }
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(640, 480);
    glutCreateWindow("Windmill");
    glClearColor(0.08f, 0.14f, 0.20f, 1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    const GLfloat light[] = {-0.4f, 0.65f, 1, 0};
    glLightfv(GL_LIGHT0, GL_POSITION, light);
    glutDisplayFunc(draw);
    glutReshapeFunc(resize);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(key);
    glutMainLoop();
    return 0;
}
