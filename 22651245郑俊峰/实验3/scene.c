#include "viewer.h"
#include <stdlib.h>

#define DEG 0.01745329252f
#define HALF_FOV 0.325f

static Mesh model;
static View view, savedOrbit, initialView;
static float projectionScale = HALF_FOV;
static const View start = {
    .yaw = 32, .pitch = 13, .distance = 3.02f, .panY = 0.076f,
    .lights = {TRUE, TRUE, TRUE}
};

static Vec3 rightAxis(void)
{
    return (Vec3){cosf(view.yaw * DEG), 0, -sinf(view.yaw * DEG)};
}

static Vec3 backAxis(void)
{
    float s = sinf(view.yaw * DEG), c = cosf(view.yaw * DEG);
    float p = view.pitch * DEG;
    return (Vec3){s * cosf(p), sinf(p), c * cosf(p)};
}

static Vec3 cameraPosition(void)
{
    if (view.walk) return view.eye;
    Vec3 right = rightAxis(), back = backAxis();
    Vec3 up = {right.z * back.y, cosf(view.pitch * DEG), -right.x * back.y};
    Vec3 offset = add(scale(right, view.panX), scale(up, view.panY));
    return sub(scale(back, view.distance), offset);
}

BOOL openModel(const wchar_t *filename, wchar_t error[256])
{
    const wchar_t *ext = wcsrchr(filename, L'.');
    if (!ext || _wcsicmp(ext, L".obj")) {
        wcscpy_s(error, 256, L"请选择 Wavefront OBJ 文件。");
        return FALSE;
    }
    Mesh next = {0};
    if (!loadObj(filename, &next, error)) return FALSE;
    if (!makeHud(filename, &next)) {
        free(next.vertices);
        wcscpy_s(error, 256, L"无法创建模型标注。");
        return FALSE;
    }
    free(model.vertices);
    model = next;
    initialView = start;
    // A normalized sphere fits even in a portrait viewport at this distance.
    initialView.distance = 3.55f;
    initialView.panY = 0;
    view = initialView;
    buildShadow(&model);
    return TRUE;
}

BOOL myInit(void)
{
    if (!initShader()) {
        MessageBoxW(NULL, L"请检查 OpenGL 3.0 兼容功能和着色器文件。", L"初始化失败", MB_ICONERROR);
        return FALSE;
    }
    wchar_t path[1024], error[256] = L"模型路径过长。";
    if (!assetPath(path, 1024, L"models\\pavilion.obj") || !openModel(path, error)) {
        MessageBoxW(NULL, error, L"示例模型加载失败", MB_ICONERROR);
        return FALSE;
    }
    // Tighter framing for the tall, narrow default pavilion.
    initialView = start;
    view = initialView;
    return TRUE;
}

void myClose(void)
{
    free(model.vertices);
    freeHud();
    freeShader();
}

void drawMesh(const Mesh *mesh)
{
    const Vertex *v = mesh->vertices;
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &v->position);
    glNormalPointer(GL_FLOAT, sizeof(Vertex), &v->normal);
    glColorPointer(4, GL_FLOAT, sizeof(Vertex), v->color);
    glDrawArrays(GL_TRIANGLES, 0, mesh->count);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

static void drawBackground(void)
{
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glBegin(GL_QUADS);
    glColor3ub(24, 33, 46);
    glVertex2f(-1, -1); glVertex2f(1, -1);
    glColor3ub(16, 25, 39);
    glVertex2f(1, 1); glVertex2f(-1, 1);
    glEnd();
    glEnable(GL_DEPTH_TEST);
}

void myDisplay(int width, int height)
{
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawBackground();
    float aspect = (float)width / height;
    projectionScale = HALF_FOV * fmaxf(1.0f, 1.0f / aspect);
    double top = 0.012 * projectionScale;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-top * aspect, top * aspect, -top, top, 0.012, 60);

    Vec3 eye = cameraPosition();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(view.pitch, 1, 0, 0);
    glRotatef(-view.yaw, 0, 1, 0);
    glTranslatef(-eye.x, -eye.y, -eye.z);
    float floorY = model.floor - 0.004f;
    if (eye.y > floorY) {
        beginShader(&view, eye, TRUE);
        glNormal3f(0, 1, 0);
        glBegin(GL_QUADS);
        glVertex3f(-30, floorY, -30); glVertex3f(-30, floorY, 30);
        glVertex3f(30, floorY, 30); glVertex3f(30, floorY, -30);
        glEnd();
    }
    beginShader(&view, eye, FALSE);
    if (view.wire) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1, 1);
    }
    drawMesh(&model);
    endShader();
    if (view.wire) {
        glDisable(GL_POLYGON_OFFSET_FILL);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glColor4f(0.62f, 0.89f, 1.0f, 0.52f);
        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &model.vertices->position);
        glDrawArrays(GL_TRIANGLES, 0, model.count);
        glDisableClientState(GL_VERTEX_ARRAY);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    drawHud(width, height, &view);
}

static void enterWalk(void)
{
    if (view.walk) return;
    savedOrbit = view;
    view.eye = cameraPosition();
    view.walk = TRUE;
}

void key(WPARAM code)
{
    if (code >= '1' && code <= '3') {
        int i = (int)(code - '1');
        view.lights[i] = !view.lights[i];
    } else if (code == 'F') {
        view.wire = !view.wire;
    } else if (code == 'R') {
        view = initialView;
    } else if (code == 'G') {
        enterWalk();
        view.eye = (Vec3){0.40f, model.floor + 0.225f, 1.28f};
        view.pitch = -5;
        view.yaw = 17.5f;
    } else if (code == VK_TAB) {
        if (view.walk) {
            memcpy(savedOrbit.lights, view.lights, sizeof view.lights);
            savedOrbit.wire = view.wire;
            view = savedOrbit;
        } else {
            enterWalk();
        }
    }
}

void drag(int dx, int dy, BOOL pan, int height)
{
    if (pan && !view.walk) {
        float step = 2 * projectionScale * view.distance / fmaxf((float)height, 1);
        view.panX += dx * step;
        view.panY -= dy * step;
    } else if (!pan) {
        float sense = view.walk ? 0.16f : 0.32f;
        view.yaw = fmodf(view.yaw - dx * sense, 360);
        view.pitch = fmaxf(-89, fminf(89, view.pitch + dy * sense));
    }
}

void zoom(float steps)
{
    if (view.walk) {
        view.eye = sub(view.eye, scale(backAxis(), steps * 0.055f));
    } else {
        view.distance = fmaxf(0.45f, fminf(10, view.distance * powf(0.89f, steps)));
    }
}

BOOL moveEye(const BOOL keys[256], float seconds)
{
    if (!view.walk) return FALSE;
    Vec3 delta = add(scale(rightAxis(), (float)(keys['D'] - keys['A'])),
                     scale(backAxis(), (float)(keys['S'] - keys['W'])));
    delta.y += (float)(keys['E'] - keys['Q']);
    if (dot(delta, delta) < 1e-8f) return FALSE;
    float speed = keys[VK_SHIFT] ? 1.35f : 0.45f;
    view.eye = add(view.eye, scale(unit(delta), speed * seconds));
    return TRUE;
}
