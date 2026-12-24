#include "solar.h"
#include <math.h>
#include <stdlib.h>

#define PI 3.14159265f
#define RAD (PI / 180.0f)
#define EARTH_ORBIT 6.8f
#define MOON_ORBIT 2.64f

enum { SLICES = 128, STACKS = 64, STARS = 2100 };
typedef struct {
    Vec3 position;
    float u, v;
} Vertex;

static const float radius[BODY_COUNT] = {2.02f, 1.26f, 0.49f};
static const View start = {0.0f, -23.0f, 1.0f, 0.0, EARTH, FALSE, TRUE, TRUE, TRUE};
static View view;
static Vertex sphere[STACKS + 1][SLICES + 1];
static GLushort strip[(SLICES + 1) * 2];
static Vec3 stars[STARS];
static Vec3 center[BODY_COUNT];
static float unitsPerPixel;

static void createSphere(void)
{
    // Two adjacent rings form one triangle strip. The seam has separate u=0 and u=1 vertices.
    for (int i = 0; i <= SLICES; ++i) {
        strip[2 * i] = (GLushort)i;
        strip[2 * i + 1] = (GLushort)(i + SLICES + 1);
    }
    for (int j = 0; j <= STACKS; ++j) {
        float v = (float)j / STACKS;
        float latitude = (0.5f - v) * PI;
        for (int i = 0; i <= SLICES; ++i) {
            float u = (float)i / SLICES;
            float longitude = (u - 0.5f) * 2 * PI;
            sphere[j][i] = (Vertex){
                {cosf(latitude) * sinf(longitude), sinf(latitude), cosf(latitude) * cosf(longitude)},
                u, v
            };
        }
    }
}

static void drawSphere(void)
{
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    for (int j = 0; j < STACKS; ++j) {
        const Vertex *row = sphere[j];
        glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &row->position);
        glNormalPointer(GL_FLOAT, sizeof(Vertex), &row->position);
        glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex), &row->u);
        glDrawElements(GL_TRIANGLE_STRIP, 2 * (SLICES + 1), GL_UNSIGNED_SHORT, strip);
    }
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

static Vec3 orbit(float distance, float angle, float tilt)
{
    float z = distance * sinf(angle);
    return (Vec3){distance * cosf(angle), z * sinf(tilt), z * cosf(tilt)};
}

static void drawOrbit(float distance, float tilt, float alpha)
{
    glColor4f(0.64f, 0.75f, 0.9f, alpha);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; ++i) {
        Vec3 p = orbit(distance, i * RAD, tilt);
        glVertex3f(p.x, p.y, p.z);
    }
    glEnd();
}

static void drawSky(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glBegin(GL_QUADS);
    glColor3ub(3, 7, 15);
    glVertex2f(-1, -1);
    glVertex2f(1, -1);
    glColor3ub(10, 18, 34);
    glVertex2f(1, 1);
    glVertex2f(-1, 1);
    glEnd();

    for (int group = 0; group < 3; ++group) {
        glPointSize(1.0f + group * 0.55f);
        glBegin(GL_POINTS);
        for (int i = 0; i < STARS; ++i) {
            Vec3 star = stars[i];
            int size = star.z > 0.987f ? 2 : star.z > 0.90f ? 1 : 0;
            if (size != group) continue;
            glColor4f(0.79f, 0.87f, 1.0f, 0.14f + 0.76f * powf(star.z, 3));
            glVertex2f(star.x, star.y);
        }
        glEnd();
    }
    glPointSize(1);
    glEnable(GL_DEPTH_TEST);
}

static void drawCorona(void)
{
    glPushMatrix();
    glLoadIdentity();
    glTranslatef(center[SUN].x, center[SUN].y, center[SUN].z);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int ring = 0; ring < 36; ++ring) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int i = 0; i <= 180; ++i) {
            float angle = i * 2 * RAD;
            for (int k = 0; k <= 1; ++k) {
                float t = (ring + k) / 36.0f;
                float d = t * t * 1.85f;
                float r = radius[SUN] * (0.999f + d);
                float glow = 0.58f * expf(-24.0f * d) + 0.32f * expf(-3.6f * d);
                glColor4f(1.0f, 0.38f + 0.27f * expf(-28.0f * d), 0.09f, glow);
                glVertex2f(r * cosf(angle), r * sinf(angle));
            }
        }
        glEnd();
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPopMatrix();
}

static Vec3 transformPoint(const GLfloat matrix[16], Vec3 point)
{
    return (Vec3){
        matrix[0] * point.x + matrix[4] * point.y + matrix[8] * point.z + matrix[12],
        matrix[1] * point.x + matrix[5] * point.y + matrix[9] * point.z + matrix[13],
        matrix[2] * point.x + matrix[6] * point.y + matrix[10] * point.z + matrix[14]
    };
}

BOOL myInit(void)
{
    view = start;
    createSphere();
    srand(42);
    for (int i = 0; i < STARS; ++i) {
        stars[i] = (Vec3){rand() * (2.0f / RAND_MAX) - 1.0f,
                          rand() * (2.0f / RAND_MAX) - 1.0f,
                          rand() / (float)RAND_MAX};
    }
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return loadResources() && initHud();
}

void myClose(void)
{
    freeHud();
    freeResources();
}

void myDisplay(int width, int height)
{
    const float time = (float)view.time;
    Vec3 earth = orbit(EARTH_ORBIT, -0.40f - time * 0.085f, 0);
    Vec3 satellite = orbit(MOON_ORBIT, 0.80f - time * 0.49f, 14 * RAD);
    Vec3 world[BODY_COUNT] = {{0, 0, 0}, earth,
        {earth.x + satellite.x, earth.y + satellite.y, earth.z + satellite.z}};

    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawSky();

    unitsPerPixel = fmaxf(13.8f / width, 8.35f / height) / view.zoom;
    float halfWidth = width * 0.5f * unitsPerPixel;
    float halfHeight = height * 0.5f * unitsPerPixel;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-halfWidth, halfWidth, -halfHeight, halfHeight, -20, 20);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(view.pitch, 1, 0, 0);
    glRotatef(view.yaw, 0, 1, 0);
    glTranslatef(-earth.x * 0.56f, 0, -earth.z * 0.56f);
    GLfloat camera[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, camera);
    for (int i = 0; i < BODY_COUNT; ++i) center[i] = transformPoint(camera, world[i]);

    // Treat the orbit curves as guides behind the shaded surfaces.
    glDepthMask(GL_FALSE);
    if (view.orbits) {
        glEnable(GL_LINE_SMOOTH);
        drawOrbit(EARTH_ORBIT, 0, 0.32f);
        glPushMatrix();
        glTranslatef(earth.x, earth.y, earth.z);
        drawOrbit(MOON_ORBIT, 14 * RAD, 0.43f);
        glPopMatrix();
        glDisable(GL_LINE_SMOOTH);
    }
    drawCorona();
    glDepthMask(GL_TRUE);

    const float rotation[BODY_COUNT] = {time * 3.0f, -51.0f + time * 18.0f, time * 28.0f};
    glEnable(GL_CULL_FACE);
    beginBodies(center[SUN], &view);
    for (int i = 0; i < BODY_COUNT; ++i) {
        glPushMatrix();
        glTranslatef(world[i].x, world[i].y, world[i].z);
        if (i == EARTH) glRotatef(23.4f, 0.94f, 0, -0.34f);
        glRotatef(rotation[i], 0, 1, 0);
        glScalef(radius[i], radius[i], radius[i]);
        bindBody((enum Body)i);
        drawSphere();
        glPopMatrix();
    }
    endBodies();
    glDisable(GL_CULL_FACE);

    int selected = view.selected;
    float labelX = width * 0.5f + center[selected].x / unitsPerPixel;
    float labelY = height * 0.5f - center[selected].y / unitsPerPixel;
    drawHud(width, height, &view, labelX, labelY, radius[selected] / unitsPerPixel);
}

void pick(int x, int y, int width, int height)
{
    // Orthographic rays point along -Z. The largest front-surface Z wins at an overlap.
    float px = (x + 0.5f - width * 0.5f) * unitsPerPixel;
    float py = (height * 0.5f - y - 0.5f) * unitsPerPixel;
    float nearest = -20.0f;
    for (int i = 0; i < BODY_COUNT; ++i) {
        float dx = px - center[i].x;
        float dy = py - center[i].y;
        float discriminant = radius[i] * radius[i] - dx * dx - dy * dy;
        if (discriminant < 0) continue;
        float z = center[i].z + sqrtf(discriminant);
        if (z > nearest) {
            nearest = z;
            view.selected = i;
        }
    }
}

void drag(int dx, int dy)
{
    view.yaw = fmodf(view.yaw + 0.32f * dx, 360.0f);
    view.pitch = fmaxf(-85.0f, fminf(85.0f, view.pitch + 0.32f * dy));
}

void scroll(int delta)
{
    float factor = powf(1.10f, (float)delta / WHEEL_DELTA);
    view.zoom = fmaxf(0.55f, fminf(2.2f, view.zoom * factor));
}

void key(WPARAM pressed)
{
    switch (pressed) {
    case VK_SPACE: view.playing = !view.playing; break;
    case 'L': view.lighting = !view.lighting; break;
    case 'T': view.textured = !view.textured; break;
    case 'O': view.orbits = !view.orbits; break;
    case 'R': view = start; break;
    }
}

BOOL isPlaying(void)
{
    return view.playing;
}

void advance(double seconds)
{
    if (view.playing) view.time += seconds;
}
