#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <math.h>
#include <stdio.h>

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#endif
#ifndef GET_Y_LPARAM
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#endif

static HWND g_hwnd = NULL;
static HDC g_hdc = NULL;
static HGLRC g_hglrc = NULL;

static int g_width = 640;
static int g_height = 480;

static int g_mode = 3;         /* 1: 彩色三角形, 2: 彩色正方形, 3: 组合显示 */
static int g_wireframe = 0;    /* 0: 填充, 1: 线框 */
static int g_autoRotate = 0;   /* 是否自动旋转 */
static int g_palette = 0;      /* 配色方案 0/1/2 */

static float g_posX = 0.0f;
static float g_posY = 0.0f;
static float g_scale = 1.0f;
static float g_angle = 0.0f;
static float g_clickPulse = 0.0f; /* 鼠标点击视觉脉冲反馈 */

static int g_dragging = 0;
static int g_lastMouseX = 0;
static int g_lastMouseY = 0;
static char g_lastAction[64] = "Ready";

/* 三套顶点配色方案 */
static const GLfloat g_triColors[3][3][3] = {
    { {1.00f, 0.28f, 0.32f}, {0.22f, 0.88f, 0.45f}, {0.24f, 0.62f, 1.00f} },
    { {1.00f, 0.72f, 0.18f}, {0.96f, 0.30f, 0.62f}, {0.42f, 0.48f, 1.00f} },
    { {0.18f, 0.92f, 0.86f}, {0.36f, 0.68f, 1.00f}, {0.74f, 0.40f, 1.00f} }
};

static const GLfloat g_sqColors[3][4][3] = {
    { {1.00f, 0.35f, 0.35f}, {1.00f, 0.84f, 0.25f}, {0.25f, 0.88f, 0.52f}, {0.25f, 0.62f, 1.00f} },
    { {0.98f, 0.42f, 0.68f}, {1.00f, 0.70f, 0.28f}, {0.48f, 0.90f, 0.82f}, {0.46f, 0.52f, 0.98f} },
    { {0.20f, 0.86f, 0.92f}, {0.32f, 0.58f, 0.98f}, {0.68f, 0.38f, 0.96f}, {0.96f, 0.46f, 0.72f} }
};

static void updateTitle(void)
{
    const char *modeName = (g_mode == 1) ? "Triangle [1]"
                         : (g_mode == 2) ? "Square [2]"
                                         : "Both [3]";
    char title[256];
    snprintf(title, sizeof(title),
             "HW1 Demo1 (22651172) | %s | Pos:(%.2f,%.2f) Scale:%.2f | %s",
             modeName, g_posX, g_posY, g_scale, g_lastAction);
    SetWindowTextA(g_hwnd, title);
}

/* 绘制淡色十字参考坐标轴 */
static void drawAxes(void)
{
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glLineWidth(1.0f);
    glColor3f(0.24f, 0.28f, 0.36f);
    glBegin(GL_LINES);
        glVertex2f(-0.95f, 0.0f); glVertex2f(0.95f, 0.0f);
        glVertex2f(0.0f, -0.95f); glVertex2f(0.0f, 0.95f);
    glEnd();
}

/* 绘制彩色平滑插值三角形 */
static void drawColorTriangle(float offsetX)
{
    glBegin(GL_TRIANGLES);
        glColor3fv(g_triColors[g_palette][0]); glVertex2f(offsetX + 0.00f,  0.42f);
        glColor3fv(g_triColors[g_palette][1]); glVertex2f(offsetX - 0.40f, -0.30f);
        glColor3fv(g_triColors[g_palette][2]); glVertex2f(offsetX + 0.40f, -0.30f);
    glEnd();
}

/* 绘制彩色平滑插值正方形 */
static void drawColorSquare(float offsetX)
{
    glBegin(GL_QUADS);
        glColor3fv(g_sqColors[g_palette][0]); glVertex2f(offsetX - 0.34f, -0.34f);
        glColor3fv(g_sqColors[g_palette][1]); glVertex2f(offsetX + 0.34f, -0.34f);
        glColor3fv(g_sqColors[g_palette][2]); glVertex2f(offsetX + 0.34f,  0.34f);
        glColor3fv(g_sqColors[g_palette][3]); glVertex2f(offsetX - 0.34f,  0.34f);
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

    glClearColor(0.08f, 0.10f, 0.14f, 1.0f);
    glShadeModel(GL_SMOOTH);
    return 0;
}

static void myDisplay(void)
{
    if (g_width <= 0 || g_height <= 0) return;

    glClear(GL_COLOR_BUFFER_BIT);

    int side = (g_width < g_height) ? g_width : g_height;
    int ox = (g_width - side) / 2;
    int oy = (g_height - side) / 2;
    glViewport(ox, oy, side, side);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    drawAxes();

    glPushMatrix();
    glTranslatef(g_posX, g_posY, 0.0f);
    float s = g_scale * (1.0f + 0.12f * g_clickPulse);
    glScalef(s, s, 1.0f);
    glRotatef(g_angle, 0.0f, 0.0f, 1.0f);

    glPolygonMode(GL_FRONT_AND_BACK, g_wireframe ? GL_LINE : GL_FILL);
    glLineWidth(2.0f);

    if (g_mode == 1) {
        drawColorTriangle(0.0f);
    } else if (g_mode == 2) {
        drawColorSquare(0.0f);
    } else {
        drawColorTriangle(-0.46f);
        drawColorSquare(0.46f);
    }

    glPopMatrix();
    SwapBuffers(g_hdc);
}

static void myClose(void)
{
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
        g_lastMouseX = GET_X_LPARAM(lParam);
        g_lastMouseY = GET_Y_LPARAM(lParam);
        g_clickPulse = 1.0f;
        snprintf(g_lastAction, sizeof(g_lastAction), "Mouse Drag");
        updateTitle();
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
            int side = (g_width < g_height) ? g_width : g_height;
            if (side > 0) {
                g_posX += (float)(x - g_lastMouseX) * 2.0f / (float)side;
                g_posY -= (float)(y - g_lastMouseY) * 2.0f / (float)side;
            }
            g_lastMouseX = x;
            g_lastMouseY = y;
            updateTitle();
        }
        return 0;

    case WM_RBUTTONDOWN:
        g_palette = (g_palette + 1) % 3;
        g_clickPulse = 1.0f;
        snprintf(g_lastAction, sizeof(g_lastAction), "Right-Click Palette %d", g_palette + 1);
        updateTitle();
        return 0;

    case WM_MOUSEWHEEL: {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        g_scale += (float)delta / 1200.0f;
        if (g_scale < 0.30f) g_scale = 0.30f;
        if (g_scale > 2.20f) g_scale = 2.20f;
        snprintf(g_lastAction, sizeof(g_lastAction), "Wheel Zoom");
        updateTitle();
        return 0;
    }

    case WM_KEYDOWN:
        switch (wParam) {
        case VK_ESCAPE: PostQuitMessage(0); break;
        case '1': g_mode = 1; snprintf(g_lastAction, sizeof(g_lastAction), "Key 1"); updateTitle(); break;
        case '2': g_mode = 2; snprintf(g_lastAction, sizeof(g_lastAction), "Key 2"); updateTitle(); break;
        case '3': g_mode = 3; snprintf(g_lastAction, sizeof(g_lastAction), "Key 3"); updateTitle(); break;
        case 'F': g_wireframe = !g_wireframe; snprintf(g_lastAction, sizeof(g_lastAction), g_wireframe ? "Wireframe" : "Fill"); updateTitle(); break;
        case 'Q': g_angle += 10.0f; snprintf(g_lastAction, sizeof(g_lastAction), "Rotate CCW"); updateTitle(); break;
        case 'E': g_angle -= 10.0f; snprintf(g_lastAction, sizeof(g_lastAction), "Rotate CW"); updateTitle(); break;
        case VK_LEFT:  case 'A': g_posX -= 0.06f; snprintf(g_lastAction, sizeof(g_lastAction), "Move Left");  updateTitle(); break;
        case VK_RIGHT: case 'D': g_posX += 0.06f; snprintf(g_lastAction, sizeof(g_lastAction), "Move Right"); updateTitle(); break;
        case VK_UP:    case 'W': g_posY += 0.06f; snprintf(g_lastAction, sizeof(g_lastAction), "Move Up");    updateTitle(); break;
        case VK_DOWN:  case 'S': g_posY -= 0.06f; snprintf(g_lastAction, sizeof(g_lastAction), "Move Down");  updateTitle(); break;
        case VK_SPACE: g_autoRotate = !g_autoRotate; snprintf(g_lastAction, sizeof(g_lastAction), g_autoRotate ? "AutoRotate ON" : "AutoRotate OFF"); updateTitle(); break;
        case 'R':
            g_posX = 0.0f; g_posY = 0.0f; g_scale = 1.0f; g_angle = 0.0f;
            g_wireframe = 0; g_autoRotate = 0; g_palette = 0;
            snprintf(g_lastAction, sizeof(g_lastAction), "Reset");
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

    const char *className = "HW1_Demo1_Shapes";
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
        className, "HW1 Demo1 (22651172)", WS_OVERLAPPEDWINDOW,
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

        if (g_autoRotate) {
            g_angle += 45.0f * dt;
        }
        if (g_clickPulse > 0.0f) {
            g_clickPulse -= 4.0f * dt;
            if (g_clickPulse < 0.0f) g_clickPulse = 0.0f;
        }

        myDisplay();
        Sleep(10);
    }

    myClose();
    return 0;
}
