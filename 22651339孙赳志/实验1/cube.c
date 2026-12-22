#include <GLUT/glut.h>
#include <math.h>
#include <stdlib.h>

static float yaw = 28.0f;
static float pitch = 22.0f;
static float distance = 5.0f;
static int dragging = 0;
static int last_x = 0;
static int last_y = 0;
static int spinning = 1;
static int wireframe = 0;

static void draw_cube(void) {
    static const GLfloat vertices[8][3] = {
        {-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
        {-1, -1,  1}, {1, -1,  1}, {1, 1,  1}, {-1, 1,  1}
    };
    static const int faces[6][4] = {
        {4, 5, 6, 7}, {1, 0, 3, 2}, {0, 4, 7, 3},
        {5, 1, 2, 6}, {3, 7, 6, 2}, {0, 1, 5, 4}
    };
    static const GLfloat colors[6][3] = {
        {0.20f, 0.75f, 0.95f}, {0.22f, 0.42f, 0.82f},
        {0.55f, 0.35f, 0.88f}, {0.98f, 0.48f, 0.36f},
        {0.95f, 0.76f, 0.28f}, {0.23f, 0.73f, 0.55f}
    };
    for (int f = 0; f < 6; ++f) {
        glColor3fv(colors[f]);
        glBegin(GL_QUADS);
        for (int i = 0; i < 4; ++i) glVertex3fv(vertices[faces[f][i]]);
        glEnd();
    }
    if (wireframe) {
        glLineWidth(2.0f);
        glColor3f(0.04f, 0.07f, 0.12f);
        for (int f = 0; f < 6; ++f) {
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < 4; ++i) glVertex3fv(vertices[faces[f][i]]);
            glEnd();
        }
    }
}

static void display(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -distance);
    glRotatef(pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    draw_cube();
    glutSwapBuffers();
}

static void reshape(int width, int height) {
    if (height < 1) height = 1;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const double near_plane = 1.0;
    const double half_height = tan(45.0 * 3.141592653589793 / 360.0) * near_plane;
    const double half_width = half_height * (double)width / (double)height;
    glFrustum(-half_width, half_width, -half_height, half_height, near_plane, 30.0);
    glutPostRedisplay();
}

static void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        dragging = (state == GLUT_DOWN);
        last_x = x;
        last_y = y;
    }
    if (state == GLUT_DOWN && (button == 3 || button == 4)) {
        distance += button == 3 ? -0.3f : 0.3f;
        if (distance < 3.0f) distance = 3.0f;
        if (distance > 12.0f) distance = 12.0f;
        glutPostRedisplay();
    }
}

static void motion(int x, int y) {
    if (!dragging) return;
    yaw += (x - last_x) * 0.5f;
    pitch += (y - last_y) * 0.5f;
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    last_x = x;
    last_y = y;
    glutPostRedisplay();
}

static void keyboard(unsigned char key, int x, int y) {
    (void)x;
    (void)y;
    switch (key) {
        case 27: case 'q': case 'Q': exit(0); break;
        case ' ': spinning = !spinning; break;
        case 'w': case 'W': wireframe = !wireframe; break;
        case 'r': case 'R':
            yaw = 28.0f; pitch = 22.0f; distance = 5.0f;
            spinning = 1; wireframe = 0; break;
        case '+': case '=': distance -= 0.3f; break;
        case '-': distance += 0.3f; break;
        default: return;
    }
    if (distance < 3.0f) distance = 3.0f;
    if (distance > 12.0f) distance = 12.0f;
    glutPostRedisplay();
}

static void tick(int value) {
    (void)value;
    if (spinning && !dragging) {
        yaw += 0.35f;
        if (yaw >= 360.0f) yaw -= 360.0f;
        glutPostRedisplay();
    }
    glutTimerFunc(16, tick, 0);
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Experiment 1 - Interactive Cube");
    glClearColor(0.07f, 0.10f, 0.16f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, tick, 0);
    glutMainLoop();
    return 0;
}
