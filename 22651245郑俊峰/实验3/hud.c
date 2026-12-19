#include "viewer.h"
#include <wchar.h>
#include <stdio.h>
#include <math.h>

enum Label {
    TITLE, STATS, KEY_LIGHT, FILL_LIGHT, RIM_LIGHT, ORBIT, WALK, ORBIT_KEYS, WALK_KEYS,
    OPEN, RESET, LABEL_COUNT
};
enum { ATLAS_W = 768, ATLAS_H = 512, ROW = 40 };
static GLuint atlas;
static int widths[LABEL_COUNT];

BOOL makeHud(const wchar_t *filename, const Mesh *mesh)
{
    wchar_t stats[100], title[64];
    swprintf_s(stats, 100, L"%d 个顶点    /    %d 个三角形", mesh->positions, mesh->count / 3);
    const wchar_t *name = wcsrchr(filename, L'\\');
    name = name ? name + 1 : filename;
    if (!_wcsicmp(name, L"pavilion.obj")) name = L"望江阁";
    swprintf_s(title, 64, L"%.13s%s", name, wcslen(name) > 13 ? L"…" : L"");
    const wchar_t *labels[LABEL_COUNT] = {
        title, stats, L"1  主光", L"2  补光", L"3  轮廓光", L"Tab   模型浏览", L"Tab   自由漫游",
        L"左键旋转    右键平移    滚轮缩放    G  入口    F  线框",
        L"左键环视    WASD  移动    Q  下降    E  上升    Shift  加速",
        L"O  打开 OBJ", L"R  复位"
    };
    int newWidths[LABEL_COUNT] = {0};
    GLuint next = 0;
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
        int size = i == TITLE ? 26 : i == STATS ? 14 : 16;
        int weight = i == TITLE ? FW_BOLD : FW_NORMAL;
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
        else newWidths[i] = extent.cx + 2;
        SelectObject(dc, original);
        DeleteObject(font);
    }
    GdiFlush();
    if (ok) {
        for (int i = 0; i < ATLAS_W * ATLAS_H; ++i) pixels[i] = pixels[4 * i + 1];
        glGenTextures(1, &next);
        glBindTexture(GL_TEXTURE_2D, next);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, ATLAS_W, ATLAS_H, 0, GL_ALPHA, GL_UNSIGNED_BYTE, pixels);
        ok = glGetError() == GL_NO_ERROR;
    }
    SelectObject(dc, previous);
    DeleteObject(bitmap);
    DeleteDC(dc);
    if (ok) {
        glDeleteTextures(1, &atlas);
        atlas = next;
        memcpy(widths, newWidths, sizeof widths);
    } else {
        glDeleteTextures(1, &next);
    }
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

static void status(int id, int x, BOOL on, GLubyte red, GLubyte green, GLubyte blue)
{
    if (on) glColor3ub(red, green, blue);
    else glColor3ub(91, 102, 118);
    disc(x, 39, 4);
    if (on) glColor3ub(236, 240, 245);
    else glColor3ub(138, 148, 166);
    label(id, x + 12, 39);
}

void drawHud(int width, int height, const View *view)
{
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glBindTexture(GL_TEXTURE_2D, atlas);

    glBegin(GL_QUADS);
    glColor4ub(7, 13, 23, 205);
    glVertex2i(0, 0); glVertex2i(width, 0);
    glColor4ub(7, 13, 23, 0);
    glVertex2i(width, 112); glVertex2i(0, 112);
    glColor4ub(8, 15, 25, 201);
    glVertex2i(0, height-56); glVertex2i(width, height-56);
    glVertex2i(width, height); glVertex2i(0, height);
    glEnd();

    glColor3ub(255, 247, 230);
    label(TITLE, 30, 37);
    glColor3ub(188, 204, 217);
    label(STATS, 30, 72);
    status(KEY_LIGHT, width-316, view->lights[0], 255, 194, 116);
    status(FILL_LIGHT, width-219, view->lights[1], 115, 200, 255);
    status(RIM_LIGHT, width-122, view->lights[2], 255, 131, 89);

    int row = height - 28;
    glColor3ub(249, 201, 124);
    label(view->walk ? WALK : ORBIT, 30, row);
    glColor3ub(218, 227, 236);
    int help = view->walk ? WALK_KEYS : ORBIT_KEYS;
    label(help, (width - widths[help]) / 2 - 12, row);
    if (width >= 920) label(OPEN, width-214, row);
    label(RESET, width-86, row);
}
