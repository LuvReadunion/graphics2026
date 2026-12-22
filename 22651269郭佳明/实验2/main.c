/*
 * 实验二 · Sun, Earth and Moon
 * 基于 GLFW 复现参考实现的 3D 太阳 / 地球 / 月球场景：
 *   - 三个带 24 位 BMP 纹理的球体，GLSL 1.20 顶点 + 片元着色器；
 *   - 太阳作为点光源，片元着色器内做 Blinn-Phong 光照，太阳自身自发光；
 *   - 鼠标左键单击射线拾取球体，拖动环绕轨道视角，滚轮缩放；
 *   - L 切换光照 / 纯纹理，R 复位视角与选中状态，ESC 退出；
 *   - 天体绕轨道公转：地球绕太阳、月球绕地球做圆周运动；
 *   - 浮层 UI：科幻风格——蓝色荧光等宽字体、荧光蓝倒角（切角）矩形框，
 *     含标题卡、状态徽标、可点击天体列表与底部操作条。
 *
 * 与 freeglut 参考版的差异：
 *   - 窗口与输入改用 GLFW（与实验一保持同一套工具链），OpenGL 入口用
 *     glfwGetProcAddress 动态加载；
 *   - 文本用自绘科幻字体图集（Agency FB Bold 渲染成白字黑底 BMP）贴图四边形绘制，
 *     叠加加色辉光模拟荧光；
 *   - 纹理的 mipmap 链自行用盒式滤波逐级生成，不依赖 GLU；
 *   - 界面不是整条的顶栏 / 底栏，而是浮在场景上的四个面板，且右侧
 *     天体列表可以直接点击选中；
 *   - 选中球体时在片元着色器中叠加青色菲涅耳轮廓光，而不是简单提亮。
 */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

#include <GLFW/glfw3.h>
#include <GL/glext.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "font_atlas.h"

/* 部分头文件不保证暴露这些较新的枚举 */
#ifndef GL_BGR
#define GL_BGR 0x80E0
#endif
#ifndef GL_RGB8
#define GL_RGB8 0x8051
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

#define PI 3.14159265358979323846f
#define BODY_COUNT 3
#define SLICES 96
#define STACKS 48
#define NEAR_PLANE 0.1f

#define FONT_K_UNIT (10.0f / (float)FONT_GLYPH_H) /* 图集 1 像素对应的屏幕像素（scale=1 时字高 10px） */

/* ------------------------------------------------------------------------- */
/* 动态加载 GL 2.1 着色器入口（Windows 的 opengl32 只导出 GL 1.1）             */
/* ------------------------------------------------------------------------- */
#define SHADER_API(X) \
    X(PFNGLCREATESHADERPROC, glCreateShader) \
    X(PFNGLSHADERSOURCEPROC, glShaderSource) \
    X(PFNGLCOMPILESHADERPROC, glCompileShader) \
    X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
    X(PFNGLDELETESHADERPROC, glDeleteShader) \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
    X(PFNGLATTACHSHADERPROC, glAttachShader) \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
    X(PFNGLDELETEPROGRAMPROC, glDeleteProgram) \
    X(PFNGLUSEPROGRAMPROC, glUseProgram) \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
    X(PFNGLGETATTRIBLOCATIONPROC, glGetAttribLocation) \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
    X(PFNGLDISABLEVERTEXATTRIBARRAYPROC, glDisableVertexAttribArray) \
    X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) \
    X(PFNGLUNIFORM1IPROC, glUniform1i) \
    X(PFNGLUNIFORM1FPROC, glUniform1f) \
    X(PFNGLUNIFORM3FPROC, glUniform3f) \
    X(PFNGLUNIFORMMATRIX3FVPROC, glUniformMatrix3fv) \
    X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv)

#define DECLARE_GL(type, name) static type name;
SHADER_API(DECLARE_GL)
#undef DECLARE_GL

/* ------------------------------------------------------------------------- */
/* 数据结构                                                                  */
/* ------------------------------------------------------------------------- */
typedef struct { float x, y, z; } Vec3;

typedef struct {
    const char *name;
    const char *map_path;
    Vec3 center;          /* 当前位置（每帧由轨道角计算） */
    Vec3 orbit_center;    /* 公转中心 */
    float orbit_radius;   /* 公转轨道半径，0 表示不自转轨道 */
    float orbit_speed;    /* 角速度 rad/s */
    float orbit_angle;    /* 当前轨道角 */
    float radius, meridian, shine;
    GLuint texture;
} Body;

typedef struct {
    Vec3 eye, right, up, back;
    float half_width, half_height;
} Camera;

typedef struct {
    float pos[3];
    float normal[3];
    float texcoord[2];
} SphereVertex;

/* 尺寸比例：太阳 : 地球 : 月球 ≈ 1.40 : 0.42 : 0.16；地球轨半径 3.3，月球绕地 1.10 */
static Body g_bodies[BODY_COUNT] = {
    {"Sun",   "assets/sun.bmp",   {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.00f, 0.00f,
     1.40f, -25.0f, 0.00f, 0},
    {"Earth", "assets/earth.bmp", {3.30f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, 3.30f, 0.30f, 0.00f,
     0.42f, -28.0f, 0.08f, 0},
    {"Moon",  "assets/moon.bmp",  {4.25f, 0.0f, 0.57f}, {3.30f, 0.0f, 0.0f}, 1.10f, 1.20f, 0.55f,
     0.16f,  12.0f, 0.02f, 0}
};
static void reset_orbits(void)
{
    g_bodies[0].orbit_angle = 0.0f;
    g_bodies[1].orbit_angle = 0.0f;
    g_bodies[2].orbit_angle = 0.55f;
}
static const Body *const g_sun = &g_bodies[0];

static GLFWwindow *g_window = NULL;
static int g_width = 1024, g_height = 640;
static int g_needRedraw = 1;

static float g_yaw, g_pitch, g_distance;
static int g_selected = -1;
static int g_lightingEnabled = 1;
static int g_paused = 0;

static int g_mouseDown, g_dragging;
static int g_pressX, g_pressY, g_lastX, g_lastY;

static GLuint g_program = 0;
static GLuint g_fontTexture = 0;
static GLint g_uProjection, g_uModelView, g_uNormalMatrix;
static GLint g_uSurfaceMap, g_uSunPositionEye, g_uEyePositionEye;
static GLint g_uLightingEnabled, g_uEmissive, g_uShininess, g_uSelected;
static GLint g_aPosition, g_aNormal, g_aTexCoord;

static SphereVertex *g_sphereVertices = NULL;
static size_t g_sphereVertexCount = 0;

static char g_executableDir[1024];
static char g_diagnostic[2304];

/* ------------------------------------------------------------------------- */
/* 数学与相机                                                                */
/* ------------------------------------------------------------------------- */
static Vec3 subtract(Vec3 a, Vec3 b)
{
    return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

static float dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static float clampf(float value, float low, float high)
{
    return fmaxf(low, fminf(high, value));
}

static Camera make_camera(void)
{
    float s = sinf(g_yaw), c = cosf(g_yaw);
    float sp = sinf(g_pitch), cp = cosf(g_pitch);
    float aspect = (float)g_width / (float)g_height;
    Camera view = {
        .eye = {g_distance * s * cp, g_distance * sp, g_distance * c * cp},
        .right = {c, 0.0f, -s},
        .up = {-s * sp, cp, -c * sp},
        .back = {s * cp, sp, c * cp},
        .half_width = 0.39f * fmaxf(1.4f, aspect),
    };
    view.half_height = view.half_width / aspect;
    return view;
}

/* 用固定管线矩阵栈设置相机（同时供着色器读取矩阵） */
static void set_view(Camera view)
{
    const GLfloat rotation[] = {
        view.right.x, view.up.x, view.back.x, 0.0f,
        view.right.y, view.up.y, view.back.y, 0.0f,
        view.right.z, view.up.z, view.back.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-NEAR_PLANE * view.half_width, NEAR_PLANE * view.half_width,
              -NEAR_PLANE * view.half_height, NEAR_PLANE * view.half_height,
              NEAR_PLANE, 80.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(rotation);
    glTranslatef(-view.eye.x, -view.eye.y, -view.eye.z);
}

/* 屏幕像素坐标 -> 射线，与各球体求交，返回最近命中的球体序号 */
static int pick_body(int x, int y)
{
    Camera view = make_camera();
    float u = (2.0f * (x + 0.5f) / g_width - 1.0f) * view.half_width;
    float v = (1.0f - 2.0f * (y + 0.5f) / g_height) * view.half_height;
    Vec3 ray = {
        u * view.right.x + v * view.up.x - view.back.x,
        u * view.right.y + v * view.up.y - view.back.y,
        u * view.right.z + v * view.up.z - view.back.z,
    };
    float a = dot(ray, ray);
    float nearest = INFINITY;
    int hit = -1;

    for (int i = 0; i < BODY_COUNT; ++i) {
        Vec3 offset = subtract(view.eye, g_bodies[i].center);
        float b = dot(ray, offset);
        float c = dot(offset, offset) - g_bodies[i].radius * g_bodies[i].radius;
        float discriminant = b * b - a * c;
        if (discriminant < 0.0f) continue;
        float root = sqrtf(discriminant);
        float t = (-b - root) / a;
        if (t < NEAR_PLANE) t = (-b + root) / a;
        if (t >= NEAR_PLANE && t < nearest) {
            nearest = t;
            hit = i;
        }
    }
    return hit;
}

/* ------------------------------------------------------------------------- */
/* 资源路径与文件读取                                                        */
/* ------------------------------------------------------------------------- */
static void init_executable_dir(void)
{
    g_executableDir[0] = '\0';
#ifdef _WIN32
    char path[MAX_PATH];
    DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return;
    char *slash = strrchr(path, '\\');
    if (!slash) slash = strrchr(path, '/');
    if (!slash) return;
    slash[1] = '\0';
    snprintf(g_executableDir, sizeof(g_executableDir), "%s", path);
#else
    char path[1024];
    ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (length <= 0) return;
    path[length] = '\0';
    char *slash = strrchr(path, '/');
    if (!slash) return;
    slash[1] = '\0';
    snprintf(g_executableDir, sizeof(g_executableDir), "%s", path);
#endif
}

/* 先按当前工作目录找 assets/...，找不到再到可执行文件旁边找 */
static FILE *open_asset(const char *relative_path)
{
    FILE *file = fopen(relative_path, "rb");
    if (file) return file;
    if (g_executableDir[0] == '\0') return NULL;
    char full[1400];
    if (snprintf(full, sizeof(full), "%s%s", g_executableDir, relative_path) >= (int)sizeof(full))
        return NULL;
    return fopen(full, "rb");
}

static uint32_t read_u32(const unsigned char *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 |
           (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

/* 读取未压缩、自底向上的 24 位 BMP；每行 BGR 按 4 字节对齐 */
static GLuint load_texture(const char *path)
{
    FILE *file = open_asset(path);
    if (!file) return 0;

    unsigned char header[54];
    GLuint texture = 0;
    if (fread(header, 1, sizeof(header), file) == sizeof(header)) {
        uint32_t offset = read_u32(header + 10);
        uint32_t w = read_u32(header + 18), h = read_u32(header + 22);
        if (header[0] == 'B' && header[1] == 'M' && read_u32(header + 14) == 40 &&
            read_u32(header + 26) == 0x00180001u && read_u32(header + 30) == 0 &&
            w > 0 && w <= 8192 && h > 0 && h <= 8192 && offset >= sizeof(header) &&
            offset <= INT32_MAX && fseek(file, (long)offset, SEEK_SET) == 0) {
            size_t stride = (3u * w + 3u) & ~3u;
            unsigned char *pixels = malloc(stride * h);
            if (pixels && fread(pixels, stride, h, file) == h) {
                glGenTextures(1, &texture);
                glBindTexture(GL_TEXTURE_2D, texture);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, (GLsizei)w, (GLsizei)h, 0,
                             GL_BGR, GL_UNSIGNED_BYTE, pixels);

                /* 手工生成 mipmap 链：每次把上一级按 2x2 盒式滤波减半 */
                int level = 1;
                int prev_w = (int)w, prev_h = (int)h;
                unsigned char *prev = malloc(stride * h);
                if (prev) memcpy(prev, pixels, stride * h);
                while (prev && (prev_w > 1 || prev_h > 1)) {
                    int next_w = prev_w > 1 ? prev_w / 2 : 1;
                    int next_h = prev_h > 1 ? prev_h / 2 : 1;
                    size_t next_stride = (size_t)next_w * 3;
                    unsigned char *next = malloc(next_stride * next_h);
                    if (!next) { free(prev); prev = NULL; break; }
                    for (int y = 0; y < next_h; ++y) {
                        for (int x = 0; x < next_w; ++x) {
                            int x0 = x * 2, y0 = y * 2;
                            int x1 = x0 + 1 < prev_w ? x0 + 1 : x0;
                            int y1 = y0 + 1 < prev_h ? y0 + 1 : y0;
                            size_t r0 = (size_t)y0 * (size_t)prev_w * 3;
                            size_t r1 = (size_t)y1 * (size_t)prev_w * 3;
                            for (int ch = 0; ch < 3; ++ch) {
                                unsigned a = prev[r0 + (size_t)x0 * 3 + ch];
                                unsigned b = prev[r0 + (size_t)x1 * 3 + ch];
                                unsigned c = prev[r1 + (size_t)x0 * 3 + ch];
                                unsigned d = prev[r1 + (size_t)x1 * 3 + ch];
                                next[(size_t)y * next_stride + (size_t)x * 3 + ch] =
                                    (unsigned char)((a + b + c + d + 2) / 4);
                            }
                        }
                    }
                    glTexImage2D(GL_TEXTURE_2D, level, GL_RGB8, next_w, next_h, 0,
                                 GL_BGR, GL_UNSIGNED_BYTE, next);
                    free(prev);
                    prev = next;
                    prev_w = next_w;
                    prev_h = next_h;
                    ++level;
                }
                free(prev);
                free(pixels);
            } else {
                free(pixels);
            }
        }
    }
    fclose(file);
    return texture;
}

/* 读取科幻字体图集 BMP（24 位，白字黑底），按亮度生成 GL_ALPHA 纹理 */
static GLuint load_font_texture(const char *path)
{
    FILE *file = open_asset(path);
    if (!file) return 0;
    unsigned char header[54];
    GLuint texture = 0;
    if (fread(header, 1, sizeof(header), file) == sizeof(header)) {
        uint32_t offset = read_u32(header + 10);
        uint32_t w = read_u32(header + 18), h = read_u32(header + 22);
        if (header[0] == 'B' && header[1] == 'M' && read_u32(header + 14) == 40 &&
            read_u32(header + 26) == 0x00180001u && read_u32(header + 30) == 0 &&
            w > 0 && w <= 8192 && h > 0 && h <= 8192 && offset >= sizeof(header) &&
            offset <= INT32_MAX && fseek(file, (long)offset, SEEK_SET) == 0) {
            size_t stride = (3u * w + 3u) & ~3u;
            unsigned char *pixels = malloc(stride * h);
            if (pixels && fread(pixels, stride, h, file) == h) {
                unsigned char *alpha = malloc((size_t)w * h);
                if (alpha) {
                    for (uint32_t y = 0; y < h; ++y) {
                        for (uint32_t x = 0; x < w; ++x) {
                            const unsigned char *px = pixels + (size_t)y * stride + (size_t)x * 3;
                            /* 白色字形：取 RGB 最大分量作为覆盖率 */
                            unsigned v = px[0] > px[1] ? px[0] : px[1];
                            if (px[2] > v) v = px[2];
                            alpha[(size_t)y * w + x] = (unsigned char)v;
                        }
                    }
                    glGenTextures(1, &texture);
                    glBindTexture(GL_TEXTURE_2D, texture);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, (GLsizei)w, (GLsizei)h, 0,
                                 GL_ALPHA, GL_UNSIGNED_BYTE, alpha);
                    free(alpha);
                }
            }
            free(pixels);
        }
    }
    fclose(file);
    return texture;
}

/* ------------------------------------------------------------------------- */
/* 着色器                                                                    */
/* ------------------------------------------------------------------------- */
static GLuint compile_shader(GLenum type, const char *path)
{
    FILE *file = open_asset(path);
    if (!file) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Cannot read %s.", path);
        return 0;
    }
    char source[8192];
    size_t length = fread(source, 1, sizeof(source) - 1, file);
    int complete = feof(file) && !ferror(file);
    fclose(file);
    if (!complete || length == 0) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Invalid shader file %s.", path);
        return 0;
    }
    source[length] = '\0';
    const GLchar *text = source;
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, NULL);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok) return shader;

    char log[2048];
    glGetShaderInfoLog(shader, sizeof(log), NULL, log);
    snprintf(g_diagnostic, sizeof(g_diagnostic), "%s\n%s", path, log);
    glDeleteShader(shader);
    return 0;
}

static GLuint make_program(void)
{
#define LOAD_GL(type, name) \
    name = (type)(void (*)(void))glfwGetProcAddress(#name); \
    if (!name) { \
        snprintf(g_diagnostic, sizeof(g_diagnostic), "OpenGL 2.1 is required (missing %s).", #name); \
        return 0; \
    }
    SHADER_API(LOAD_GL)
#undef LOAD_GL

    GLuint vertex = compile_shader(GL_VERTEX_SHADER, "assets/sphere.vert");
    if (!vertex) return 0;
    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, "assets/sphere.frag");
    if (!fragment) {
        glDeleteShader(vertex);
        return 0;
    }
    GLuint linked = glCreateProgram();
    glAttachShader(linked, vertex);
    glAttachShader(linked, fragment);
    glLinkProgram(linked);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint ok = 0;
    glGetProgramiv(linked, GL_LINK_STATUS, &ok);
    if (ok) return linked;
    glGetProgramInfoLog(linked, sizeof(g_diagnostic), NULL, g_diagnostic);
    glDeleteProgram(linked);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* 球体网格（客户端顶点数组：位置 3 + 法线 3 + 纹理坐标 2）                   */
/* ------------------------------------------------------------------------- */
static void sphere_point(SphereVertex *out, float u, float v)
{
    float longitude = (2.0f * u - 1.0f) * PI;
    /* BMP 第一行是图片顶部（北极），而纹理坐标 v = 0 采样底部，因此翻转 v，
       让球体北极对应贴图上沿，贴图正立 */
    float latitude = (v - 0.5f) * PI;
    float radial = cosf(latitude);
    out->pos[0] = radial * sinf(longitude);
    out->pos[1] = sinf(latitude);
    out->pos[2] = radial * cosf(longitude);
    out->normal[0] = out->pos[0];
    out->normal[1] = out->pos[1];
    out->normal[2] = out->pos[2];
    out->texcoord[0] = u;
    out->texcoord[1] = v;
}

static int build_sphere(void)
{
    g_sphereVertexCount = (size_t)STACKS * (size_t)SLICES * 6u;
    g_sphereVertices = malloc(g_sphereVertexCount * sizeof(SphereVertex));
    if (!g_sphereVertices) return 0;

    SphereVertex *p = g_sphereVertices;
    for (int row = 0; row < STACKS; ++row) {
        float v0 = (float)row / STACKS;
        float v1 = (float)(row + 1) / STACKS;
        for (int column = 0; column < SLICES; ++column) {
            float u0 = (float)column / SLICES;
            float u1 = (float)(column + 1) / SLICES;
            sphere_point(p++, u0, v0);
            sphere_point(p++, u0, v1);
            sphere_point(p++, u1, v1);
            sphere_point(p++, u0, v0);
            sphere_point(p++, u1, v1);
            sphere_point(p++, u1, v0);
        }
    }
    return 1;
}

/* ------------------------------------------------------------------------- */
/* 场景绘制                                                                  */
/* ------------------------------------------------------------------------- */
static void update_orbits(float dt)
{
    for (int i = 0; i < BODY_COUNT; ++i) {
        Body *body = &g_bodies[i];
        if (body->orbit_radius <= 0.0f) continue;
        body->orbit_angle += body->orbit_speed * dt;
        if (body->orbit_angle > 2.0f * PI) body->orbit_angle -= 2.0f * PI;
        /* 地球绕太阳，月球绕地球；轨道中心取对应天体当前位置 */
        if (i == 1) body->orbit_center = g_bodies[0].center;
        else if (i == 2) body->orbit_center = g_bodies[1].center;
        body->center.x = body->orbit_center.x + body->orbit_radius * cosf(body->orbit_angle);
        body->center.z = body->orbit_center.z + body->orbit_radius * sinf(body->orbit_angle);
        body->center.y = body->orbit_center.y;
        body->meridian += 18.0f * dt;
    }
}

static void draw_bodies(Camera view)
{
    Vec3 light = subtract(g_sun->center, view.eye);
    glUseProgram(g_program);
    glUniform3f(g_uSunPositionEye, dot(light, view.right), dot(light, view.up),
                dot(light, view.back));
    glUniform3f(g_uEyePositionEye, 0.0f, 0.0f, 0.0f);
    glUniform1i(g_uLightingEnabled, g_lightingEnabled);
    glUniform1i(g_uSurfaceMap, 0);

    glEnableVertexAttribArray((GLuint)g_aPosition);
    glEnableVertexAttribArray((GLuint)g_aNormal);
    glEnableVertexAttribArray((GLuint)g_aTexCoord);
    /* 客户端顶点数组模式下，指针必须是真实内存地址而不是 NULL，这里统一以首顶点为基址 */
    const unsigned char *base = (const unsigned char *)g_sphereVertices;
    glVertexAttribPointer((GLuint)g_aPosition, 3, GL_FLOAT, GL_FALSE,
                          sizeof(SphereVertex), base + offsetof(SphereVertex, pos));
    glVertexAttribPointer((GLuint)g_aNormal, 3, GL_FLOAT, GL_FALSE,
                          sizeof(SphereVertex), base + offsetof(SphereVertex, normal));
    glVertexAttribPointer((GLuint)g_aTexCoord, 2, GL_FLOAT, GL_FALSE,
                          sizeof(SphereVertex), base + offsetof(SphereVertex, texcoord));

    for (int i = 0; i < BODY_COUNT; ++i) {
        const Body *body = &g_bodies[i];
        glUniform1i(g_uEmissive, body == g_sun);
        glUniform1f(g_uShininess, body->shine);
        glUniform1f(g_uSelected, i == g_selected ? 1.0f : 0.0f);
        glBindTexture(GL_TEXTURE_2D, body->texture);

        glPushMatrix();
        glTranslatef(body->center.x, body->center.y, body->center.z);
        glRotatef(body->meridian, 0.0f, 1.0f, 0.0f);
        glScalef(body->radius, body->radius, body->radius);

        /* 从固定管线矩阵栈取出当前物体矩阵上传给着色器 */
        GLfloat modelview[16], projection[16];
        glGetFloatv(GL_MODELVIEW_MATRIX, modelview);
        glGetFloatv(GL_PROJECTION_MATRIX, projection);
        /* 模型矩阵只含平移 + 绕 Y 旋转 + 均匀缩放，取左上 3x3 即可，
           着色器内对法线归一化后与逆转置矩阵效果一致 */
        GLfloat normalMatrix[9] = {
            modelview[0], modelview[1], modelview[2],
            modelview[4], modelview[5], modelview[6],
            modelview[8], modelview[9], modelview[10],
        };
        glUniformMatrix4fv(g_uProjection, 1, GL_FALSE, projection);
        glUniformMatrix4fv(g_uModelView, 1, GL_FALSE, modelview);
        glUniformMatrix3fv(g_uNormalMatrix, 1, GL_FALSE, normalMatrix);

        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)g_sphereVertexCount);
        glPopMatrix();
    }

    glDisableVertexAttribArray((GLuint)g_aPosition);
    glDisableVertexAttribArray((GLuint)g_aNormal);
    glDisableVertexAttribArray((GLuint)g_aTexCoord);
    glUseProgram(0);
}

static void draw_grid(void)
{
    const float y = -1.55f;
    const float limit = 8.0f;
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = -16; i <= 16; ++i) {
        float line = (float)i * 0.5f;
        float opacity = 0.13f * (1.0f - fabsf(line) / limit);
        glColor4f(0.22f, 0.62f, 0.95f, 0.0f); glVertex3f(-limit, y, line);
        glColor4f(0.22f, 0.62f, 0.95f, opacity); glVertex3f(0.0f, y, line);
        glVertex3f(0.0f, y, line);
        glColor4f(0.22f, 0.62f, 0.95f, 0.0f); glVertex3f(limit, y, line);

        glVertex3f(line, y, -limit);
        glColor4f(0.22f, 0.62f, 0.95f, opacity); glVertex3f(line, y, 0.0f);
        glVertex3f(line, y, 0.0f);
        glColor4f(0.22f, 0.62f, 0.95f, 0.0f); glVertex3f(line, y, limit);
    }
    glEnd();

    /* 公转轨道：地球绕太阳、月球绕地球的轨迹 */
    glLineWidth(1.4f);
    for (int b = 1; b < BODY_COUNT; ++b) {
        const Body *body = &g_bodies[b];
        Vec3 c = body->orbit_center;
        glColor4f(0.25f, 0.75f, 1.0f, 0.42f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < SLICES * 2; ++i) {
            float angle = 2.0f * PI * i / (SLICES * 2);
            glVertex3f(c.x + body->orbit_radius * cosf(angle), c.y,
                       c.z + body->orbit_radius * sinf(angle));
        }
        glEnd();
    }
    glLineWidth(1.0f);

    if (g_selected < 0) return;
    const Body *body = &g_bodies[g_selected];
    glLineWidth(1.6f);
    glColor4f(0.30f, 0.85f, 1.0f, 0.95f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < SLICES; ++i) {
        float angle = 2.0f * PI * i / SLICES;
        float r = body->radius + 0.12f;
        glVertex3f(body->center.x + r * cosf(angle), y + 0.008f,
                   body->center.z + r * sinf(angle));
    }
    glEnd();
    glLineWidth(1.0f);
}

static void set_screen_view(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, g_width, g_height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void draw_background(void)
{
    /* 顶部深蓝、底部近黑的竖向渐变 */
    glBegin(GL_QUADS);
    glColor3f(0.006f, 0.016f, 0.045f);
    glVertex2i(0, 0);
    glVertex2i(g_width, 0);
    glColor3f(0.002f, 0.006f, 0.018f);
    glVertex2i(g_width, g_height);
    glVertex2i(0, g_height);
    glEnd();

    uint32_t seed = 20261221u;
    glBegin(GL_POINTS);
    for (int i = 0; i < 160; ++i) {
        seed = 1664525u * seed + 1013904223u;
        float x = (float)(seed >> 16) / 65536.0f;
        seed = 1664525u * seed + 1013904223u;
        float y = (float)(seed >> 16) / 65536.0f;
        float tint = (float)((seed >> 8) & 255u) / 255.0f;
        float alpha = 0.10f + 0.40f * (float)(seed & 255u) / 255.0f;
        glColor4f(0.45f + 0.35f * tint, 0.72f + 0.20f * tint, 1.0f, alpha);
        glVertex2f(x * g_width, y * g_height * 0.72f);
    }
    glEnd();
}

/* ------------------------------------------------------------------------- */
/* 屏幕叠加文字（科幻字体图集，用贴图四边形绘制荧光字）                        */
/* ------------------------------------------------------------------------- */
static float text_width(const char *text, float scale)
{
    float w = 0.0f;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p)
        w += FONT_TABLE[*p < 128 ? *p : 127].adv;
    return w * scale * FONT_K_UNIT;
}

/* 科幻字体：从图集取每个字形的矩形贴图，先叠加四向偏移的加色辉光，再画荧光蓝字芯 */
static void draw_text(float x, float baseline, float scale, float r, float g, float b,
                      const char *text)
{
    if (!g_fontTexture) return;
    const float k = scale * FONT_K_UNIT;          /* 每图集像素对应的屏幕像素 */
    const float top = baseline - (float)FONT_BASELINE * k;
    const float bottom = top + (float)FONT_ATLAS_H * k;

    glPushMatrix();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, g_fontTexture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    /* 荧光光晕：四向偏移的半透明副本，加色混合叠出辉光 */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    const float offs[4][2] = {{-1.6f, 0.0f}, {1.6f, 0.0f}, {0.0f, -1.6f}, {0.0f, 1.6f}};
    for (int pass = 0; pass < 5; ++pass) {
        int isCore = (pass == 4);
        float ox = isCore ? 0.0f : offs[pass][0];
        float oy = isCore ? 0.0f : offs[pass][1];
        if (isCore) glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(isCore ? r : r * 0.35f, isCore ? g : g * 0.70f, b, isCore ? 1.0f : 0.30f);
        float pen = x + ox;
        glBegin(GL_QUADS);
        for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
            const FontGlyph *glyph = &FONT_TABLE[*p < 128 ? *p : 127];
            if (glyph->w > 0) {
                float x0 = pen;
                float x1 = pen + (float)glyph->w * k;
                float u0 = (float)glyph->x / (float)FONT_ATLAS_W;
                float u1 = (float)(glyph->x + glyph->w) / (float)FONT_ATLAS_W;
                glTexCoord2f(u0, 0.0f); glVertex2f(x0, bottom + oy);
                glTexCoord2f(u1, 0.0f); glVertex2f(x1, bottom + oy);
                glTexCoord2f(u1, 1.0f); glVertex2f(x1, top + oy);
                glTexCoord2f(u0, 1.0f); glVertex2f(x0, top + oy);
            }
            pen += glyph->adv * k;
        }
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

/* 倒角矩形（切角矩形）路径：左上、右下切角，科幻 HUD 常用造型 */
static void chamfer_path(float x1, float y1, float x2, float y2, float c)
{
    glVertex2f(x1 + c, y1);
    glVertex2f(x2, y1);
    glVertex2f(x2, y2 - c);
    glVertex2f(x2 - c, y2);
    glVertex2f(x1, y2);
    glVertex2f(x1, y1 + c);
}

static void panel_rect(float x1, float y1, float x2, float y2, float r, float g, float b, float a)
{
    float c = fminf(8.0f, fminf((x2 - x1) * 0.5f, (y2 - y1) * 0.5f));
    glColor4f(r, g, b, a);
    if (c < 1.0f) {
        glRectf(x1, y1, x2, y2);
        return;
    }
    glBegin(GL_POLYGON);
    chamfer_path(x1, y1, x2, y2, c);
    glEnd();
}

static void panel_outline(float x1, float y1, float x2, float y2, float r, float g, float b, float a)
{
    float c = fminf(8.0f, fminf((x2 - x1) * 0.5f, (y2 - y1) * 0.5f));
    /* 荧光外发光：加粗低透明度描边打底 */
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glLineWidth(5.0f);
    glColor4f(r, g, b, 0.14f * a);
    glBegin(GL_LINE_LOOP);
    chamfer_path(x1, y1, x2, y2, c);
    glEnd();
    glLineWidth(2.5f);
    glColor4f(r, g, b, 0.30f * a);
    glBegin(GL_LINE_LOOP);
    chamfer_path(x1, y1, x2, y2, c);
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    /* 1px 亮芯描边 */
    glLineWidth(1.0f);
    glColor4f(r + 0.25f * (1.0f - r), g + 0.25f * (1.0f - g), b + 0.25f * (1.0f - b), a);
    glBegin(GL_LINE_LOOP);
    chamfer_path(x1, y1, x2, y2, c);
    glEnd();
}

/* 面板几何：绘制与命中测试共用同一组坐标 */
static void title_card_bounds(float *x1, float *y1, float *x2, float *y2)
{
    *x1 = 18.0f; *y1 = 16.0f; *x2 = 288.0f; *y2 = 76.0f;
}

static void body_list_bounds(float *x1, float *y1, float *x2, float *y2)
{
    *x1 = 18.0f; *y1 = 86.0f; *x2 = 178.0f; *y2 = 86.0f + 28.0f + BODY_COUNT * 30.0f + 22.0f;
}

static void status_bounds(float *x1, float *y1, float *x2, float *y2)
{
    float w = text_width("LIGHT:OFF  PITCH:-85", 1.15f) + 42.0f;
    *x2 = (float)g_width - 18.0f; *x1 = *x2 - w;
    *y1 = 16.0f; *y2 = 48.0f;
}

static void footer_bounds(float *x1, float *y1, float *x2, float *y2)
{
    *x1 = 18.0f; *y1 = (float)g_height - 46.0f;
    *x2 = (float)g_width - 18.0f; *y2 = (float)g_height - 16.0f;
}

static int hit_title_card(int x, int y)
{
    float x1, y1, x2, y2;
    title_card_bounds(&x1, &y1, &x2, &y2);
    return (float)x >= x1 && (float)x < x2 && (float)y >= y1 && (float)y < y2;
}

static int hit_body_list(int x, int y)
{
    float x1, y1, x2, y2;
    body_list_bounds(&x1, &y1, &x2, &y2);
    return (float)x >= x1 && (float)x < x2 && (float)y >= y1 && (float)y < y2;
}

static int hit_footer(int x, int y)
{
    float x1, y1, x2, y2;
    footer_bounds(&x1, &y1, &x2, &y2);
    return (float)x >= x1 && (float)x < x2 && (float)y >= y1 && (float)y < y2;
}

/* 判定是否点在天体列表某一行：1 表示命中（行号写入 *row），
   -2 表示点在标题卡 / 状态徽标 / 操作条上（吞掉，不做场景拾取），0 表示点在场景区域 */
static int hit_ui(int x, int y, int *row)
{
    if (hit_body_list(x, y)) {
        float bx1, by1, bx2, by2;
        body_list_bounds(&bx1, &by1, &bx2, &by2);
        int index = ((int)y - (int)(by1 + 28.0f)) / 30;
        if (index >= 0 && index < BODY_COUNT && (float)y < by1 + 28.0f + BODY_COUNT * 30.0f) {
            *row = index;
            return 1;
        }
        return -2;
    }
    if (hit_title_card(x, y) || hit_footer(x, y)) return -2;
    float sx1, sy1, sx2, sy2;
    status_bounds(&sx1, &sy1, &sx2, &sy2);
    if ((float)x >= sx1 && (float)x < sx2 && (float)y >= sy1 && (float)y < sy2) return -2;
    return 0;
}

/* 科幻 HUD 配色：荧光蓝字芯 + 深蓝底 */
#define UI_CORE_R 0.62f
#define UI_CORE_G 0.96f
#define UI_CORE_B 1.00f
#define UI_DIM_R  0.30f
#define UI_DIM_G  0.74f
#define UI_DIM_B  0.96f
#define UI_FILL_R 0.010f
#define UI_FILL_G 0.045f
#define UI_FILL_B 0.095f
#define UI_EDGE_R 0.16f
#define UI_EDGE_G 0.72f
#define UI_EDGE_B 1.00f

/* 底部操作条：荧光蓝键帽 [L] [R] [ESC] */
static void draw_footer_bar(void)
{
    float x1, y1, x2, y2;
    footer_bounds(&x1, &y1, &x2, &y2);
    float x = x1 + 14.0f;

    panel_rect(x1, y1, x2, y2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.88f);
    panel_outline(x1, y1, x2, y2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.90f);
    /* 四角小刻度加强 HUD 感 */
    glColor4f(UI_CORE_R, UI_CORE_G, UI_CORE_B, 0.95f);
    glBegin(GL_LINES);
    glVertex2f(x1 + 1.0f, y1 + 4.0f); glVertex2f(x1 + 1.0f, y1 + 12.0f);
    glVertex2f(x2 - 1.0f, y2 - 12.0f); glVertex2f(x2 - 1.0f, y2 - 4.0f);
    glEnd();

    draw_text(x, y1 + 21.0f, 1.15f, UI_CORE_R, UI_CORE_G, UI_CORE_B,
              "> CLICK SELECT   > DRAG ORBIT   > WHEEL ZOOM");

    const struct { const char *key; const char *label; float key_w; } keys[] = {
        {"L", "LIGHTING", 16.0f},
        {"R", "RESET", 16.0f},
        {"SPACE", "PAUSE", 34.0f},
        {"ESC", "QUIT", 26.0f},
    };
    const int key_count = (int)(sizeof(keys) / sizeof(keys[0]));
    float total = 0.0f;
    for (int i = 0; i < key_count; ++i) {
        total += keys[i].key_w + 5.0f + text_width(keys[i].label, 1.0f) + 12.0f;
    }
    float kx = x2 - 12.0f - total;
    for (int i = 0; i < key_count; ++i) {
        float ky1 = y1 + 7.0f, ky2 = y2 - 7.0f;
        panel_rect(kx, ky1, kx + keys[i].key_w, ky2, 0.03f, 0.16f, 0.30f, 0.95f);
        panel_outline(kx, ky1, kx + keys[i].key_w, ky2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
        float kw = text_width(keys[i].key, 1.0f);
        draw_text(kx + (keys[i].key_w - kw) * 0.5f, y1 + 21.0f, 1.0f,
                  UI_CORE_R, UI_CORE_G, UI_CORE_B, keys[i].key);
        kx += keys[i].key_w + 5.0f;
        draw_text(kx, y1 + 21.0f, 1.0f, UI_DIM_R, UI_DIM_G, UI_DIM_B, keys[i].label);
        kx += text_width(keys[i].label, 1.0f) + 12.0f;
    }
}

static void draw_overlay(void)
{
    /* 1. 左上标题卡 */
    float tx1, ty1, tx2, ty2;
    title_card_bounds(&tx1, &ty1, &tx2, &ty2);
    panel_rect(tx1, ty1, tx2, ty2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.86f);
    panel_outline(tx1, ty1, tx2, ty2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
    /* 标题左侧荧光蓝竖条 */
    panel_rect(tx1 + 3.0f, ty1 + 10.0f, tx1 + 6.0f, ty2 - 14.0f, UI_CORE_R, UI_CORE_G, UI_CORE_B, 1.0f);
    draw_text(tx1 + 18.0f, ty1 + 27.0f, 1.75f, UI_CORE_R, UI_CORE_G, UI_CORE_B,
              "SUN // EARTH // MOON");
    const char *subtitle = g_paused ? "SYS.ORBITAL // PAUSED"
                          : (g_lightingEnabled ? "SYS.ORBITAL // BLINN-PHONG"
                                               : "SYS.ORBITAL // TEXTURE ONLY");
    draw_text(tx1 + 18.0f, ty1 + 48.0f, 1.15f, UI_DIM_R, UI_DIM_G, UI_DIM_B, subtitle);

    /* 2. 右上渲染状态徽标 */
    char status[64];
    int elevation = (int)lroundf(g_pitch * 180.0f / PI);
    snprintf(status, sizeof(status), "LIGHT:%s  PITCH:%+d",
             g_lightingEnabled ? "ON" : "OFF", elevation);
    float sx1, sy1, sx2, sy2;
    status_bounds(&sx1, &sy1, &sx2, &sy2);
    panel_rect(sx1, sy1, sx2, sy2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.86f);
    panel_outline(sx1, sy1, sx2, sy2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
    if (g_lightingEnabled)
        panel_rect(sx1 + 12.0f, sy1 + 11.0f, sx1 + 20.0f, sy1 + 19.0f,
                   UI_CORE_R, UI_CORE_G, UI_CORE_B, 1.0f);
    else
        panel_outline(sx1 + 12.0f, sy1 + 11.0f, sx1 + 20.0f, sy1 + 19.0f,
                      UI_DIM_R, UI_DIM_G, UI_DIM_B, 1.0f);
    draw_text(sx1 + 30.0f, sy1 + 21.0f, 1.15f, UI_CORE_R, UI_CORE_G, UI_CORE_B, status);

    /* 3. 左侧天体列表（可直接点击选中，与 3D 场景拾取共用 g_selected） */
    float bx1, by1, bx2, by2;
    body_list_bounds(&bx1, &by1, &bx2, &by2);
    panel_rect(bx1, by1, bx2, by2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.86f);
    panel_outline(bx1, by1, bx2, by2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
    draw_text(bx1 + 14.0f, by1 + 18.0f, 1.0f, UI_DIM_R, UI_DIM_G, UI_DIM_B, ">> TARGETS");
    for (int i = 0; i < BODY_COUNT; ++i) {
        float ry1 = by1 + 28.0f + i * 30.0f, ry2 = ry1 + 26.0f;
        if (i == g_selected) {
            panel_rect(bx1 + 6.0f, ry1, bx2 - 6.0f, ry2, 0.05f, 0.24f, 0.42f, 0.95f);
            panel_rect(bx1 + 6.0f, ry1, bx1 + 9.0f, ry2, UI_CORE_R, UI_CORE_G, UI_CORE_B, 1.0f);
        }
        draw_text(bx1 + 16.0f, ry1 + 18.0f, 1.25f,
                  UI_CORE_R, UI_CORE_G, UI_CORE_B, g_bodies[i].name);
        char info[32];
        snprintf(info, sizeof(info), "R=%.2f", g_bodies[i].radius);
        float iw = text_width(info, 1.0f);
        draw_text(bx2 - 10.0f - iw, ry1 + 17.0f, 1.0f, UI_DIM_R, UI_DIM_G, UI_DIM_B, info);
    }
    draw_text(bx1 + 14.0f, by2 - 10.0f, 1.0f, UI_DIM_R, UI_DIM_G, UI_DIM_B,
              "// PICK IN 3D OR HERE");

    /* 4. 底部操作条 */
    draw_footer_bar();
}

static void display(void)
{
    int fb_width = g_width, fb_height = g_height;
    glfwGetFramebufferSize(g_window, &fb_width, &fb_height);
    if (fb_width <= 0) fb_width = 1;
    if (fb_height <= 0) fb_height = 1;
    glViewport(0, 0, fb_width, fb_height);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    set_screen_view();
    draw_background();

    Camera view = make_camera();
    set_view(view);
    glEnable(GL_DEPTH_TEST);
    draw_bodies(view);
    glDepthMask(GL_FALSE);
    draw_grid();
    glDepthMask(GL_TRUE);

    glDisable(GL_DEPTH_TEST);
    set_screen_view();
    draw_overlay();
}

/* ------------------------------------------------------------------------- */
/* 状态重置与输入回调                                                        */
/* ------------------------------------------------------------------------- */
static void reset_view(void)
{
    g_yaw = -0.14f;
    g_pitch = 0.24f;
    g_distance = 13.6f;
    g_selected = -1;
    g_lightingEnabled = 1;
    reset_orbits();
}

static void reset_drag_state(void)
{
    g_mouseDown = 0;
    g_dragging = 0;
}

static void on_key(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (action != GLFW_PRESS) return;
    switch (key) {
    case GLFW_KEY_L: g_lightingEnabled = !g_lightingEnabled; break;
    case GLFW_KEY_SPACE: g_paused = !g_paused; break;
    case GLFW_KEY_R: reset_view(); reset_drag_state(); g_paused = 0; break;
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); return;
    default: return;
    }
    g_needRedraw = 1;
}

static void on_mouse_button(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    double cursor_x = 0.0, cursor_y = 0.0;
    glfwGetCursorPos(window, &cursor_x, &cursor_y);
    int x = (int)cursor_x, y = (int)cursor_y;

    if (action == GLFW_PRESS) {
        g_mouseDown = 1;
        g_dragging = 0;
        g_pressX = g_lastX = x;
        g_pressY = g_lastY = y;
    } else if (action == GLFW_RELEASE && g_mouseDown) {
        g_mouseDown = 0;
        if (g_dragging) return;
        int row = -1;
        int ui = hit_ui(x, y, &row);
        if (ui == 1) {
            g_selected = row;
            g_needRedraw = 1;
        } else if (ui == 0) {
            g_selected = pick_body(x, y);
            g_needRedraw = 1;
        }
    }
}

static void on_cursor_pos(GLFWwindow *window, double cursor_x, double cursor_y)
{
    (void)window;
    if (!g_mouseDown) return;
    /* 拖动时以窗口回调的双击/越界坐标做限幅，避免一次跳变把视角甩飞 */
    int x = (int)clampf((float)cursor_x, -32000.0f, 32000.0f);
    int y = (int)clampf((float)cursor_y, -32000.0f, 32000.0f);
    if (!g_dragging && abs(x - g_pressX) <= 4 && abs(y - g_pressY) <= 4) return;
    g_dragging = 1;
    int dx = x - g_lastX, dy = y - g_lastY;
    dx = dx > 60 ? 60 : (dx < -60 ? -60 : dx);
    dy = dy > 60 ? 60 : (dy < -60 ? -60 : dy);
    g_yaw = remainderf(g_yaw - dx * 0.007f, 2.0f * PI);
    g_pitch = clampf(g_pitch + dy * 0.007f, -0.85f, 1.28f);
    g_lastX = x;
    g_lastY = y;
    g_needRedraw = 1;
}

static void on_scroll(GLFWwindow *window, double xoffset, double yoffset)
{
    (void)window;
    (void)xoffset;
    if (yoffset == 0.0) return;
    g_distance = clampf(g_distance * (yoffset > 0.0 ? 0.92f : 1.0f / 0.92f), 9.5f, 22.0f);
    g_needRedraw = 1;
}

static void on_window_size(GLFWwindow *window, int w, int h)
{
    (void)window;
    g_width = w > 0 ? w : 1;
    g_height = h > 0 ? h : 1;
    g_needRedraw = 1;
}

static void on_glfw_error(int code, const char *description)
{
    fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

/* ------------------------------------------------------------------------- */
/* 初始化与清理                                                              */
/* ------------------------------------------------------------------------- */
static void release_resources(void)
{
    for (int i = 0; i < BODY_COUNT; ++i) {
        if (g_bodies[i].texture) {
            glDeleteTextures(1, &g_bodies[i].texture);
            g_bodies[i].texture = 0;
        }
    }
    if (g_fontTexture) {
        glDeleteTextures(1, &g_fontTexture);
        g_fontTexture = 0;
    }
    if (g_program) {
        glDeleteProgram(g_program);
        g_program = 0;
    }
    free(g_sphereVertices);
    g_sphereVertices = NULL;
    g_sphereVertexCount = 0;
}

static int init_scene(void)
{
    init_executable_dir();

    g_program = make_program();
    if (!g_program) return 0;
    g_uProjection = glGetUniformLocation(g_program, "uProjection");
    g_uModelView = glGetUniformLocation(g_program, "uModelView");
    g_uNormalMatrix = glGetUniformLocation(g_program, "uNormalMatrix");
    g_uSurfaceMap = glGetUniformLocation(g_program, "uSurfaceMap");
    g_uSunPositionEye = glGetUniformLocation(g_program, "uSunPositionEye");
    g_uEyePositionEye = glGetUniformLocation(g_program, "uEyePositionEye");
    g_uLightingEnabled = glGetUniformLocation(g_program, "uLightingEnabled");
    g_uEmissive = glGetUniformLocation(g_program, "uEmissive");
    g_uShininess = glGetUniformLocation(g_program, "uShininess");
    g_uSelected = glGetUniformLocation(g_program, "uSelected");

    g_aPosition = glGetAttribLocation(g_program, "aPosition");
    g_aNormal = glGetAttribLocation(g_program, "aNormal");
    g_aTexCoord = glGetAttribLocation(g_program, "aTexCoord");
    if (g_aPosition < 0 || g_aNormal < 0 || g_aTexCoord < 0) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Sphere shader is missing a vertex attribute.");
        return 0;
    }
    glUseProgram(g_program);
    glUniform1i(g_uSurfaceMap, 0);
    glUseProgram(0);

    for (int i = 0; i < BODY_COUNT; ++i) {
        g_bodies[i].texture = load_texture(g_bodies[i].map_path);
        if (!g_bodies[i].texture) {
            snprintf(g_diagnostic, sizeof(g_diagnostic), "Cannot load %s (24-bit BMP).",
                     g_bodies[i].map_path);
            return 0;
        }
    }
    g_fontTexture = load_font_texture("assets/font.bmp");
    if (!g_fontTexture) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Cannot load assets/font.bmp (24-bit BMP).");
        return 0;
    }
    if (!build_sphere()) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Cannot allocate the sphere mesh.");
        return 0;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);
    update_orbits(0.0f);
    reset_view();
    reset_drag_state();
    return 1;
}

int main(void)
{
    glfwSetErrorCallback(on_glfw_error);
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialise GLFW.\n");
        return EXIT_FAILURE;
    }

    /* 请求 OpenGL 2.1 兼容上下文，以便同时使用 GLSL 1.20 与固定管线叠加层 */
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_SAMPLES, 4);

    g_window = glfwCreateWindow(g_width, g_height, "Sun, Earth and Moon | Experiment 2", NULL, NULL);
    if (!g_window) {
        fprintf(stderr, "Failed to create the GLFW window.\n");
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);
    glfwGetWindowSize(g_window, &g_width, &g_height);
    if (g_width <= 0) g_width = 1;
    if (g_height <= 0) g_height = 1;

    if (!init_scene()) {
        fprintf(stderr, "%s\n", g_diagnostic);
        release_resources();
        glfwDestroyWindow(g_window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwSetKeyCallback(g_window, on_key);
    glfwSetMouseButtonCallback(g_window, on_mouse_button);
    glfwSetCursorPosCallback(g_window, on_cursor_pos);
    glfwSetScrollCallback(g_window, on_scroll);
    glfwSetWindowSizeCallback(g_window, on_window_size);

    /* 主循环：天体持续公转，按帧计时推进轨道角 */
    double last_time = glfwGetTime();
    while (!glfwWindowShouldClose(g_window)) {
        double now = glfwGetTime();
        float dt = (float)(now - last_time);
        last_time = now;
        if (dt > 0.1f) dt = 0.1f;
        update_orbits(g_paused ? 0.0f : dt);
        g_needRedraw = 0;
        display();
        glfwSwapBuffers(g_window);
        glfwPollEvents();
    }

    release_resources();
    glfwDestroyWindow(g_window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
