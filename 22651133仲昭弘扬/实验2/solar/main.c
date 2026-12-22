#include <windows.h>
#include <GLFW/glfw3.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>
#include <wchar.h>

static GLuint loadTexture(const wchar_t *name)
{
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return 0;
    wchar_t *file = wcsrchr(path, L'\\') + 1;
    if (wcscpy_s(file, MAX_PATH - (file - path), name)) return 0;

    HBITMAP image = LoadImageW(NULL, path, IMAGE_BITMAP, 0, 0,
                               LR_LOADFROMFILE | LR_CREATEDIBSECTION);
    if (!image) return 0;
    BITMAP data;
    if (!GetObject(image, sizeof(data), &data) || data.bmBitsPixel != 24) {
        DeleteObject(image);
        return 0;
    }

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, data.bmWidth, data.bmHeight,
                 0, GL_BGR_EXT, GL_UNSIGNED_BYTE, data.bmBits);
    DeleteObject(image);
    return texture;
}

typedef struct {
    const wchar_t *name;
    double radius, orbit, angle, speed;
    float red, green, blue;
    int texture;
    double x, y, z;
} Body;

enum { SUN, MERCURY, VENUS, EARTH, MARS, JUPITER, SATURN, URANUS, NEPTUNE, MOON };

static Body bodies[] = {
    {L"太阳",   .83, 0,   0,    0,    1,   1,   1,   0},
    {L"水星",   .19, 1.6, 2.6, .34,  .90, .81, .72, 2},
    {L"金星",   .29, 2.5, 4.7, .22,  1,   .76, .40, 3},
    {L"地球",   .36, 3.5, .22, .16,  1,   1,   1,   1},
    {L"火星",   .24, 4.5, 2.0, .13,  1,   .48, .30, 2},
    {L"木星",   .62, 5.7, 3.6, .09,  1,   1,   1,   4},
    {L"土星",   .50, 7.0, 5.5, .07,  1,   .87, .58, 3},
    {L"天王星", .39, 8.2, .92, .055, .52, .92, .94, 3},
    {L"海王星", .37, 9.3, 2.7, .04,  .31, .55, 1,   3},
    {L"月球",   .14, .68, .50, .86,  1,   1,   1,   2}
};

static int selected = -1;
static double halfWidth, halfHeight;

static double cursorX, cursorY;

static void moveCursor(GLFWwindow *window, double x, double y)
{
    cursorX = x;
    cursorY = y;
}

static void pick(GLFWwindow *window, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    int w, h;
    double x, y;
    glfwGetWindowSize(window, &w, &h);
    x = cursorX;
    y = cursorY;
    if (!w || !h) return;
    x = (2 * x / w - 1) * halfWidth;
    y = (1 - 2 * y / h) * halfHeight;

    selected = -1;
    double nearest = -20;
    for (int i = SUN; i <= MOON; i++) {
        Body *b = &bodies[i];
        double dx = x - b->x, dy = y - b->y;
        double depth = b->radius * b->radius - dx * dx - dy * dy;
        if (depth >= 0 && b->z + sqrt(depth) > nearest) {
            nearest = b->z + sqrt(depth);
            selected = i;
        }
    }
}

static void makeLabels(void)
{
    HDC dc = wglGetCurrentDC();
    HFONT font = CreateFontW(-20, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                            0, 0, NONANTIALIASED_QUALITY, 0, L"Microsoft YaHei");
    HGDIOBJ old = SelectObject(dc, font);
    for (int i = SUN; i <= MOON; i++) {
        for (int j = 0; bodies[i].name[j]; j++)
            wglUseFontBitmapsW(dc, bodies[i].name[j], 1, 1 + 3 * i + j);
    }
    SelectObject(dc, old);
    DeleteObject(font);
}

static void ellipse(double radius, double tilt)
{
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 160; i++) {
        double a = i * 6.283185 / 160;
        glVertex2d(radius * cos(a), radius * tilt * sin(a));
    }
    glEnd();
}

static void draw(GLUquadric *mesh, GLuint textures[], double time)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glColor3f(.16f, .19f, .24f);
    for (int i = MERCURY; i <= NEPTUNE; i++)
        ellipse(bodies[i].orbit, .56);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    for (int i = SUN; i <= MOON; i++) {
        Body *b = &bodies[i];
        double a = b->angle + time * b->speed;
        b->x = b->orbit * cos(a);
        b->y = b->orbit * .56 * sin(a);
        b->z = -b->orbit * .83 * sin(a);
        if (i == MOON) {
            b->x += bodies[EARTH].x;
            b->y = bodies[EARTH].y + b->orbit * sin(a);
            b->z = bodies[EARTH].z;
        }

        glPushMatrix();
        glTranslated(b->x, b->y, b->z);
        if (i == SATURN) {
            glDisable(GL_TEXTURE_2D);
            glDisable(GL_LIGHTING);
            glColor3f(.86f, .75f, .53f);
            glRotated(18, 0, 0, 1);
            glPushMatrix();
            glRotated(68, 1, 0, 0);
            gluDisk(mesh, .63, .84, 48, 1);
            glPopMatrix();
            glEnable(GL_TEXTURE_2D);
        }
        if (i != SUN) glEnable(GL_LIGHTING);
        glColor3f(b->red, b->green, b->blue);
        glBindTexture(GL_TEXTURE_2D, textures[b->texture]);
        glRotated(-90, 1, 0, 0);
        glRotated(i == JUPITER ? 7 * time : 15 * time, 0, 0, 1);
        gluSphere(mesh, b->radius, 36, 24);
        glPopMatrix();
    }
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    if (selected >= 0) {
        Body *b = &bodies[selected];
        glDisable(GL_DEPTH_TEST);
        glColor3f(1, 1, 1);
        glPushMatrix();
        glTranslated(b->x, b->y, 0);
        ellipse(b->radius + .07, 1);
        glPopMatrix();
        double offset = b->radius + .20;
        glRasterPos2d(b->x - .34, b->y > 4.5 ? b->y - offset - .32 : b->y + offset);
        for (int j = 0; b->name[j]; j++) glCallList(1 + selected * 3 + j);
    }
}

int main(void)
{
    if (!glfwInit()) return 1;
    GLFWwindow *window = glfwCreateWindow(1120, 650, "Solar System", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetCursorPosCallback(window, moveCursor);
    glfwGetCursorPos(window, &cursorX, &cursorY);
    glfwSetMouseButtonCallback(window, pick);
    makeLabels();
    glClearColor(.035f, .045f, .075f, 1);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    GLfloat sun[] = {0, 0, 0, 1};
    GLfloat ambient[] = {.34f, .34f, .34f, 1};
    glLightfv(GL_LIGHT0, GL_POSITION, sun);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);

    GLuint textures[] = {
        loadTexture(L"textures\\sun.bmp"), loadTexture(L"textures\\earth.bmp"),
        loadTexture(L"textures\\moon.bmp"), loadTexture(L"textures\\bands.bmp"), loadTexture(L"textures\\jupiter.bmp")
    };
    GLUquadric *mesh = gluNewQuadric();
    if (!mesh || !textures[0] || !textures[1] || !textures[2] || !textures[3] || !textures[4]) {
        fputs("Check the BMP files in textures.\n", stderr);
        glfwTerminate();
        return 1;
    }
    gluQuadricTexture(mesh, GL_TRUE);
    glfwSetTime(0);
    while (!glfwWindowShouldClose(window)) {
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        if (w && h) {
            halfHeight = fmax(6, 10.4 * h / w);
            halfWidth = halfHeight * w / h;
            glViewport(0, 0, w, h);
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            glOrtho(-halfWidth, halfWidth, -halfHeight, halfHeight, -15, 15);
            glMatrixMode(GL_MODELVIEW);
            draw(mesh, textures, glfwGetTime());
            glfwSwapBuffers(window);
        }
        glfwWaitEventsTimeout(1.0 / 60);
    }
    gluDeleteQuadric(mesh);
    glDeleteTextures(5, textures);
    glfwTerminate();
    return 0;
}
