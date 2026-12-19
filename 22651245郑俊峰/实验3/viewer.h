#ifndef VIEWER_H
#define VIEWER_H

#include <windows.h>
#include <GL/gl.h>
#include <math.h>
#include <stdint.h>

typedef struct { float x, y, z; } Vec3;
typedef struct { Vec3 position, normal; GLfloat color[4]; } Vertex;
typedef struct {
    Vertex *vertices;
    int count, positions;
    float floor;
} Mesh;

typedef struct {
    float yaw, pitch, distance, panX, panY;
    Vec3 eye;
    BOOL walk, lights[3], wire;
} View;

static inline Vec3 add(Vec3 a, Vec3 b)
{
    return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}
static inline Vec3 scale(Vec3 a, float s)
{
    return (Vec3){a.x * s, a.y * s, a.z * s};
}
static inline Vec3 sub(Vec3 a, Vec3 b) { return add(a, scale(b, -1)); }
static inline float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static inline Vec3 unit(Vec3 a)
{
    float length = sqrtf(dot(a, a));
    return length > 0 ? scale(a, 1 / length) : (Vec3){0};
}

BOOL loadObj(const wchar_t *path, Mesh *mesh, wchar_t error[256]);
BOOL assetPath(wchar_t *path, size_t capacity, const wchar_t *name);
BOOL initShader(void);
void freeShader(void);
void buildShadow(const Mesh *mesh);
void beginShader(const View *view, Vec3 eye, BOOL floor);
void endShader(void);
void drawMesh(const Mesh *mesh);

BOOL makeHud(const wchar_t *filename, const Mesh *mesh);
void drawHud(int width, int height, const View *view);
void freeHud(void);

BOOL myInit(void);
BOOL openModel(const wchar_t *filename, wchar_t error[256]);
void myDisplay(int width, int height);
void myClose(void);
void key(WPARAM code);
void drag(int dx, int dy, BOOL pan, int height);
void zoom(float steps);
BOOL moveEye(const BOOL keys[256], float seconds);

#endif
