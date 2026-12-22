#include <math.h>
#include "window.h"

#define PI 3.14159265358979323846
#define RING_STEPS 72
#define SECTION_STEPS 12

typedef struct {
    float yaw, pitch, distance;
    float phase, speed, separation;
    int running, exploded, dragging;
    double last_x, last_y;
} Scene;

static const Scene initial = { -16.0f, 19.0f, 8.5f, 28.0f, 80.0f, 0.0f, 1, 0, 0, 0.0, 0.0 };
static const GLfloat teal[] = { 0.11f, 0.67f, 0.63f };
static const GLfloat steel[] = { 0.55f, 0.65f, 0.79f };
static const GLfloat gold[] = { 1.0f, 0.63f, 0.17f };
static const GLfloat ivory[] = { 0.94f, 0.95f, 0.86f };
static const GLfloat dark[] = { 0.15f, 0.24f, 0.32f };

static float clampf(float value, float lo, float hi)
{
    return fminf(hi, fmaxf(lo, value));
}

/* A torus lies in the XY plane. Its bore is on the local Z axis. */
static void torusVertex(float radius, float tube, double u, double v)
{
    const double radial = radius + tube * cos(v);
    glNormal3d(cos(v) * cos(u), cos(v) * sin(u), sin(v));
    glVertex3d(radial * cos(u), radial * sin(u), tube * sin(v));
}

static void drawTorus(float radius, float tube, const GLfloat *color)
{
    glColor3fv(color);
    for (int i = 0; i < RING_STEPS; ++i) {
        const double a = 2.0 * PI * i / RING_STEPS;
        const double b = 2.0 * PI * (i + 1) / RING_STEPS;
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= SECTION_STEPS; ++j) {
            const double v = 2.0 * PI * j / SECTION_STEPS;
            torusVertex(radius, tube, b, v);
            torusVertex(radius, tube, a, v);
        }
        glEnd();
    }
}

static void drawCylinder(float radius, float half_length, const GLfloat *color)
{
    glColor3fv(color);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= RING_STEPS; ++i) {
        const double a = 2.0 * PI * i / RING_STEPS;
        const double x = cos(a), y = sin(a);
        glNormal3d(x, y, 0.0);
        glVertex3d(radius * x, radius * y, half_length);
        glVertex3d(radius * x, radius * y, -half_length);
    }
    glEnd();
    for (int face = -1; face <= 1; face += 2) {
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 0.0f, (float)face);
        glVertex3f(0.0f, 0.0f, half_length * face);
        for (int i = 0; i <= RING_STEPS; ++i) {
            const double a = face * 2.0 * PI * i / RING_STEPS;
            glVertex3d(radius * cos(a), radius * sin(a), half_length * face);
        }
        glEnd();
    }
}

static void drawRotor(float phase)
{
    glRotatef(phase, 0.0f, 0.0f, 1.0f);
    drawTorus(0.70f, 0.095f, gold);
    drawCylinder(0.22f, 0.13f, gold);
    drawCylinder(0.085f, 0.53f, ivory);

    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glRotatef(120.0f * i, 0.0f, 0.0f, 1.0f);
        glTranslatef(0.42f, 0.0f, 0.0f);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        drawCylinder(0.052f, 0.27f, gold);
        glPopMatrix();
    }
    /* One light-colored marker makes both direction and speed visible. */
    glPushMatrix();
    glTranslatef(0.70f, 0.0f, 0.0f);
    drawCylinder(0.078f, 0.098f, ivory);
    glPopMatrix();
}

static void drawAssembly(const Scene *scene)
{
    const float spread = scene->separation;
    glPushMatrix();
    glTranslatef(-1.58f * spread, 0.0f, 0.0f);
    drawTorus(1.43f, 0.085f, steel);
    for (int sign = -1; sign <= 1; sign += 2) {
        glPushMatrix();
        glTranslatef(0.0f, 1.30f * sign, 0.0f);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        drawCylinder(0.063f, 0.16f, dark);
        glPopMatrix();
    }
    glPopMatrix();

    glPushMatrix();
    glRotatef(-43.0f, 0.0f, 1.0f, 0.0f);
    drawTorus(1.10f, 0.072f, teal);
    for (int sign = -1; sign <= 1; sign += 2) {
        glPushMatrix();
        glTranslatef(0.0f, 1.10f * sign, 0.0f);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        drawCylinder(0.105f, 0.13f, teal);
        glPopMatrix();
    }
    glPopMatrix();

    glPushMatrix();
    glTranslatef(1.58f * spread, 0.0f, 0.0f);
    glRotatef(35.0f, 1.0f, 0.0f, 0.0f);
    drawRotor(scene->phase);
    glPopMatrix();
}

static void drawGrid(void)
{
    glDisable(GL_LIGHTING);
    glColor3f(0.17f, 0.25f, 0.33f);
    glBegin(GL_LINES);
    for (int i = -8; i <= 8; ++i) {
        const float p = i * 0.45f;
        glVertex3f(p, -1.55f, -3.6f);
        glVertex3f(p, -1.55f,  3.6f);
        glVertex3f(-3.6f, -1.55f, p);
        glVertex3f( 3.6f, -1.55f, p);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

static void myDisplay(GLFWwindow *window, const Scene *scene)
{
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    if (width == 0 || height == 0) return;

    glViewport(0, 0, width, height);
    glClearColor(0.045f, 0.075f, 0.115f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const double aspect = (double)width / height;
    const double half_height = 0.35 * fmax(1.0, 1.25 / aspect);
    const double half_width = half_height * aspect;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-half_width, half_width, -half_height, half_height, 1.0, 36.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    const GLfloat light[] = { -3.0f, 5.0f, 7.0f, 0.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light);
    glTranslatef(0.0f, 0.12f, -scene->distance);
    glRotatef(scene->pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(scene->yaw, 0.0f, 1.0f, 0.0f);

    drawGrid();
    drawAssembly(scene);
    glfwSwapBuffers(window);
}

static void updateTitle(GLFWwindow *window, const Scene *scene)
{
    char title[256];
    snprintf(title, sizeof(title),
        "Gyroscope | %s | %.1f rpm | %s | Drag / Wheel  Space  Up/Down  E  R",
        scene->running ? "Running" : "Paused", scene->speed / 6.0f,
        scene->exploded ? "Exploded" : "Assembled");
    glfwSetWindowTitle(window, title);
}

static void onKey(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    Scene *scene = glfwGetWindowUserPointer(window);
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    if (key == GLFW_KEY_UP || key == GLFW_KEY_DOWN) {
        const float step = key == GLFW_KEY_UP ? 30.0f : -30.0f;
        scene->speed = clampf(scene->speed + step, 20.0f, 440.0f);
    } else if (action == GLFW_PRESS) {
        switch (key) {
        case GLFW_KEY_SPACE: scene->running = !scene->running; break;
        case GLFW_KEY_E: scene->exploded = !scene->exploded; break;
        case GLFW_KEY_R: *scene = initial; break;
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
        default: return;
        }
    }
    updateTitle(window, scene);
}

static void onButton(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    Scene *scene = glfwGetWindowUserPointer(window);
    scene->dragging = (action == GLFW_PRESS);
    glfwGetCursorPos(window, &scene->last_x, &scene->last_y);
}

static void onCursor(GLFWwindow *window, double x, double y)
{
    Scene *scene = glfwGetWindowUserPointer(window);
    if (!scene->dragging) return;
    scene->yaw = (float)fmod(scene->yaw + (x - scene->last_x) * 0.38, 360.0);
    scene->pitch = clampf(scene->pitch + (float)(y - scene->last_y) * 0.38f, -70.0f, 70.0f);
    scene->last_x = x;
    scene->last_y = y;
}

static void onScroll(GLFWwindow *window, double x, double y)
{
    (void)x;
    Scene *scene = glfwGetWindowUserPointer(window);
    scene->distance = clampf(scene->distance * (float)pow(0.89, y), 4.8f, 16.0f);
}

static void update(Scene *scene, float dt)
{
    if (scene->running) scene->phase = (float)fmod(scene->phase + scene->speed * dt, 360.0);
    const float target = scene->exploded ? 1.0f : 0.0f;
    const float step = dt * 2.7f;
    scene->separation += clampf(target - scene->separation, -step, step);
}

int main(void)
{
    GLFWwindow *window = myInit(960, 660, "HW01 | Gyroscope");
    if (!window) return 1;
    Scene scene = initial;
    glfwSetWindowUserPointer(window, &scene);
    glfwSetKeyCallback(window, onKey);
    glfwSetMouseButtonCallback(window, onButton);
    glfwSetCursorPosCallback(window, onCursor);
    glfwSetScrollCallback(window, onScroll);
    updateTitle(window, &scene);

    const GLfloat ambient[] = { 0.34f, 0.34f, 0.38f, 1.0f };
    const GLfloat diffuse[] = { 0.82f, 0.81f, 0.78f, 1.0f };
    const GLfloat specular[] = { 0.43f, 0.43f, 0.43f, 1.0f };
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 32.0f);

    double last_time = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        update(&scene, (float)fmin(now - last_time, 0.05));
        last_time = now;
        myDisplay(window, &scene);
        glfwWaitEventsTimeout(1.0 / 60.0);
    }
    myClose(window);
    return 0;
}
