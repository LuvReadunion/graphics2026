#include "window.h"
#include <windowsx.h>
#include <stdio.h>

typedef struct {
    const Scene *scene;
    HDC dc;
    HGLRC context;
    BOOL dragging;
    int lastX;
    int lastY;
} WindowState;

static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_NCCREATE) {
        const CREATESTRUCTW *create = (const CREATESTRUCTW *)lParam;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)create->lpCreateParams);
        return TRUE;
    }

    WindowState *state = (WindowState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!state) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    switch (message) {
    case WM_PAINT: {
        PAINTSTRUCT paint;
        RECT rect;
        BeginPaint(hwnd, &paint);
        GetClientRect(hwnd, &rect);
        if (state->context && rect.right > 0 && rect.bottom > 0) {
            state->scene->myDisplay(rect.right, rect.bottom);
            SwapBuffers(state->dc);
        }
        EndPaint(hwnd, &paint);
        return 0;
    }
    case WM_SIZE:
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        if (state->scene->drag) {
            state->lastX = GET_X_LPARAM(lParam);
            state->lastY = GET_Y_LPARAM(lParam);
            state->dragging = TRUE;
            SetCapture(hwnd);
        }
        return 0;
    case WM_LBUTTONUP:
        if (state->dragging) {
            state->dragging = FALSE;
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        state->dragging = FALSE;
        return 0;
    case WM_MOUSEMOVE:
        if (state->dragging) {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            state->scene->drag(x - state->lastX, y - state->lastY);
            state->lastX = x;
            state->lastY = y;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (state->scene->scroll) {
            state->scene->scroll(GET_WHEEL_DELTA_WPARAM(wParam));
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
        } else if (state->scene->key && !(lParam & (1L << 30))) {
            state->scene->key(wParam);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_DESTROY:
        if (state->context) {
            wglMakeCurrent(NULL, NULL);
            wglDeleteContext(state->context);
            state->context = NULL;
        }
        if (state->dc) {
            ReleaseDC(hwnd, state->dc);
        }
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

static BOOL createContext(HWND hwnd, WindowState *state)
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
    if (!state->dc) {
        return FALSE;
    }

    int index = ChoosePixelFormat(state->dc, &format);
    if (!index || !SetPixelFormat(state->dc, index, &format)) {
        return FALSE;
    }

    state->context = wglCreateContext(state->dc);
    return state->context && wglMakeCurrent(state->dc, state->context);
}

int runWindow(const wchar_t *title, int width, int height, const Scene *scene)
{
    const DWORD style = WS_OVERLAPPEDWINDOW;
    WindowState state = {0};
    state.scene = scene;

    WNDCLASSW windowClass = {0};
    windowClass.style = CS_OWNDC;
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = GetModuleHandleW(NULL);
    windowClass.hCursor = LoadCursorW(NULL, IDC_ARROW);
    windowClass.lpszClassName = L"GraphicsLab1";

    RECT rect = {0, 0, width, height};
    if (!RegisterClassW(&windowClass) || !AdjustWindowRect(&rect, style, FALSE)) {
        fprintf(stderr, "Could not prepare the Win32 window.\n");
        return 1;
    }

    HWND hwnd = CreateWindowW(windowClass.lpszClassName, title, style,
                              CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left,
                              rect.bottom - rect.top, NULL, NULL,
                              windowClass.hInstance, &state);
    if (!hwnd) {
        fprintf(stderr, "Could not create the Win32 window.\n");
        return 1;
    }
    if (!createContext(hwnd, &state)) {
        fprintf(stderr, "Could not create the OpenGL context.\n");
        DestroyWindow(hwnd);
        return 1;
    }

    scene->myInit();
    ShowWindow(hwnd, SW_SHOW);

    MSG message;
    int status;
    while ((status = GetMessageW(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (status < 0) {
        fprintf(stderr, "Could not read a Win32 message.\n");
        DestroyWindow(hwnd);
        return 1;
    }
    return (int)message.wParam;
}
