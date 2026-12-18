#include "solar.h"
#include <objbase.h>
#include <windowsx.h>
#include <stdlib.h>

typedef struct {
    HDC dc;
    HGLRC context;
    BOOL ready, pressed, moved;
    POINT origin, last;
    ULONGLONG tick;
} Window;

static void toggleAnimation(HWND hwnd, Window *state)
{
    KillTimer(hwnd, 1);
    if (isPlaying()) {
        state->tick = GetTickCount64();
        if (!SetTimer(hwnd, 1, 16, NULL)) {
            key(VK_SPACE);
            MessageBoxW(hwnd, L"无法启动动画计时器。", L"日地月系统", MB_ICONERROR);
        }
    }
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
        if (!IsIconic(hwnd)) {
            advance((double)(now - state->tick) * 0.001);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        state->tick = now;
        return 0;
    }
    case WM_LBUTTONDOWN:
        state->origin = (POINT){GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        state->last = state->origin;
        state->pressed = TRUE;
        state->moved = FALSE;
        SetCapture(hwnd);
        return 0;
    case WM_MOUSEMOVE:
        if (state->pressed) {
            int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
            if (abs(x - state->origin.x) > 4 || abs(y - state->origin.y) > 4)
                state->moved = TRUE;
            if (state->moved) {
                drag(x - state->last.x, y - state->last.y);
                state->last = (POINT){x, y};
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;
    case WM_LBUTTONUP:
        if (state->pressed) {
            if (!state->moved) {
                RECT rect;
                GetClientRect(hwnd, &rect);
                pick(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), rect.right, rect.bottom);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            state->pressed = FALSE;
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        state->pressed = FALSE;
        return 0;
    case WM_MOUSEWHEEL:
        scroll(GET_WHEEL_DELTA_WPARAM(wParam));
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
        } else if (!(lParam & (1L << 30))) {
            key(wParam);
            if (wParam == VK_SPACE || wParam == 'R') toggleAnimation(hwnd, state);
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
    int index = ChoosePixelFormat(state->dc, &format);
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
    wc.lpszClassName = L"GraphicsLab2";
    const DWORD style = WS_OVERLAPPEDWINDOW;
    RECT rect = {0, 0, 1200, 720};
    if (!RegisterClassW(&wc) || !AdjustWindowRect(&rect, style, FALSE)) return 1;

    HWND hwnd = CreateWindowW(wc.lpszClassName, L"实验二  |  日地月系统", style,
                              CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left,
                              rect.bottom - rect.top, NULL, NULL, instance, &state);
    if (!hwnd) return 1;
    if (!createContext(hwnd, &state)) {
        MessageBoxW(hwnd, L"无法创建 OpenGL 上下文。", L"日地月系统", MB_ICONERROR);
        DestroyWindow(hwnd);
        return 1;
    }
    if (!myInit()) {
        DestroyWindow(hwnd);
        return 1;
    }
    state.ready = TRUE;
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
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) return 1;
    int result = runWindow(instance);
    CoUninitialize();
    return result;
}
