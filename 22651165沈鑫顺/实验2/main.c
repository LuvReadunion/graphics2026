#include "resources.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.141592653589793
#define TAU (2.0 * PI)
#define UNIT0 0x84C0

enum { SUN, EARTH, MOON, NIGHT, CLOUDS, LABELS, MAP_COUNT };
enum { ORBIT, SOLAR, LUNAR };
typedef struct { double x, y, z; } Vec;
typedef struct { Vec world, eye; double radius, spin; } Body;
typedef struct {
    int mode, selected, paused, closeup, lighting, textured, shadows;
    double year, month, time, yaw, pitch, zoom;
    int pressed, dragging;
    double startX, startY, lastX, lastY;
} State;

static State state;
static Body bodies[3];
static GLuint maps[MAP_COUNT], program, mesh;
static int width, height;
static double pixels;
static Vec center;
static const double orbitRadius = 5.8, moonRadius = 1.58;
static const Vec solarCenter = {-3.2, 0, 0};

static double clamp(double x, double lo, double hi)
{
    return x < lo ? lo : x > hi ? hi : x;
}

static void preset(int mode)
{
    state = (State){0};
    state.mode = mode;
    state.lighting = state.textured = state.shadows = 1;
    state.selected = mode == LUNAR ? MOON : EARTH;
    state.zoom = 1;
    state.paused = mode != ORBIT;
    state.pitch = mode == ORBIT ? 0.36 : 0.18;
    state.yaw = mode == ORBIT ? 0.27 : 0.68;
    state.month = mode == SOLAR ? PI : mode == LUNAR ? 0 : 0.72;
    state.closeup = mode != ORBIT;
}

static void advance(double dt)
{
    if (state.paused) return;
    state.time += dt;
    state.year = fmod(state.year + dt * 0.048, TAU);
    state.month = fmod(state.month + dt * 0.31, TAU);
}

static Vec orbit(Vec origin, double distance, double angle)
{
    return (Vec){origin.x + distance * cos(angle), origin.y, origin.z + distance * sin(angle)};
}

/* The orthographic camera uses the same rotations for drawing and picking. */
static Vec eyePosition(Vec p)
{
    double x = p.x - center.x, y = p.y - center.y, z = p.z - center.z;
    double depth = z * cos(state.yaw) - x * sin(state.yaw);
    return (Vec){x * cos(state.yaw) + z * sin(state.yaw),
                 y * cos(state.pitch) - depth * sin(state.pitch),
                 y * sin(state.pitch) + depth * cos(state.pitch)};
}

static void placeBodies(void)
{
    Vec earth = orbit(solarCenter, orbitRadius, state.year);
    Vec moon = orbit(earth, moonRadius, state.month);
    bodies[SUN] = (Body){solarCenter, {0}, 1.02, state.time * 3};
    bodies[EARTH] = (Body){earth, {0}, 0.77, -132 + state.time * 13};
    bodies[MOON] = (Body){moon, {0}, 0.32, -state.month * 180 / PI};
    if (state.closeup) {
        center = bodies[state.selected].world;
        pixels = fmin(width / 4.65, height / 3.75) * state.zoom;
    } else {
        // Follow the midpoint of Sun and Earth as the system revolves.
        center = orbit(solarCenter, orbitRadius * 0.55, state.year);
        pixels = fmin(width / 10.2, height / 6.1) * state.zoom;
    }
    for (int i = 0; i < 3; ++i) bodies[i].eye = eyePosition(bodies[i].world);
}

static int pick(double x, double y)
{
    int hit = -1;
    double nearest = -1e9;
    for (int i = 0; i < 3; ++i) {
        Body b = bodies[i];
        double dx = (x - width * 0.5) / pixels - b.eye.x;
        double dy = (height * 0.5 - y) / pixels - b.eye.y;
        double remaining = b.radius * b.radius - dx * dx - dy * dy;
        if (remaining < 0) continue;
        double front = b.eye.z + sqrt(remaining);
        if (front > nearest) { nearest = front; hit = i; }
    }
    return hit;
}

static void mouseButton(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (action == GLFW_PRESS) {
        state.pressed = 1;
        state.dragging = 0;
        state.startX = state.lastX = x;
        state.startY = state.lastY = y;
    } else {
        int w, h;
        glfwGetWindowSize(window, &w, &h);
        if (state.pressed && !state.dragging && w > 0 && h > 0 && pixels > 0) {
            int hit = pick(x * width / w, y * height / h);
            if (hit >= 0) state.selected = hit;
        }
        state.pressed = 0;
    }
}

static void drag(GLFWwindow *window, double x, double y)
{
    (void)window;
    if (!state.pressed) return;
    if (hypot(x - state.startX, y - state.startY) > 4) state.dragging = 1;
    if (state.dragging) {
        state.yaw += (x - state.lastX) * 0.006;
        state.pitch = clamp(state.pitch + (y - state.lastY) * 0.006, -1.45, 1.45);
        state.lastX = x;
        state.lastY = y;
    }
}

static void scroll(GLFWwindow *window, double x, double y)
{
    (void)window; (void)x;
    state.zoom = clamp(state.zoom * pow(1.12, y), 0.4, 3.0);
}

static void key(GLFWwindow *window, int code, int scancode, int action, int mods)
{
    (void)scancode; (void)mods;
    if (action == GLFW_RELEASE) return;
    if (code == GLFW_KEY_LEFT || code == GLFW_KEY_RIGHT) {
        state.month += (code == GLFW_KEY_LEFT ? -1 : 1) * PI / 90;
        state.paused = 1;
        return;
    }
    if (action != GLFW_PRESS) return;
    switch (code) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, 1); break;
        case GLFW_KEY_R:
        case GLFW_KEY_1: preset(ORBIT); break;
        case GLFW_KEY_2: preset(SOLAR); break;
        case GLFW_KEY_3: preset(LUNAR); break;
        case GLFW_KEY_SPACE: state.paused = !state.paused; break;
        case GLFW_KEY_L: state.lighting = !state.lighting; break;
        case GLFW_KEY_T: state.textured = !state.textured; break;
        case GLFW_KEY_S: state.shadows = !state.shadows; break;
        case GLFW_KEY_F: state.closeup = !state.closeup; state.zoom = 1; break;
    }
}

static GLuint createSphere(void)
{
    const int rows = 64, cols = 128;
    GLuint list = glGenLists(1);
    if (!list) return 0;
    glNewList(list, GL_COMPILE);
    for (int j = 0; j < rows; ++j) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= cols; ++i) {
            double u = (double)i / cols, longitude = (u - 0.5) * TAU;
            for (int k = 1; k >= 0; --k) {
                double v = (double)(j + k) / rows, latitude = (v - 0.5) * PI;
                double x = cos(latitude) * sin(longitude);
                double y = sin(latitude), z = cos(latitude) * cos(longitude);
                glTexCoord2d(u, v);
                glNormal3d(x, y, z);
                glVertex3d(x, y, z);
            }
        }
        glEnd();
    }
    glEndList();
    return list;
}

static void uniformVec(const char *name, Vec p)
{
    gpu.Uniform3f(gpu.GetUniformLocation(program, name), (float)p.x, (float)p.y, (float)p.z);
}

static void drawBodies(void)
{
    gpu.UseProgram(program);
    gpu.Uniform1i(gpu.GetUniformLocation(program, "lighting"), state.lighting);
    gpu.Uniform1i(gpu.GetUniformLocation(program, "textured"), state.textured);
    gpu.Uniform1i(gpu.GetUniformLocation(program, "shadows"), state.shadows);
    gpu.Uniform1f(gpu.GetUniformLocation(program, "drift"), (float)fmod(state.time * 0.005, 1));
    uniformVec("sun", bodies[SUN].eye);
    gpu.Uniform1f(gpu.GetUniformLocation(program, "sunRadius"), (float)bodies[SUN].radius);
    for (int i = 0; i < 3; ++i) {
        Body b = bodies[i];
        Body blocker = bodies[i == EARTH ? MOON : EARTH];
        uniformVec("blocker", blocker.eye);
        gpu.Uniform1f(gpu.GetUniformLocation(program, "blockerRadius"), (float)blocker.radius);
        gpu.Uniform1i(gpu.GetUniformLocation(program, "body"), i);
        glBindTexture(GL_TEXTURE_2D, maps[i]);
        glPushMatrix();
        glTranslated(b.world.x, b.world.y, b.world.z);
        if (i == EARTH) glRotated(-23.4, 0, 0, 1);
        glRotated(b.spin, 0, 1, 0);
        glScaled(b.radius, b.radius, b.radius);
        glCallList(mesh);
        glPopMatrix();
    }
    gpu.UseProgram(0);
}

static void drawOrbit(Vec origin, double radius)
{
    glColor4f(0.38f, 0.65f, 0.85f, 0.30f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 256; ++i) {
        Vec p = orbit(origin, radius, TAU * i / 256);
        glVertex3d(p.x, p.y, p.z);
    }
    glEnd();
}

static void screenSpace(void)
{
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void background(void)
{
    screenSpace();
    glBegin(GL_QUADS);
    glColor3ub(4, 10, 24); glVertex2i(0, 0); glVertex2i(width, 0);
    glColor3ub(11, 24, 45); glVertex2i(width, height); glVertex2i(0, height);
    glEnd();
    unsigned seed = 137;
    glBegin(GL_POINTS);
    for (int i = 0; i < 1250; ++i) {
        seed = 1664525u * seed + 1013904223u;
        int x = (int)((seed >> 8) % width);
        seed = 1664525u * seed + 1013904223u;
        int y = (int)((seed >> 8) % height);
        glColor4ub(207, 229, 255, (unsigned char)(35 + seed % 180));
        glVertex2i(x, y);
    }
    glEnd();
    Body sun = bodies[SUN];
    double x = width * 0.5 + pixels * sun.eye.x;
    double y = height * 0.5 - pixels * sun.eye.y;
    glBegin(GL_TRIANGLE_FAN);
    glColor4ub(255, 146, 44, 190); glVertex2d(x, y);
    glColor4ub(247, 84, 16, 0);
    for (int i = 0; i <= 128; ++i) {
        double a = TAU * i / 128, r = sun.radius * pixels * 1.72;
        glVertex2d(x + r * cos(a), y + r * sin(a));
    }
    glEnd();
}

static void rect(int x, int y, int w, int h)
{
    glBegin(GL_QUADS);
    glVertex2i(x, y); glVertex2i(x+w, y); glVertex2i(x+w, y+h); glVertex2i(x, y+h);
    glEnd();
}

/* The RGB text atlas stores white glyphs on black. Additive blending uses
   the glyph intensity as coverage and leaves black pixels transparent. */
static void text(int row, int x, int y, int active)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, maps[LABELS]);
    glBlendFunc(GL_ONE, GL_ONE);
    if (active) glColor3ub(102, 222, 216); else glColor3ub(203, 213, 231);
    double v = 1.0 - row / 18.0, bottom = 1.0 - (row+1) / 18.0;
    glBegin(GL_QUADS);
    glTexCoord2d(0, v); glVertex2i(x, y);
    glTexCoord2d(1, v); glVertex2i(x+320, y);
    glTexCoord2d(1, bottom); glVertex2i(x+320, y+32);
    glTexCoord2d(0, bottom); glVertex2i(x, y+32);
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);
}

static void overlay(void)
{
    screenSpace();
    Body selected = bodies[state.selected];
    double x = width * 0.5 + selected.eye.x * pixels;
    double y = height * 0.5 - selected.eye.y * pixels;
    double r = selected.radius * pixels + 7;
    glColor4ub(106, 234, 224, 200);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 160; ++i) glVertex2d(x+r*cos(TAU*i/160), y+r*sin(TAU*i/160));
    glEnd();
    glColor4ub(6, 13, 27, 228);
    rect(0, 0, width, 68);
    rect(0, height-75, width, 75);
    text(0, 24, 16, 0);
    text(1+state.selected, 185, 17, 1);
    text(4, width-319, 17, state.mode==ORBIT);
    text(5, width-195, 17, state.mode==SOLAR);
    text(6, width-100, 17, state.mode==LUNAR);
    text(15, 24, height-69, 0);
    text(16, 24, height-38, 0);
    text(state.paused ? 8 : 7, width-360, height-69, 0);
    text(state.closeup ? 10 : 9, width-227, height-69, 0);
    text(11, width-110, height-69, 0);
    text(12, width-360, height-38, state.lighting);
    text(13, width-227, height-38, state.textured);
    text(14, width-110, height-38, state.shadows && state.lighting);
    text(17, 24, 75, 0);
}

static void render(GLFWwindow *window)
{
    glfwGetFramebufferSize(window, &width, &height);
    if (width <= 0 || height <= 0) return;
    placeBodies();
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    background();
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double w = width / (2*pixels), h = height / (2*pixels);
    glOrtho(-w, w, -h, h, -30, 30);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotated(state.pitch * 180 / PI, 1, 0, 0);
    glRotated(state.yaw * 180 / PI, 0, 1, 0);
    glTranslated(-center.x, -center.y, -center.z);
    drawOrbit(solarCenter, orbitRadius);
    drawOrbit(bodies[EARTH].world, moonRadius);
    drawBodies();
    overlay();
}

static int initScene(void)
{
    if (!loadGL()) return 0;
    program = loadProgram();
    if (!program) return 0;
    const char *paths[] = {"assets/sun.bmp", "assets/earth.bmp", "assets/moon.bmp",
                           "assets/night.bmp", "assets/clouds.bmp", "assets/labels.bmp"};
    for (int i = 0; i < MAP_COUNT; ++i) {
        maps[i] = loadBitmap(paths[i]);
        if (!maps[i]) return 0;
    }
    gpu.UseProgram(program);
    gpu.Uniform1i(gpu.GetUniformLocation(program, "surfaceMap"), 0);
    gpu.Uniform1i(gpu.GetUniformLocation(program, "nightMap"), 1);
    gpu.Uniform1i(gpu.GetUniformLocation(program, "cloudMap"), 2);
    gpu.ActiveTexture(UNIT0 + 1);
    glBindTexture(GL_TEXTURE_2D, maps[NIGHT]);
    gpu.ActiveTexture(UNIT0 + 2);
    glBindTexture(GL_TEXTURE_2D, maps[CLOUDS]);
    gpu.ActiveTexture(UNIT0);
    gpu.UseProgram(0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    mesh = createSphere();
    preset(ORBIT);
    return mesh && glGetError() == GL_NO_ERROR;
}

static void onError(int code, const char *message)
{
    fprintf(stderr, "GLFW %d: %s\n", code, message);
}

int main(int argc, char **argv)
{
    if (argc) useDataDirectory(argv[0]);
    glfwSetErrorCallback(onError);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow *window = glfwCreateWindow(1152, 720, "Eclipse Lab | Sun, Earth and Moon", NULL, NULL);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetWindowSizeLimits(window, 700, 450, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwSetKeyCallback(window, key);
    glfwSetCursorPosCallback(window, drag);
    glfwSetMouseButtonCallback(window, mouseButton);
    glfwSetScrollCallback(window, scroll);
    int ready = initScene();
    double last = glfwGetTime();
    while (ready && !glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        advance(fmin(now - last, 0.1));
        last = now;
        render(window);
        glfwSwapBuffers(window);
        if (state.paused || glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
            glfwWaitEvents();
            last = glfwGetTime();
        } else {
            glfwPollEvents();
        }
    }
    if (mesh) glDeleteLists(mesh, 1);
    glDeleteTextures(MAP_COUNT, maps);
    if (program) gpu.DeleteProgram(program);
    glfwDestroyWindow(window);
    glfwTerminate();
    return ready ? 0 : 1;
}
