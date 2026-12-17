/*
 * 第二次作业：太阳系光照、纹理映射、自定义着色器与鼠标拾取
 * 作者：22651172 王毓鹏
 * 实现特性：
 *   [必选 1] 光照：太阳作为点光源（自发光），照射地球与月球，支持按 L 键开关太阳光源
 *   [必选 2] 纹理：从本地 BMP 图片加载太阳、地球、月球高清无接缝纹理并映射到球体
 *   [可选 3] 着色器：使用顶点着色器与片段着色器自行实现完整冯氏（Phong）光照（环境光+漫反射+镜面高光+距离衰减）
 *   [可选 4] 鼠标选择：左键点击天体通过射线-球体求交精准拾取，以外围轮廓边界线标识并仅显示中文名称
 * 交互操作：
 *   - 鼠标左键/右键拖拽：自由旋转观察视角
 *   - 鼠标左键点击：选中天体（太阳 / 地球 / 月球），绘制外围边界线并显示中文名称
 *   - 鼠标滚轮：缩放相机距离
 *   - L 键：开启 / 关闭太阳光源
 *   - 空格键：暂停 / 继续天体公转与自转
 *   - R 键：重置视角、光源与选中状态
 *   - ESC 键：退出程序
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#endif
#ifndef GET_Y_LPARAM
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* 动态加载的开放图形库着色器函数指针 */
static PFNGLCREATESHADERPROC       pglCreateShader = NULL;
static PFNGLSHADERSOURCEPROC       pglShaderSource = NULL;
static PFNGLCOMPILESHADERPROC      pglCompileShader = NULL;
static PFNGLGETSHADERIVPROC        pglGetShaderiv = NULL;
static PFNGLGETSHADERINFOLOGPROC   pglGetShaderInfoLog = NULL;
static PFNGLDELETESHADERPROC       pglDeleteShader = NULL;
static PFNGLCREATEPROGRAMPROC      pglCreateProgram = NULL;
static PFNGLATTACHSHADERPROC       pglAttachShader = NULL;
static PFNGLLINKPROGRAMPROC        pglLinkProgram = NULL;
static PFNGLGETPROGRAMIVPROC       pglGetProgramiv = NULL;
static PFNGLGETPROGRAMINFOLOGPROC  pglGetProgramInfoLog = NULL;
static PFNGLUSEPROGRAMPROC         pglUseProgram = NULL;
static PFNGLDELETEPROGRAMPROC      pglDeleteProgram = NULL;
static PFNGLGETUNIFORMLOCATIONPROC pglGetUniformLocation = NULL;
static PFNGLUNIFORM1IPROC          pglUniform1i = NULL;
static PFNGLUNIFORM1FPROC          pglUniform1f = NULL;
static PFNGLUNIFORM3FPROC          pglUniform3f = NULL;

typedef struct {
    const char *nameEn;
    const char *nameCn;
    float pos[3];
    float radius;
    GLuint texId;
} CelestialBody;

static HWND g_hwnd = NULL;
static HDC g_hdc = NULL;
static HGLRC g_hglrc = NULL;

static int g_width = 960;
static int g_height = 640;

static float g_camYaw = 18.0f;
static float g_camPitch = 20.0f;
static float g_camDist = 11.5f;
static int g_leftDragging = 0;
static int g_rightDragging = 0;
static int g_leftMoved = 0;
static int g_downX = 0;
static int g_downY = 0;
static int g_lastMouseX = 0;
static int g_lastMouseY = 0;

static int g_paused = 0;
static int g_sunLightOn = 1;
static int g_shaderReady = 0;
static GLuint g_shaderProgram = 0;
static GLint g_uTexture = -1;
static GLint g_uLightPosView = -1;
static GLint g_uIsSun = -1;
static GLint g_uLightEnabled = -1;
static GLint g_uShininess = -1;
static GLint g_uSpecStrength = -1;

static float g_earthOrbitAngle = 25.0f;
static float g_moonOrbitAngle = 40.0f;
static float g_spinAngle = 0.0f;

static int g_selectedIndex = -1; /* -1: 未选中, 0: 太阳, 1: 地球, 2: 月球 */

static CelestialBody g_bodies[3] = {
    { "Sun",   "太阳", { 0.0f, 0.0f, 0.0f }, 1.45f, 0 },
    { "Earth", "地球", { 4.2f, 0.0f, 0.0f }, 0.78f, 0 },
    { "Moon",  "月球", { 5.7f, 0.0f, 0.0f }, 0.34f, 0 }
};

static GLUquadric *g_quadric = NULL;
static GLuint g_labelTex[3] = { 0, 0, 0 };
static int g_labelW = 140;
static int g_labelH = 48;

/* 加载着色器相关扩展函数 */
static void *getGLProc(const char *name)
{
    return (void *)(intptr_t)wglGetProcAddress(name);
}

static int loadShaderFunctions(void)
{
    pglCreateShader       = (PFNGLCREATESHADERPROC)getGLProc("glCreateShader");
    pglShaderSource       = (PFNGLSHADERSOURCEPROC)getGLProc("glShaderSource");
    pglCompileShader      = (PFNGLCOMPILESHADERPROC)getGLProc("glCompileShader");
    pglGetShaderiv        = (PFNGLGETSHADERIVPROC)getGLProc("glGetShaderiv");
    pglGetShaderInfoLog   = (PFNGLGETSHADERINFOLOGPROC)getGLProc("glGetShaderInfoLog");
    pglDeleteShader       = (PFNGLDELETESHADERPROC)getGLProc("glDeleteShader");
    pglCreateProgram      = (PFNGLCREATEPROGRAMPROC)getGLProc("glCreateProgram");
    pglAttachShader       = (PFNGLATTACHSHADERPROC)getGLProc("glAttachShader");
    pglLinkProgram        = (PFNGLLINKPROGRAMPROC)getGLProc("glLinkProgram");
    pglGetProgramiv       = (PFNGLGETPROGRAMIVPROC)getGLProc("glGetProgramiv");
    pglGetProgramInfoLog  = (PFNGLGETPROGRAMINFOLOGPROC)getGLProc("glGetProgramInfoLog");
    pglUseProgram         = (PFNGLUSEPROGRAMPROC)getGLProc("glUseProgram");
    pglDeleteProgram      = (PFNGLDELETEPROGRAMPROC)getGLProc("glDeleteProgram");
    pglGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)getGLProc("glGetUniformLocation");
    pglUniform1i          = (PFNGLUNIFORM1IPROC)getGLProc("glUniform1i");
    pglUniform1f          = (PFNGLUNIFORM1FPROC)getGLProc("glUniform1f");
    pglUniform3f          = (PFNGLUNIFORM3FPROC)getGLProc("glUniform3f");

    return (pglCreateShader && pglShaderSource && pglCompileShader &&
            pglGetShaderiv && pglDeleteShader && pglCreateProgram &&
            pglAttachShader && pglLinkProgram && pglGetProgramiv &&
            pglUseProgram && pglDeleteProgram && pglGetUniformLocation &&
            pglUniform1i && pglUniform1f && pglUniform3f) ? 1 : 0;
}

/* 读取文本文件全部内容 */
static char *readTextFile(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        return NULL;
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (size <= 0) {
        fclose(fp);
        return NULL;
    }
    char *buf = (char *)malloc((size_t)size + 1);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    fread(buf, 1, (size_t)size, fp);
    buf[size] = '\0';
    fclose(fp);
    return buf;
}

/* 编译单个着色器 */
static GLuint compileShaderFromFile(GLenum type, const char *path)
{
    char *src = readTextFile(path);
    if (!src) {
        return 0;
    }
    GLuint shader = pglCreateShader(type);
    const GLchar *srcPtr = src;
    pglShaderSource(shader, 1, &srcPtr, NULL);
    pglCompileShader(shader);
    free(src);

    GLint ok = 0;
    pglGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        pglDeleteShader(shader);
        return 0;
    }
    return shader;
}

/* 初始化顶点与片段着色器程序 */
static void initShaders(void)
{
    if (!loadShaderFunctions()) {
        g_shaderReady = 0;
        return;
    }

    GLuint vs = compileShaderFromFile(GL_VERTEX_SHADER, "shaders/phong.vert");
    GLuint fs = compileShaderFromFile(GL_FRAGMENT_SHADER, "shaders/phong.frag");
    if (!vs || !fs) {
        if (vs) pglDeleteShader(vs);
        if (fs) pglDeleteShader(fs);
        g_shaderReady = 0;
        return;
    }

    g_shaderProgram = pglCreateProgram();
    pglAttachShader(g_shaderProgram, vs);
    pglAttachShader(g_shaderProgram, fs);
    pglLinkProgram(g_shaderProgram);

    pglDeleteShader(vs);
    pglDeleteShader(fs);

    GLint linked = 0;
    pglGetProgramiv(g_shaderProgram, GL_LINK_STATUS, &linked);
    if (!linked) {
        pglDeleteProgram(g_shaderProgram);
        g_shaderProgram = 0;
        g_shaderReady = 0;
        return;
    }

    g_uTexture      = pglGetUniformLocation(g_shaderProgram, "uTexture");
    g_uLightPosView = pglGetUniformLocation(g_shaderProgram, "uLightPosView");
    g_uIsSun        = pglGetUniformLocation(g_shaderProgram, "uIsSun");
    g_uLightEnabled = pglGetUniformLocation(g_shaderProgram, "uLightEnabled");
    g_uShininess    = pglGetUniformLocation(g_shaderProgram, "uShininess");
    g_uSpecStrength = pglGetUniformLocation(g_shaderProgram, "uSpecStrength");
    g_shaderReady = 1;
}

/* 加载 24 位无压缩 BMP 图片并创建开放图形库纹理 */
static GLuint loadBmpTexture(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }

    unsigned char header[54];
    if (fread(header, 1, 54, fp) != 54 || header[0] != 'B' || header[1] != 'M') {
        fclose(fp);
        return 0;
    }

    unsigned int dataOffset = *(unsigned int *)&header[10];
    int width  = *(int *)&header[18];
    int height = *(int *)&header[22];
    unsigned short bpp = *(unsigned short *)&header[28];

    if (width <= 0 || height <= 0 || bpp != 24) {
        fclose(fp);
        return 0;
    }

    int rowStride = (width * 3 + 3) & ~3;
    unsigned char *raw = (unsigned char *)malloc((size_t)rowStride * (size_t)height);
    unsigned char *rgb = (unsigned char *)malloc((size_t)width * (size_t)height * 3);
    if (!raw || !rgb) {
        free(raw);
        free(rgb);
        fclose(fp);
        return 0;
    }

    fseek(fp, (long)dataOffset, SEEK_SET);
    fread(raw, 1, (size_t)rowStride * (size_t)height, fp);
    fclose(fp);

    /* 将 BMP 的 BGR 顺序转换为 RGB */
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            unsigned char *src = raw + y * rowStride + x * 3;
            unsigned char *dst = rgb + (y * width + x) * 3;
            dst[0] = src[2];
            dst[1] = src[1];
            dst[2] = src[0];
        }
    }
    free(raw);

    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);

    free(rgb);
    return texId;
}

/* 设置简洁的中文窗口标题 */
static void updateWindowTitle(void)
{
    SetWindowTextW(g_hwnd, L"实验二 - 太阳系光照与纹理");
}

/* 使用 Win32 GDI 将单个中文名称预渲染为带透明通道的 OpenGL 纹理 */
static GLuint createChineseLabelTexture(const wchar_t *text, int w, int h)
{
    BITMAPINFO bmi;
    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h; /* 自顶向下 */
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    unsigned char *bits = NULL;
    HDC memDC = CreateCompatibleDC(g_hdc);
    HBITMAP bmp = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, bmp);

    ZeroMemory(bits, (size_t)w * (size_t)h * 4);

    HFONT font = CreateFontW(
        -32, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        GB2312_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, FF_DONTCARE | DEFAULT_PITCH, L"Microsoft YaHei"
    );
    HFONT oldFont = (HFONT)SelectObject(memDC, font);
    SetBkMode(memDC, TRANSPARENT);
    SetTextColor(memDC, RGB(255, 255, 255));

    RECT rc = { 0, 0, w, h };
    DrawTextW(memDC, text, -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    /* 将 GDI 抗锯齿灰度转为 RGBA（文字高亮暖白，背景完全透明） */
    unsigned char *rgba = (unsigned char *)malloc((size_t)w * (size_t)h * 4);
    for (int i = 0; i < w * h; ++i) {
        unsigned char lum = bits[i * 4 + 1]; /* G 通道亮度作为 Alpha */
        rgba[i * 4 + 0] = 255;
        rgba[i * 4 + 1] = 248;
        rgba[i * 4 + 2] = 210;
        rgba[i * 4 + 3] = lum;
    }

    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);

    free(rgba);
    SelectObject(memDC, oldFont);
    DeleteObject(font);
    SelectObject(memDC, oldBmp);
    DeleteObject(bmp);
    DeleteDC(memDC);
    return texId;
}

/* 初始化“太阳 / 地球 / 月球”三张中文标签纹理 */
static void initBitmapFont(void)
{
    g_labelTex[0] = createChineseLabelTexture(L"太阳", g_labelW, g_labelH);
    g_labelTex[1] = createChineseLabelTexture(L"地球", g_labelW, g_labelH);
    g_labelTex[2] = createChineseLabelTexture(L"月球", g_labelW, g_labelH);
}

/* 仅在选中天体时，于屏幕左上角绘制对应的中文名称 */
static void drawSelectedChineseLabel(int index)
{
    if (index < 0 || index >= 3 || !g_labelTex[index]) {
        return;
    }

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, g_width, 0, g_height, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindTexture(GL_TEXTURE_2D, g_labelTex[index]);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    float x = 20.0f;
    float y = (float)g_height - 16.0f - (float)g_labelH;
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(x,            y);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(x + g_labelW, y);
        glTexCoord2f(1.0f, 0.0f); glVertex2f(x + g_labelW, y + g_labelH);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(x,            y + g_labelH);
    glEnd();

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

/* 根据公转角度更新地球与月球的世界坐标 */
static void updateBodyPositions(void)
{
    float eRad = g_earthOrbitAngle * (float)(M_PI / 180.0);
    float mRad = g_moonOrbitAngle * (float)(M_PI / 180.0);

    g_bodies[0].pos[0] = 0.0f;
    g_bodies[0].pos[1] = 0.0f;
    g_bodies[0].pos[2] = 0.0f;

    g_bodies[1].pos[0] = g_bodies[0].pos[0] + 4.2f * cosf(eRad);
    g_bodies[1].pos[1] = 0.0f;
    g_bodies[1].pos[2] = g_bodies[0].pos[2] + 4.2f * sinf(eRad);

    g_bodies[2].pos[0] = g_bodies[1].pos[0] + 1.55f * cosf(mRad);
    g_bodies[2].pos[1] = 0.0f;
    g_bodies[2].pos[2] = g_bodies[1].pos[2] + 1.55f * sinf(mRad);
}

/* 设置当前相机视图矩阵 */
static void applyCameraTransform(void)
{
    float yawRad = g_camYaw * (float)(M_PI / 180.0);
    float pitchRad = g_camPitch * (float)(M_PI / 180.0);

    float camX = g_camDist * cosf(pitchRad) * sinf(yawRad);
    float camY = g_camDist * sinf(pitchRad);
    float camZ = g_camDist * cosf(pitchRad) * cosf(yawRad);

    gluLookAt(camX, camY, camZ, 0.8, 0.0, 0.0, 0.0, 1.0, 0.0);
}

/* 为被选中的球体绘制面向相机的外围轮廓边界线（不改变球体自身明暗） */
static void drawSelectionOutline(int index)
{
    if (index < 0 || index >= 3) {
        return;
    }

    GLfloat mv[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, mv);

    /* 从当前视图矩阵提取相机右向量与上向量，使轮廓环始终正对屏幕 */
    float rightX = mv[0], rightY = mv[4], rightZ = mv[8];
    float upX    = mv[1], upY    = mv[5], upZ    = mv[9];

    float cx = g_bodies[index].pos[0];
    float cy = g_bodies[index].pos[1];
    float cz = g_bodies[index].pos[2];
    float r  = g_bodies[index].radius * 1.08f;

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(2.2f);
    glColor3f(0.30f, 0.88f, 1.00f);

    glBegin(GL_LINE_LOOP);
    const int segs = 72;
    for (int i = 0; i < segs; ++i) {
        float a = (float)(2.0 * M_PI) * (float)i / (float)segs;
        float ca = cosf(a) * r;
        float sa = sinf(a) * r;
        glVertex3f(
            cx + rightX * ca + upX * sa,
            cy + rightY * ca + upY * sa,
            cz + rightZ * ca + upZ * sa
        );
    }
    glEnd();
    glDisable(GL_LINE_SMOOTH);
}

/* 鼠标左键点击：通过射线与球体相交检测拾取天体 */
static void pickBodyAtMouse(int mouseX, int mouseY)
{
    GLdouble modelview[16];
    GLdouble projection[16];
    GLint viewport[4];

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)g_width / (double)(g_height > 0 ? g_height : 1), 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    applyCameraTransform();

    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);

    GLdouble winX = (GLdouble)mouseX;
    GLdouble winY = (GLdouble)viewport[3] - (GLdouble)mouseY;

    GLdouble nearX, nearY, nearZ;
    GLdouble farX, farY, farZ;
    gluUnProject(winX, winY, 0.0, modelview, projection, viewport, &nearX, &nearY, &nearZ);
    gluUnProject(winX, winY, 1.0, modelview, projection, viewport, &farX, &farY, &farZ);

    double dx = farX - nearX;
    double dy = farY - nearY;
    double dz = farZ - nearZ;
    double dLen = sqrt(dx * dx + dy * dy + dz * dz);
    if (dLen < 1e-8) {
        return;
    }
    dx /= dLen; dy /= dLen; dz /= dLen;

    int hitIndex = -1;
    double bestT = 1e9;

    for (int i = 0; i < 3; ++i) {
        double ocX = nearX - g_bodies[i].pos[0];
        double ocY = nearY - g_bodies[i].pos[1];
        double ocZ = nearZ - g_bodies[i].pos[2];
        double b = ocX * dx + ocY * dy + ocZ * dz;
        double c = ocX * ocX + ocY * ocY + ocZ * ocZ - (double)g_bodies[i].radius * (double)g_bodies[i].radius;
        double disc = b * b - c;
        if (disc >= 0.0) {
            double t = -b - sqrt(disc);
            if (t > 0.0 && t < bestT) {
                bestT = t;
                hitIndex = i;
            }
        }
    }

    g_selectedIndex = hitIndex;
    updateWindowTitle();
}

/* 渲染一帧完整场景 */
static void renderScene(void)
{
    if (g_width <= 0 || g_height <= 0) {
        return;
    }

    updateBodyPositions();

    glViewport(0, 0, g_width, g_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)g_width / (double)(g_height > 0 ? g_height : 1), 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    applyCameraTransform();

    /* 计算太阳在当前观察空间中的位置，供着色器光照使用 */
    GLfloat mv[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, mv);
    float sx = g_bodies[0].pos[0], sy = g_bodies[0].pos[1], sz = g_bodies[0].pos[2];
    float lightViewX = mv[0] * sx + mv[4] * sy + mv[8]  * sz + mv[12];
    float lightViewY = mv[1] * sx + mv[5] * sy + mv[9]  * sz + mv[13];
    float lightViewZ = mv[2] * sx + mv[6] * sy + mv[10] * sz + mv[14];

    /* 固定管线太阳点光源（仅在着色器不可用时作为后备） */
    GLfloat lightPos[] = { sx, sy, sz, 1.0f };
    GLfloat lightAmb[] = { 0.07f, 0.07f, 0.08f, 1.0f };
    GLfloat lightDif[] = { 1.00f, 0.96f, 0.88f, 1.0f };
    GLfloat lightSpc[] = { 0.75f, 0.72f, 0.66f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpc);
    if (g_sunLightOn) {
        glEnable(GL_LIGHT0);
    } else {
        glDisable(GL_LIGHT0);
    }

    glEnable(GL_TEXTURE_2D);

    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glTranslatef(g_bodies[i].pos[0], g_bodies[i].pos[1], g_bodies[i].pos[2]);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glRotatef(g_spinAngle * (i == 0 ? 0.4f : (i == 1 ? 1.5f : 0.8f)), 0.0f, 0.0f, 1.0f);

        glBindTexture(GL_TEXTURE_2D, g_bodies[i].texId);

        if (g_shaderReady) {
            glDisable(GL_LIGHTING);
            pglUseProgram(g_shaderProgram);
            pglUniform1i(g_uTexture, 0);
            pglUniform3f(g_uLightPosView, lightViewX, lightViewY, lightViewZ);
            pglUniform1i(g_uIsSun, (i == 0) ? 1 : 0);
            pglUniform1i(g_uLightEnabled, g_sunLightOn ? 1 : 0);
            /* 地球海洋具有更明显镜面高光，月球表面更粗糙以漫反射为主 */
            pglUniform1f(g_uShininess, (i == 1) ? 42.0f : 14.0f);
            pglUniform1f(g_uSpecStrength, (i == 1) ? 0.42f : 0.10f);
        } else {
            if (i == 0) {
                glDisable(GL_LIGHTING);
                if (g_sunLightOn) glColor3f(1.0f, 1.0f, 1.0f);
                else              glColor3f(0.14f, 0.14f, 0.14f);
            } else {
                glEnable(GL_LIGHTING);
                GLfloat matDiff[] = { 1.0f, 1.0f, 1.0f, 1.0f };
                GLfloat matSpec[] = { (i == 1) ? 0.42f : 0.10f, (i == 1) ? 0.42f : 0.10f, (i == 1) ? 0.42f : 0.10f, 1.0f };
                GLfloat matEmis[] = { 0.0f, 0.0f, 0.0f, 1.0f };
                glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, matDiff);
                glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
                glMaterialf(GL_FRONT, GL_SHININESS, (i == 1) ? 42.0f : 14.0f);
                glMaterialfv(GL_FRONT, GL_EMISSION, matEmis);
            }
        }

        gluSphere(g_quadric, g_bodies[i].radius, 64, 48);
        glPopMatrix();
    }

    if (g_shaderReady) {
        pglUseProgram(0);
    }

    /* 若有选中球体，则绘制外围边界线并在左上角显示中文名称 */
    if (g_selectedIndex >= 0 && g_selectedIndex < 3) {
        drawSelectionOutline(g_selectedIndex);
        drawSelectedChineseLabel(g_selectedIndex);
    }

    SwapBuffers(g_hdc);
}

/* 初始化开放图形库、纹理、着色器与字体 */
static int initOpenGL(HWND hwnd)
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

    glClearColor(0.02f, 0.03f, 0.06f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);

    g_quadric = gluNewQuadric();
    gluQuadricTexture(g_quadric, GL_TRUE);
    gluQuadricNormals(g_quadric, GLU_SMOOTH);

    g_bodies[0].texId = loadBmpTexture("textures/sun.bmp");
    g_bodies[1].texId = loadBmpTexture("textures/earth.bmp");
    g_bodies[2].texId = loadBmpTexture("textures/moon.bmp");

    initShaders();
    initBitmapFont();
    return 0;
}

/* 释放资源 */
static void cleanupOpenGL(void)
{
    if (g_quadric) {
        gluDeleteQuadric(g_quadric);
        g_quadric = NULL;
    }
    for (int i = 0; i < 3; ++i) {
        if (g_labelTex[i]) {
            glDeleteTextures(1, &g_labelTex[i]);
            g_labelTex[i] = 0;
        }
    }
    for (int i = 0; i < 3; ++i) {
        if (g_bodies[i].texId) {
            glDeleteTextures(1, &g_bodies[i].texId);
            g_bodies[i].texId = 0;
        }
    }
    if (g_shaderProgram && pglDeleteProgram) {
        pglDeleteProgram(g_shaderProgram);
        g_shaderProgram = 0;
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

/* 窗口消息处理 */
static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        g_width = LOWORD(lParam);
        g_height = HIWORD(lParam);
        return 0;

    case WM_LBUTTONDOWN:
        g_leftDragging = 1;
        g_leftMoved = 0;
        g_downX = g_lastMouseX = GET_X_LPARAM(lParam);
        g_downY = g_lastMouseY = GET_Y_LPARAM(lParam);
        SetCapture(hwnd);
        return 0;

    case WM_LBUTTONUP:
        if (g_leftDragging) {
            g_leftDragging = 0;
            ReleaseCapture();
            if (!g_leftMoved) {
                pickBodyAtMouse(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            }
        }
        return 0;

    case WM_RBUTTONDOWN:
        g_rightDragging = 1;
        g_lastMouseX = GET_X_LPARAM(lParam);
        g_lastMouseY = GET_Y_LPARAM(lParam);
        SetCapture(hwnd);
        return 0;

    case WM_RBUTTONUP:
        if (g_rightDragging) {
            g_rightDragging = 0;
            ReleaseCapture();
        }
        return 0;

    case WM_MOUSEMOVE:
        if (g_leftDragging || g_rightDragging) {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            if (g_leftDragging) {
                int dx0 = x - g_downX;
                int dy0 = y - g_downY;
                if (dx0 * dx0 + dy0 * dy0 > 16) {
                    g_leftMoved = 1;
                }
            }
            g_camYaw += (float)(x - g_lastMouseX) * 0.45f;
            g_camPitch += (float)(y - g_lastMouseY) * 0.35f;
            if (g_camPitch > 80.0f) g_camPitch = 80.0f;
            if (g_camPitch < -80.0f) g_camPitch = -80.0f;
            g_lastMouseX = x;
            g_lastMouseY = y;
        }
        return 0;

    case WM_MOUSEWHEEL: {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        g_camDist -= (float)delta / 240.0f;
        if (g_camDist < 4.5f) g_camDist = 4.5f;
        if (g_camDist > 26.0f) g_camDist = 26.0f;
        return 0;
    }

    case WM_KEYDOWN:
        switch (wParam) {
        case VK_ESCAPE:
            PostQuitMessage(0);
            break;
        case VK_SPACE:
            g_paused = !g_paused;
            break;
        case 'L':
            g_sunLightOn = !g_sunLightOn;
            break;
        case 'R':
            g_camYaw = 18.0f;
            g_camPitch = 20.0f;
            g_camDist = 11.5f;
            g_sunLightOn = 1;
            g_selectedIndex = -1;
            updateWindowTitle();
            break;
        default:
            break;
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

    const char *className = "HW02_SolarSystem_Window";
    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = className;

    if (!RegisterClassA(&wc)) {
        return -1;
    }

    RECT rect = { 0, 0, g_width, g_height };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    g_hwnd = CreateWindowA(
        className,
        "HW02 - 22651172",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!g_hwnd) return -1;

    if (initOpenGL(g_hwnd) != 0) {
        cleanupOpenGL();
        DestroyWindow(g_hwnd);
        return -1;
    }

    updateWindowTitle();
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
            g_earthOrbitAngle += 18.0f * dt;
            g_moonOrbitAngle  += 75.0f * dt;
            g_spinAngle       += 40.0f * dt;
        }

        renderScene();
        Sleep(10);
    }

    cleanupOpenGL();
    return 0;
}
