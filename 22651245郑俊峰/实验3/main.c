#include "viewer.h"
#include <commdlg.h>
#include <shellapi.h>
#include <windowsx.h>
#include <stdlib.h>

typedef struct {
    HDC dc;
    HGLRC context;
    BOOL ready, keys[256];
    UINT button;
    POINT last;
    ULONGLONG tick;
} Window;

static void loadFile(HWND hwnd, const wchar_t *path)
{
    wchar_t error[256];
    if (!openModel(path, error))
        MessageBoxW(hwnd, error, L"模型导入失败", MB_ICONWARNING);
    InvalidateRect(hwnd, NULL, FALSE);
}

static void browse(HWND hwnd)
{
    wchar_t path[2048] = {0};
    OPENFILENAMEW picker = {0};
    picker.lStructSize = sizeof picker;
    picker.hwndOwner = hwnd;
    picker.lpstrFilter = L"Wavefront OBJ (*.obj)\0*.obj\0\0";
    picker.lpstrFile = path;
    picker.nMaxFile = 2048;
    picker.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&picker)) loadFile(hwnd, path);
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_NCCREATE) {
        const CREATESTRUCTW *create = (const CREATESTRUCTW *)lParam;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)create->lpCreateParams);
        return TRUE;
    }
    Window *state = (Window *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!state) return DefWindowProcW(hwnd, message, wParam, lParam);

    switch (message) {
    case WM_GETMINMAXINFO: {
        MINMAXINFO *limits = (MINMAXINFO *)lParam;
        limits->ptMinTrackSize = (POINT){750, 490};
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT paint;
        RECT rect;
        BeginPaint(hwnd, &paint);
        GetClientRect(hwnd, &rect);
        if (state->ready && rect.right > 0 && rect.bottom > 0) {
            myDisplay(rect.right, rect.bottom);
            SwapBuffers(state->dc);
        }
        EndPaint(hwnd, &paint);
        return 0;
    }
    case WM_SIZE:
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_TIMER: {
        ULONGLONG now = GetTickCount64();
        float dt = fminf(0.08f, (float)(now - state->tick) * 0.001f);
        if (!IsIconic(hwnd) && moveEye(state->keys, dt)) InvalidateRect(hwnd, NULL, FALSE);
        state->tick = now;
        return 0;
    }
    case WM_DROPFILES: {
        HDROP drop = (HDROP)wParam;
        wchar_t path[2048];
        UINT length = DragQueryFileW(drop, 0, NULL, 0);
        if (length && length < 2048 && DragQueryFileW(drop, 0, path, 2048))
            loadFile(hwnd, path);
        else
            MessageBoxW(hwnd, L"请拖入一个路径有效的 OBJ 文件。", L"打开模型", MB_ICONWARNING);
        DragFinish(drop);
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        state->button = message;
        state->last = (POINT){GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        SetCapture(hwnd);
        return 0;
    case WM_MOUSEMOVE:
        if (state->button) {
            POINT p = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            RECT rect;
            GetClientRect(hwnd, &rect);
            drag(p.x - state->last.x, p.y - state->last.y, state->button == WM_RBUTTONDOWN, rect.bottom);
            state->last = p;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        if ((message == WM_LBUTTONUP && state->button == WM_LBUTTONDOWN) ||
            (message == WM_RBUTTONUP && state->button == WM_RBUTTONDOWN)) {
            state->button = 0;
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        state->button = 0;
        return 0;
    case WM_MOUSEWHEEL:
        zoom((float)GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA);
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_KILLFOCUS:
        ZeroMemory(state->keys, sizeof state->keys);
        if (GetCapture() == hwnd) ReleaseCapture();
        return 0;
    case WM_KEYUP:
        if (wParam < 256) state->keys[wParam] = FALSE;
        return 0;
    case WM_KEYDOWN:
        if (wParam < 256) state->keys[wParam] = TRUE;
        if (lParam & (1L << 30)) return 0;
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
        } else if (wParam == 'O') {
            browse(hwnd);
        } else {
            key(wParam);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        if (state->context) {
            if (wglGetCurrentContext() == state->context) myClose();
            wglMakeCurrent(NULL, NULL);
            wglDeleteContext(state->context);
        }
        if (state->dc) ReleaseDC(hwnd, state->dc);
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

typedef BOOL (WINAPI *ChooseFormatARB)(HDC, const int *, const FLOAT *, UINT, int *, UINT *);

// WGL extension discovery needs a current context. The real window's format can only be set once.
static int chooseAntialiasing(HDC target, const PIXELFORMATDESCRIPTOR *format)
{
    HWND probe = CreateWindowW(L"STATIC", L"", WS_POPUP, 0, 0, 1, 1,
                               NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!probe) return 0;
    HDC dc = GetDC(probe);
    int basic = dc ? ChoosePixelFormat(dc, format) : 0;
    int chosen = 0;
    HGLRC context = NULL;
    if (basic && SetPixelFormat(dc, basic, format)) context = wglCreateContext(dc);
    if (context && wglMakeCurrent(dc, context)) {
        ChooseFormatARB choose = (ChooseFormatARB)wglGetProcAddress("wglChoosePixelFormatARB");
        const int attributes[] = {
            0x2001, TRUE, 0x2010, TRUE, 0x2011, TRUE, // window, OpenGL, double buffer
            0x2013, 0x202B, 0x2014, 24, 0x2022, 24, // RGBA, color bits, depth bits
            0x2041, 1, 0x2042, 4, 0                 // one sample buffer, four samples
        };
        UINT count = 0;
        if ((uintptr_t)choose > 3 && (uintptr_t)choose != UINTPTR_MAX) {
            if (!choose(target, attributes, NULL, 1, &chosen, &count) || !count) chosen = 0;
        }
        wglMakeCurrent(NULL, NULL);
    }
    if (context) wglDeleteContext(context);
    if (dc) ReleaseDC(probe, dc);
    DestroyWindow(probe);
    return chosen;
}

static BOOL createContext(HWND hwnd, Window *state)
{
    PIXELFORMATDESCRIPTOR format = {0};
    format.nSize = sizeof format;
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 24;
    format.cDepthBits = 24;
    format.iLayerType = PFD_MAIN_PLANE;

    state->dc = GetDC(hwnd);
    if (!state->dc) return FALSE;
    int index = chooseAntialiasing(state->dc, &format);
    if (!index) index = ChoosePixelFormat(state->dc, &format);
    if (!index || !SetPixelFormat(state->dc, index, &format)) return FALSE;
    state->context = wglCreateContext(state->dc);
    return state->context && wglMakeCurrent(state->dc, state->context);
}

static int runWindow(HINSTANCE instance)
{
    Window state = {0};
    WNDCLASSW wc = {0};
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"GraphicsLab3";
    const DWORD style = WS_OVERLAPPEDWINDOW;
    RECT rect = {0, 0, 1280, 800};
    if (!RegisterClassW(&wc) || !AdjustWindowRect(&rect, style, FALSE)) return 1;

    HWND hwnd = CreateWindowW(wc.lpszClassName, L"实验三  |  复杂三维模型显示", style,
                              CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left,
                              rect.bottom - rect.top, NULL, NULL, instance, &state);
    if (!hwnd) return 1;
    if (!createContext(hwnd, &state)) {
        MessageBoxW(hwnd, L"无法创建 OpenGL 上下文。", L"模型查看器", MB_ICONERROR);
        DestroyWindow(hwnd);
        return 1;
    }
    if (!myInit()) {
        DestroyWindow(hwnd);
        return 1;
    }
    state.ready = TRUE;
    DragAcceptFiles(hwnd, TRUE);
    state.tick = GetTickCount64();
    if (!SetTimer(hwnd, 1, 16, NULL)) {
        MessageBoxW(hwnd, L"无法启动漫游计时器。", L"模型查看器", MB_ICONERROR);
        DestroyWindow(hwnd);
        return 1;
    }
    ShowWindow(hwnd, SW_SHOW);
    MSG message;
    int status;
    while ((status = GetMessageW(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (status < 0) {
        DestroyWindow(hwnd);
        return 1;
    }
    return (int)message.wParam;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command, int show)
{
    (void)previous;
    (void)command;
    (void)show;
    return runWindow(instance);
}
