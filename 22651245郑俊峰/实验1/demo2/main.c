#include "window.h"
#include <math.h>

enum { SIDE_COUNT = 6, RING_COUNT = 4 };
static const float ringHeight[RING_COUNT] = {-1.15f, -0.62f, 0.48f, 0.94f};
static const float ringRadius[RING_COUNT] = {0.36f, 0.85f, 0.73f, 0.42f};
static const GLfloat panels[][3] = {
    {0.11f, 0.45f, 0.57f},
    {0.17f, 0.53f, 0.78f},
    {0.13f, 0.64f, 0.61f},
    {0.16f, 0.43f, 0.67f},
    {0.12f, 0.53f, 0.59f},
    {0.14f, 0.39f, 0.56f}
};
static const GLfloat gold[] = {0.85f, 0.56f, 0.17f};
static const GLfloat base[] = {0.24f, 0.32f, 0.44f};

typedef struct {
    GLfloat x, y, z;
} Vertex;

typedef struct {
    float pitch, yaw, distance;
    BOOL wire;
} View;

static const View initialView = {20.0f, -14.0f, 4.9f, FALSE};
static View view;
static Vertex rings[RING_COUNT][SIDE_COUNT];

static void emitVertex(Vertex vertex)
{
    glVertex3f(vertex.x, vertex.y, vertex.z);
}

static void setFaceNormal(Vertex a, Vertex b, Vertex c)
{
    Vertex u = {b.x - a.x, b.y - a.y, b.z - a.z};
    Vertex v = {c.x - a.x, c.y - a.y, c.z - a.z};
    Vertex n = {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z,
                u.x * v.y - u.y * v.x};
    float length = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
    glNormal3f(n.x / length, n.y / length, n.z / length);
}

static void drawBeacon(BOOL wire)
{
    const Vertex tip = {0.0f, 1.33f, 0.0f};
    glBegin(GL_QUADS);
    for (int ring = 0; ring < RING_COUNT - 1; ++ring) {
        for (int side = 0; side < SIDE_COUNT; ++side) {
            int next = (side + 1) % SIDE_COUNT;
            Vertex a = rings[ring][side];
            Vertex b = rings[ring + 1][side];
            Vertex c = rings[ring + 1][next];
            Vertex d = rings[ring][next];
            if (!wire) {
                glColor3fv(ring == 1 ? panels[side] : ring == 0 ? base : gold);
            }
            setFaceNormal(a, b, c);
            emitVertex(a);
            emitVertex(b);
            emitVertex(c);
            emitVertex(d);
        }
    }
    glEnd();

    if (!wire) {
        glColor3fv(gold);
    }
    glBegin(GL_TRIANGLES);
    for (int side = 0; side < SIDE_COUNT; ++side) {
        Vertex a = rings[RING_COUNT - 1][side];
        Vertex b = rings[RING_COUNT - 1][(side + 1) % SIDE_COUNT];
        setFaceNormal(a, tip, b);
        emitVertex(a);
        emitVertex(tip);
        emitVertex(b);
    }
    glEnd();

    if (!wire) {
        glColor3fv(base);
    }
    glNormal3f(0.0f, -1.0f, 0.0f);
    glBegin(GL_POLYGON);
    for (int side = 0; side < SIDE_COUNT; ++side) {
        emitVertex(rings[0][side]);
    }
    glEnd();
}

static void myInit(void)
{
    for (int ring = 0; ring < RING_COUNT; ++ring) {
        for (int side = 0; side < SIDE_COUNT; ++side) {
            float angle = (side + 0.5f) * (6.28318530718f / SIDE_COUNT);
            rings[ring][side] = (Vertex){ringRadius[ring] * cosf(angle),
                                       ringHeight[ring], ringRadius[ring] * sinf(angle)};
        }
    }

    view = initialView;
    glClearColor(0.055f, 0.075f, 0.115f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glShadeModel(GL_FLAT);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    const GLfloat ambient[] = {0.28f, 0.28f, 0.28f, 1.0f};
    const GLfloat diffuse[] = {0.83f, 0.83f, 0.83f, 1.0f};
    const GLfloat direction[] = {-0.45f, 0.65f, 0.70f, 0.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glLightfv(GL_LIGHT0, GL_POSITION, direction);
}

static void myDisplay(int width, int height)
{
    double aspect = (double)width / height;
    double halfHeight = 0.40;
    double halfWidth = halfHeight * aspect;
    if (aspect < 1.0) {
        halfWidth = halfHeight;
        halfHeight /= aspect;
    }

    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-halfWidth, halfWidth, -halfHeight, halfHeight, 1.0, 30.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -view.distance);
    glRotatef(view.pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(view.yaw, 0.0f, 1.0f, 0.0f);

    if (view.wire) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);
    }
    drawBeacon(FALSE);
    if (view.wire) {
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDisable(GL_LIGHTING);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glColor3f(0.92f, 0.97f, 1.0f);
        drawBeacon(TRUE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
        glEnable(GL_LIGHTING);
    }
}

static void drag(int dx, int dy)
{
    view.yaw = fmodf(view.yaw + dx * 0.45f, 360.0f);
    view.pitch = fmaxf(-85.0f, fminf(85.0f, view.pitch + dy * 0.45f));
}

static void scroll(int delta)
{
    float factor = powf(0.9f, (float)delta / WHEEL_DELTA);
    view.distance = fmaxf(3.5f, fminf(11.0f, view.distance * factor));
}

static void key(WPARAM pressed)
{
    if (pressed == 'W') {
        view.wire = !view.wire;
    } else if (pressed == 'R') {
        view = initialView;
    }
}

int main(void)
{
    const Scene scene = {myInit, myDisplay, drag, scroll, key};
    return runWindow(L"Lab 1 | Hexagonal Beacon  (Drag / Wheel / W / R)", 720, 560, &scene);
}
