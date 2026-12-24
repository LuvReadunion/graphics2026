#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#endif
#ifndef GET_Y_LPARAM
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#endif
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static HWND g_hwnd = NULL;
static HDC g_hdc = NULL;
static HGLRC g_hglrc = NULL;

static int g_width = 860;
static int g_height = 640;

static float g_rotX = 16.0f;
static float g_rotY = -28.0f;
static float g_distance = 6.2f;
static float g_spinAngle = 0.0f;

static int g_dragging = 0;
static int g_lastX = 0;
static int g_lastY = 0;

static int g_wireframe = 0;
static int g_lighting = 1;
static int g_showGridLines = 1;
static int g_paused = 0;

static GLUquadric *g_quad = NULL;

static void updateTitle(void)
{
    char title[256];
    snprintf(title, sizeof(title),
             "HW1 Demo2 - Desktop Globe (22651172) | Light: %s [L] | Grid: %s [G] | Wire: %s [W]",
             g_lighting ? "ON" : "OFF",
             g_showGridLines ? "ON" : "OFF",
             g_wireframe ? "ON" : "OFF");
    SetWindowTextA(g_hwnd, title);
}

/* 绘制带上下封盖的圆柱/圆台（用于底座与立柱） */
static void drawCappedCylinder(float rBottom, float rTop, float height, int slices)
{
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(g_quad, rBottom, rTop, height, slices, 1);

    /* 底盖 */
    glPushMatrix();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(g_quad, 0.0, rBottom, slices, 1);
    glPopMatrix();

    /* 顶盖 */
    glTranslatef(0.0f, 0.0f, height);
    gluDisk(g_quad, 0.0, rTop, slices, 1);
    glPopMatrix();
}

/* 根据经纬度生成海陆与极地冰盖配色 */
static void evalGlobeColor(float lon, float lat, float *r, float *g, float *b)
{
    float absLat = fabsf(lat);
    if (absLat > 1.24f) {
        /* 南北极白色冰盖 */
        *r = 0.92f; *g = 0.95f; *b = 0.98f;
        return;
    }

    /* 组合多频三角函数模拟大陆轮廓 */
    float land = sinf(2.0f * lon + 0.4f) * cosf(1.8f * lat)
               + 0.55f * sinf(4.0f * lon - 2.6f * lat + 1.1f)
               + 0.30f * cosf(7.0f * lon + 3.2f * lat);

    if (land > 0.24f) {
        /* 陆地：低纬翠绿，高纬浅棕 */
        float t = (absLat / 1.24f);
        *r = 0.24f + 0.36f * t;
        *g = 0.58f - 0.10f * t;
        *b = 0.24f + 0.06f * t;
    } else {
        /* 海洋：深蓝到浅蓝渐变 */
        float depth = (0.24f - land) * 0.5f;
        if (depth > 1.0f) depth = 1.0f;
        *r = 0.08f + 0.08f * (1.0f - depth);
        *g = 0.32f + 0.20f * (1.0f - depth);
        *b = 0.68f + 0.22f * (1.0f - depth);
    }
}

/* 手写高精度参数球体（含平滑法向量与海陆配色） */
static void drawEarthSphere(float radius, int lonSegs, int latSegs)
{
    for (int i = 0; i < latSegs; ++i) {
        float lat0 = (float)(-M_PI / 2.0) + (float)M_PI * (float)i / (float)latSegs;
        float lat1 = (float)(-M_PI / 2.0) + (float)M_PI * (float)(i + 1) / (float)latSegs;
        float y0 = sinf(lat0), r0 = cosf(lat0);
        float y1 = sinf(lat1), r1 = cosf(lat1);

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= lonSegs; ++j) {
            float lon = (float)(2.0 * M_PI) * (float)j / (float)lonSegs;
            float cl = cosf(lon), sl = sinf(lon);

            float cr, cg, cb;
            evalGlobeColor(lon, lat0, &cr, &cg, &cb);
            glColor3f(cr, cg, cb);
            glNormal3f(r0 * cl, y0, r0 * sl);
            glVertex3f(radius * r0 * cl, radius * y0, radius * r0 * sl);

            evalGlobeColor(lon, lat1, &cr, &cg, &cb);
            glColor3f(cr, cg, cb);
            glNormal3f(r1 * cl, y1, r1 * sl);
            glVertex3f(radius * r1 * cl, radius * y1, radius * r1 * sl);
        }
        glEnd();
    }
}

/* 在地球仪表面绘制经纬网格线（赤道加粗） */
static void drawGlobeGraticule(float radius)
{
    glDisable(GL_LIGHTING);
    float r = radius + 0.008f;

    /* 纬线：每 30 度一条 */
    for (int deg = -60; deg <= 60; deg += 30) {
        float lat = (float)deg * (float)(M_PI / 180.0);
        float y = r * sinf(lat);
        float ringR = r * cosf(lat);
        if (deg == 0) {
            glLineWidth(2.0f);
            glColor3f(0.96f, 0.80f, 0.34f);
        } else {
            glLineWidth(1.0f);
            glColor3f(0.75f, 0.84f, 0.92f);
        }
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 64; ++i) {
            float a = (float)(2.0 * M_PI) * (float)i / 64.0f;
            glVertex3f(ringR * cosf(a), y, ringR * sinf(a));
        }
        glEnd();
    }

    /* 经线：每 30 度一条 */
    glLineWidth(1.0f);
    glColor3f(0.75f, 0.84f, 0.92f);
    for (int deg = 0; deg < 180; deg += 30) {
        float lon = (float)deg * (float)(M_PI / 180.0);
        float cl = cosf(lon), sl = sinf(lon);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 64; ++i) {
            float a = (float)(2.0 * M_PI) * (float)i / 64.0f;
            float ca = cosf(a), sa = sinf(a);
            glVertex3f(r * ca * cl, r * sa, r * ca * sl);
        }
        glEnd();
    }

    if (g_lighting) {
        glEnable(GL_LIGHTING);
    }
}

/* 绘制半圆形黄铜子午支架（从正下方立柱卡扣处 -113.5° 延伸至北极 +90°）与南北极轴针 */
static void drawMeridianArc(float arcRadius, float tubeRadius)
{
    const int arcSegs = 48;
    const int tubeSegs = 14;
    const float startDeg = -113.5f; /* 经 +23.5° 倾斜后正好落在世界正下方 (0, -arcRadius, 0) 与立柱无缝咬合 */
    const float endDeg   =   90.0f; /* 到达北极轴针顶端 */
    const float startRad = startDeg * (float)(M_PI / 180.0);
    const float endRad   = endDeg   * (float)(M_PI / 180.0);
    glColor3f(0.84f, 0.68f, 0.32f);

    for (int i = 0; i < arcSegs; ++i) {
        float a0 = startRad + (endRad - startRad) * (float)i / (float)arcSegs;
        float a1 = startRad + (endRad - startRad) * (float)(i + 1) / (float)arcSegs;

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= tubeSegs; ++j) {
            float phi = (float)(2.0 * M_PI) * (float)j / (float)tubeSegs;
            float cp = cosf(phi), sp = sinf(phi);

            float nx0 = cosf(a0) * cp, ny0 = sinf(a0) * cp, nz0 = sp;
            float px0 = (arcRadius + tubeRadius * cp) * cosf(a0);
            float py0 = (arcRadius + tubeRadius * cp) * sinf(a0);
            float pz0 = tubeRadius * sp;
            glNormal3f(nx0, ny0, nz0);
            glVertex3f(px0, py0, pz0);

            float nx1 = cosf(a1) * cp, ny1 = sinf(a1) * cp, nz1 = sp;
            float px1 = (arcRadius + tubeRadius * cp) * cosf(a1);
            float py1 = (arcRadius + tubeRadius * cp) * sinf(a1);
            float pz1 = tubeRadius * sp;
            glNormal3f(nx1, ny1, nz1);
            glVertex3f(px1, py1, pz1);
        }
        glEnd();
    }

    /* 南北极金属轴针（贯通南极 -90° 与北极 +90° 支架端） */
    glPushMatrix();
    glTranslatef(0.0f, -arcRadius, 0.0f);
    drawCappedCylinder(0.045f, 0.045f, arcRadius * 2.0f, 16);
    glPopMatrix();

    /* 北极与南极轴套端帽，增强机械衔接感 */
    glPushMatrix();
    glTranslatef(0.0f, arcRadius, 0.0f);
    gluSphere(g_quad, tubeRadius * 1.45f, 16, 12);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, -arcRadius, 0.0f);
    gluSphere(g_quad, tubeRadius * 1.45f, 16, 12);
    glPopMatrix();
}

/* 绘制桌面参考网格 */
static void drawDeskGrid(void)
{
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    glColor3f(0.22f, 0.27f, 0.34f);
    glBegin(GL_LINES);
    for (int i = -6; i <= 6; ++i) {
        float p = (float)i * 0.65f;
        glVertex3f(p, -2.05f, -3.9f); glVertex3f(p, -2.05f, 3.9f);
        glVertex3f(-3.9f, -2.05f, p); glVertex3f(3.9f, -2.05f, p);
    }
    glEnd();
}

static int myInit(HWND hwnd)
{
    PIXELFORMATDESCRIPTOR pfd;
    ZeroMemory(&pfd, sizeof(pfd));
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.iLayerType = PFD_MAIN_PLANE;

    g_hdc = GetDC(hwnd);
    if (!g_hdc) return -1;

    int pf = ChoosePixelFormat(g_hdc, &pfd);
    if (pf == 0 || !SetPixelFormat(g_hdc, pf, &pfd)) return -1;

    g_hglrc = wglCreateContext(g_hdc);
    if (!g_hglrc || !wglMakeCurrent(g_hdc, g_hglrc)) return -1;

    glClearColor(0.09f, 0.11f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);

    /* 主光源：右上方暖白台灯光 */
    GLfloat l0Amb[] = { 0.20f, 0.20f, 0.22f, 1.0f };
    GLfloat l0Dif[] = { 0.95f, 0.93f, 0.88f, 1.0f };
    GLfloat l0Spc[] = { 0.85f, 0.85f, 0.85f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, l0Amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, l0Dif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, l0Spc);
    glEnable(GL_LIGHT0);

    /* 辅助补光：左后方柔和冷白光 */
    GLfloat l1Amb[] = { 0.06f, 0.07f, 0.10f, 1.0f };
    GLfloat l1Dif[] = { 0.32f, 0.44f, 0.62f, 1.0f };
    GLfloat l1Spc[] = { 0.25f, 0.35f, 0.50f, 1.0f };
    glLightfv(GL_LIGHT1, GL_AMBIENT, l1Amb);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, l1Dif);
    glLightfv(GL_LIGHT1, GL_SPECULAR, l1Spc);
    glEnable(GL_LIGHT1);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    GLfloat matSpec[] = { 0.55f, 0.55f, 0.58f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 42.0f);

    g_quad = gluNewQuadric();
    gluQuadricNormals(g_quad, GLU_SMOOTH);
    return 0;
}

static void myDisplay(void)
{
    if (g_width <= 0 || g_height <= 0) return;

    glViewport(0, 0, g_width, g_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(42.0, (double)g_width / (double)g_height, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0.0, 0.85, g_distance, 0.0, -0.15, 0.0, 0.0, 1.0, 0.0);

    GLfloat l0Pos[] = {  4.5f,  5.0f,  5.0f, 1.0f };
    GLfloat l1Pos[] = { -4.5f,  1.5f, -4.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, l0Pos);
    glLightfv(GL_LIGHT1, GL_POSITION, l1Pos);

    glPolygonMode(GL_FRONT_AND_BACK, g_wireframe ? GL_LINE : GL_FILL);

    glPushMatrix();
    glRotatef(g_rotX, 1.0f, 0.0f, 0.0f);
    glRotatef(g_rotY, 0.0f, 1.0f, 0.0f);

    drawDeskGrid();

    if (g_lighting) glEnable(GL_LIGHTING);
    else            glDisable(GL_LIGHTING);

    /* 1. 胡桃木阶梯底座 */
    glColor3f(0.42f, 0.25f, 0.14f);
    glPushMatrix();
    glTranslatef(0.0f, -2.05f, 0.0f);
    drawCappedCylinder(1.08f, 1.02f, 0.16f, 48);
    glTranslatef(0.0f, 0.16f, 0.0f);
    glColor3f(0.48f, 0.30f, 0.17f);
    drawCappedCylinder(0.84f, 0.62f, 0.14f, 48);

    /* 2. 黄铜竖直立柱与顶部托座卡扣（精确延伸至 y = -1.22 与子午支架最低点咬合） */
    glTranslatef(0.0f, 0.14f, 0.0f);
    glColor3f(0.84f, 0.68f, 0.32f);
    drawCappedCylinder(0.11f, 0.09f, 0.53f, 24);
    glTranslatef(0.0f, 0.53f, 0.0f);
    gluSphere(g_quad, 0.12f, 20, 14);
    glPopMatrix();

    /* 3. 地球仪主体（按真实黄赤交角 23.5 度倾斜） */
    glPushMatrix();
    glTranslatef(0.0f, 0.20f, 0.0f);
    glRotatef(23.5f, 0.0f, 0.0f, 1.0f);

    /* 半圆形黄铜子午支架 */
    drawMeridianArc(1.42f, 0.055f);

    /* 自转的立体地球球体与经纬线 */
    glPushMatrix();
    glRotatef(g_spinAngle, 0.0f, 1.0f, 0.0f);
    drawEarthSphere(1.24f, 64, 36);
    if (g_showGridLines && !g_wireframe) {
        drawGlobeGraticule(1.24f);
    }
    glPopMatrix();

    glPopMatrix();
    glPopMatrix();

    SwapBuffers(g_hdc);
}

static void myClose(void)
{
    if (g_quad) {
        gluDeleteQuadric(g_quad);
        g_quad = NULL;
    }
    if (g_hglrc) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(g_hglrc);
        g_hglrc = NULL;
    }
    if (g_hdc && g_hwnd) {
        ReleaseDC(g_hwnd, g_hdc);
        g_hdc = NULL;
    }
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        g_width = LOWORD(lParam);
        g_height = HIWORD(lParam);
        return 0;

    case WM_LBUTTONDOWN:
        g_dragging = 1;
        g_lastX = GET_X_LPARAM(lParam);
        g_lastY = GET_Y_LPARAM(lParam);
        SetCapture(hwnd);
        return 0;

    case WM_LBUTTONUP:
        g_dragging = 0;
        ReleaseCapture();
        return 0;

    case WM_MOUSEMOVE:
        if (g_dragging) {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            g_rotY += (float)(x - g_lastX) * 0.45f;
            g_rotX += (float)(y - g_lastY) * 0.45f;
            g_lastX = x;
            g_lastY = y;
        }
        return 0;

    case WM_MOUSEWHEEL: {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        g_distance -= (float)delta / 320.0f;
        if (g_distance < 3.4f) g_distance = 3.4f;
        if (g_distance > 14.0f) g_distance = 14.0f;
        return 0;
    }

    case WM_KEYDOWN:
        switch (wParam) {
        case VK_ESCAPE: PostQuitMessage(0); break;
        case 'G': g_showGridLines = !g_showGridLines; updateTitle(); break;
        case 'W': g_wireframe = !g_wireframe; updateTitle(); break;
        case 'L': g_lighting = !g_lighting; updateTitle(); break;
        case VK_SPACE: g_paused = !g_paused; break;
        case 'R':
            g_rotX = 16.0f; g_rotY = -28.0f; g_distance = 6.2f;
            g_wireframe = 0; g_lighting = 1; g_showGridLines = 1; g_paused = 0;
            updateTitle();
            break;
        default: break;
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    (void)hPrevInstance;
    (void)lpCmdLine;

    const char *className = "HW1_Demo2_Globe";
    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = className;
    if (!RegisterClassA(&wc)) return -1;

    RECT rect = { 0, 0, g_width, g_height };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    g_hwnd = CreateWindowA(
        className, "HW1 Demo2 - Desktop Globe", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, hInstance, NULL
    );
    if (!g_hwnd) return -1;

    if (myInit(g_hwnd) != 0) {
        myClose();
        DestroyWindow(g_hwnd);
        return -1;
    }

    updateTitle();
    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    DWORD lastTick = GetTickCount();
    MSG msg;
    int running = 1;
    while (running) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = 0;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        DWORD now = GetTickCount();
        float dt = (float)(now - lastTick) / 1000.0f;
        lastTick = now;
        if (!g_paused) {
            g_spinAngle += 24.0f * dt;
        }

        myDisplay();
        Sleep(10);
    }

    myClose();
    return 0;
}
