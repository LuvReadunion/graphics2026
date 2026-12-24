#include "solar.h"
#include <math.h>

enum Label {
    TITLE, LIGHT, TEXTURE, ORBITS, PLAY, PAUSE, HELP, RESET,
    SUN_NAME, EARTH_NAME, MOON_NAME, LABEL_COUNT
};
enum { ATLAS_W = 512, ATLAS_H = 512, ROW = 40 };
static GLuint atlas;
static int widths[LABEL_COUNT];

BOOL initHud(void)
{
    const wchar_t *labels[LABEL_COUNT] = {
        L"日地月系统", L"L  光照", L"T  纹理", L"O  轨道", L"空格  播放", L"空格  暂停",
        L"单击选取     拖动旋转     滚轮缩放", L"R  复位", L"太阳", L"地球", L"月球"
    };
    // Render each string once. A grayscale atlas avoids allocating GDI objects per frame.
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = ATLAS_W;
    info.bmiHeader.biHeight = -ATLAS_H;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    HDC dc = CreateCompatibleDC(NULL);
    if (!dc) return FALSE;
    BYTE *pixels = NULL;
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0);
    if (!bitmap) {
        DeleteDC(dc);
        return FALSE;
    }
    HGDIOBJ previous = SelectObject(dc, bitmap);
    PatBlt(dc, 0, 0, ATLAS_W, ATLAS_H, BLACKNESS);
    SetTextColor(dc, RGB(255, 255, 255));
    SetBkMode(dc, TRANSPARENT);
    BOOL ok = TRUE;
    for (int i = 0; i < LABEL_COUNT; ++i) {
        int size = i == TITLE ? 25 : i >= SUN_NAME ? 20 : 16;
        int weight = i == TITLE || i >= SUN_NAME ? FW_BOLD : FW_NORMAL;
        HFONT font = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                 DEFAULT_PITCH, L"Microsoft YaHei UI");
        if (!font) {
            ok = FALSE;
            break;
        }
        HGDIOBJ original = SelectObject(dc, font);
        RECT row = {0, i * ROW, ATLAS_W, (i + 1) * ROW};
        SIZE extent;
        if (!GetTextExtentPoint32W(dc, labels[i], (int)wcslen(labels[i]), &extent) ||
            !DrawTextW(dc, labels[i], -1, &row, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX)) ok = FALSE;
        else widths[i] = extent.cx + 2;
        SelectObject(dc, original);
        DeleteObject(font);
    }
    GdiFlush();
    if (ok) {
        for (int i = 0; i < ATLAS_W * ATLAS_H; ++i) pixels[i] = pixels[4 * i + 1];
        glGenTextures(1, &atlas);
        glBindTexture(GL_TEXTURE_2D, atlas);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, ATLAS_W, ATLAS_H, 0, GL_ALPHA, GL_UNSIGNED_BYTE, pixels);
        ok = glGetError() == GL_NO_ERROR;
    }
    SelectObject(dc, previous);
    DeleteObject(bitmap);
    DeleteDC(dc);
    return ok;
}

void freeHud(void)
{
    glDeleteTextures(1, &atlas);
}

static void label(int id, int x, int y)
{
    float u = (float)widths[id] / ATLAS_W;
    float v0 = (float)(id * ROW) / ATLAS_H;
    float v1 = (float)((id + 1) * ROW) / ATLAS_H;
    glEnable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    glTexCoord2f(0, v0); glVertex2i(x, y - ROW / 2);
    glTexCoord2f(u, v0); glVertex2i(x + widths[id], y - ROW / 2);
    glTexCoord2f(u, v1); glVertex2i(x + widths[id], y + ROW / 2);
    glTexCoord2f(0, v1); glVertex2i(x, y + ROW / 2);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

static void disc(int x, int y, float r)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2i(x, y);
    for (int i = 0; i <= 24; ++i) {
        float angle = i * 6.2831853f / 24;
        glVertex2f(x + r * cosf(angle), y + r * sinf(angle));
    }
    glEnd();
}

static void status(int id, int x, BOOL on)
{
    if (on) glColor3ub(255, 191, 99);
    else glColor3ub(87, 98, 116);
    disc(x, 42, 3.5f);
    if (on) glColor3ub(228, 235, 246);
    else glColor3ub(126, 139, 162);
    label(id, x + 12, 42);
}

void drawHud(int width, int height, const View *view, float x, float y, float radius)
{
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glBindTexture(GL_TEXTURE_2D, atlas);

    glColor3ub(247, 249, 253);
    label(TITLE, 32, 42);
    status(LIGHT, width - 302, view->lighting);
    status(TEXTURE, width - 202, view->textured);
    status(ORBITS, width - 102, view->orbits);

    int footer = height - 36;
    glColor3ub(255, 193, 104);
    label(view->playing ? PAUSE : PLAY, 32, footer);
    glColor3ub(165, 179, 201);
    label(HELP, (width - widths[HELP]) / 2, footer);
    label(RESET, width - 32 - widths[RESET], footer);

    int id = SUN_NAME + view->selected;
    int cx = (int)roundf(x);
    int direction = y - radius > 150 ? -1 : 1;
    int edge = (int)roundf(y + direction * (radius + 8));
    int textY = edge + direction * 42;
    if (cx > 36 && cx < width - 36 && textY > 65 && textY < height - 65) {
        glColor3ub(255, 202, 120);
        disc(cx, edge, 3.0f);
        glBegin(GL_LINES);
        glVertex2i(cx, edge);
        glVertex2i(cx, edge + direction * 22);
        glEnd();
        glColor3ub(248, 249, 255);
        label(id, cx - widths[id] / 2, textY);
    } else {
        glColor3ub(255, 202, 120);
        label(id, 32, 84);
    }
}
