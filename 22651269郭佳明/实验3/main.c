/*
 * 实验三 · 三维 OBJ 模型浏览器（Aether Beacon Viewer）
 * 基于 GLFW + OpenGL 2.1 + GLSL 1.20，与实验一、实验二共用同一套工具链：
 *   - 自写 Wavefront OBJ / MTL 解析器：v / vt / vn / f（多种角点写法、负索引）、
 *     usemtl / mtllib / g / o，扇形三角化，缺失法线自动由面法线补齐；
 *   - 载入后自动居中并把最大边缩放到 4.4，底面落在 y = 0，适配任意 OBJ；
 *   - 三盏摄影棚灯光（暖色主光 / 冷色补光 / 蓝色轮廓光）的 Blinn-Phong 着色，
 *     半球环境光、自发光材质 + 菲涅耳、柔和肩部色调映射；
 *   - 轨道相机（左键旋转、右键平移、滚轮缩放）与自由漫游相机（Tab 切换，
 *     WASD 平移、Q/E 升降、Shift 加速），F 切线框叠加，1/2/3 开关三盏灯，
 *     R 复位，O 打开文件对话框，Esc 退出；支持拖放 OBJ 到窗口直接载入；
 *   - 深蓝科幻 HUD：沿用实验二的荧光蓝字体图集与倒角矩形面板风格。
 */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif
#include <GL/gl.h>
#include <GL/glext.h>

#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "font_atlas.h"

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif
#ifndef GL_POLYGON_OFFSET_FILL
#define GL_POLYGON_OFFSET_FILL 0x8037
#endif
#ifndef GL_POLYGON_OFFSET_LINE
#define GL_POLYGON_OFFSET_LINE 0x2A02
#endif

#define PI 3.14159265358979323846f
#define FONT_K_UNIT (10.0f / (float)FONT_GLYPH_H)

/* 模型归一化后：包围盒最大边长度与底面高度 */
#define MODEL_FIT_SIZE 4.4f
#define MODEL_MAX_TRIANGLES 4000000u
#define MODEL_MAX_MATERIALS 256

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
typedef struct { float x, y, z; } Color3;

typedef struct {
    float kd[3];
    float ks[3];
    float ke[3];
    float ns;
    int used;
} Material;

typedef struct {
    float pos[3];
    float normal[3];
    float diffuse[3];
    float spec[3];
    float emissive[3];
    float shininess;
} MeshVertex;

typedef struct {
    char name[128];
    size_t start;          /* 在 g_vertices 中的起始顶点 */
    size_t count;          /* 三角形顶点数（3 的倍数） */
} MeshSection;

typedef struct {
    char name[260];        /* 显示用短名 */
    char path[600];        /* 完整路径 */
    MeshVertex *vertices;
    size_t vertexCount;
    size_t triangleCount;
    MeshSection *sections;
    int sectionCount;
    Vec3 boundCenter;      /* 归一化后的包围盒中心（y 为底面高度 0） */
    float boundRadius;
    float boundMaxExtent;
    float *wireVertices;   /* 线框叠加用的边端点（每边 2 个端点，位置 3 float） */
    size_t wireVertexCount;
} Model;

typedef struct {
    Vec3 eye, right, up, back;
    float half_width, half_height;
} View;

/* 相机：轨道模式用 yaw/pitch/distance + 目标点；漫游模式用位置 + 朝向 */
typedef struct {
    int mode;              /* 0 = 轨道，1 = 自由漫游 */
    float yaw, pitch, distance;
    Vec3 target;
    Vec3 walkPos;
    float walkYaw, walkPitch;
} CameraState;

typedef struct {
    const char *name;
    char label[16];
    int enabled;
    float dir[3];          /* 眼空间方向（指向光源） */
    float color[3];
} StudioLight;

static StudioLight g_lights[3] = {
    {"KEY",  "1 KEY",  1, {-0.55f, 0.62f, 0.72f}, {1.00f, 0.93f, 0.82f}},
    {"FILL", "2 FILL", 1, {0.78f, 0.18f, 0.55f}, {0.40f, 0.58f, 0.86f}},
    {"RIM",  "3 RIM",  1, {0.15f, 0.42f, -0.88f}, {0.30f, 0.72f, 1.00f}},
};

static GLFWwindow *g_window = NULL;
static int g_width = 1120, g_height = 700;
static int g_fbWidth = 1120, g_fbHeight = 700;
static int g_needRedraw = 1;

static CameraState g_cam;
static int g_showWireframe = 0;
static int g_mouseLeftDown = 0, g_mouseRightDown = 0;
static int g_dragMoved = 0;
static double g_lastCursorX = 0.0, g_lastCursorY = 0.0;
static double g_pressCursorX = 0.0, g_pressCursorY = 0.0;
static float g_time = 0.0f;
static char g_status[160] = "";
static char g_statusDetail[256] = "";

static GLuint g_program = 0;
static GLuint g_fontTexture = 0;
static GLint g_uProjection, g_uModelView, g_uNormalMatrix;
static GLint g_uKeyDir, g_uKeyColor, g_uFillDir, g_uFillColor, g_uRimDir, g_uRimColor;
static GLint g_uExposure, g_uTime, g_uWire;
static GLint g_aPosition, g_aNormal, g_aDiffuse, g_aSpecColor, g_aEmissive, g_aShininess;

static Model g_model;
static char g_executableDir[1024];
static char g_diagnostic[4096];

/* ------------------------------------------------------------------------- */
/* 数学工具                                                                  */
/* ------------------------------------------------------------------------- */
static float clampf(float value, float low, float high)
{
    return fmaxf(low, fminf(high, value));
}

static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }

static Vec3 vec3_make(float x, float y, float z) { Vec3 v = {x, y, z}; return v; }
static Vec3 vec3_add(Vec3 a, Vec3 b) { return vec3_make(a.x + b.x, a.y + b.y, a.z + b.z); }
static Vec3 vec3_sub(Vec3 a, Vec3 b) { return vec3_make(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vec3 vec3_scale(Vec3 a, float s) { return vec3_make(a.x * s, a.y * s, a.z * s); }

static float vec3_dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static Vec3 vec3_cross(Vec3 a, Vec3 b)
{
    return vec3_make(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

static Vec3 vec3_normalize(Vec3 a)
{
    float length = sqrtf(vec3_dot(a, a));
    if (length < 1e-12f) return vec3_make(0.0f, 1.0f, 0.0f);
    return vec3_scale(a, 1.0f / length);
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
/* 着色器编译与 GL 入口加载                                                  */
/* ------------------------------------------------------------------------- */
static GLuint compile_shader(GLenum type, const char *path)
{
    FILE *file = open_asset(path);
    if (!file) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Cannot read %s.", path);
        return 0;
    }
    char source[16384];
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

    GLuint vertex = compile_shader(GL_VERTEX_SHADER, "assets/model.vert");
    if (!vertex) return 0;
    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, "assets/model.frag");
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
/* OBJ / MTL 加载                                                            */
/* ------------------------------------------------------------------------- */
static void skip_bom(char **cursor)
{
    unsigned char *p = (unsigned char *)*cursor;
    if (p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) *cursor += 3;
}

/* 读取下一行非空 token：返回 token 类型与长度（直接修改缓冲区） */
static char *next_token(char **cursor)
{
    char *p = *cursor;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    if (*p == '\0') { *cursor = p; return NULL; }
    char *start = p;
    while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') ++p;
    if (*p) { *p = '\0'; ++p; }
    *cursor = p;
    return start;
}

static int parse_float3(char **cursor, float *out)
{
    for (int i = 0; i < 3; ++i) {
        char *token = next_token(cursor);
        if (!token) return 0;
        char *end = NULL;
        out[i] = strtof(token, &end);
        if (end == token) return 0;
    }
    return 1;
}

static void material_reset(Material *m)
{
    m->kd[0] = m->kd[1] = m->kd[2] = 0.78f;
    m->ks[0] = m->ks[1] = m->ks[2] = 0.22f;
    m->ke[0] = m->ke[1] = m->ke[2] = 0.0f;
    m->ns = 32.0f;
    m->used = 1;
}

static int find_or_add_material(Material *mats, char names[][128], int *count, const char *name)
{
    for (int i = 0; i < *count; ++i)
        if (strcmp(names[i], name) == 0) return i;
    if (*count >= MODEL_MAX_MATERIALS) return 0;
    int index = (*count)++;
    snprintf(names[index], 128, "%s", name);
    material_reset(&mats[index]);
    return index;
}

static int parse_mtl_file(const char *mtl_path, Material *mats, char names[][128], int *count)
{
    FILE *file = fopen(mtl_path, "rb");
    if (!file) return 0;
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    if (length <= 0 || length > 16 * 1024 * 1024) { fclose(file); return 0; }
    fseek(file, 0, SEEK_SET);
    char *buffer = malloc((size_t)length + 1);
    if (!buffer) { fclose(file); return 0; }
    size_t got = fread(buffer, 1, (size_t)length, file);
    fclose(file);
    buffer[got] = '\0';

    char *cursor = buffer;
    skip_bom(&cursor);
    int current = -1;
    char *token;
    while ((token = next_token(&cursor)) != NULL) {
        if (token[0] == '#') { while (*cursor && *cursor != '\n') ++cursor; continue; }
        char *rest = cursor;
        if (strcmp(token, "newmtl") == 0) {
            char *name = next_token(&cursor);
            current = name ? find_or_add_material(mats, names, count, name) : -1;
        } else if (current >= 0 && strcmp(token, "Kd") == 0) {
            float v[3];
            if (parse_float3(&cursor, v)) {
                mats[current].kd[0] = clampf(v[0], 0.0f, 1.0f);
                mats[current].kd[1] = clampf(v[1], 0.0f, 1.0f);
                mats[current].kd[2] = clampf(v[2], 0.0f, 1.0f);
            }
        } else if (current >= 0 && strcmp(token, "Ks") == 0) {
            float v[3];
            if (parse_float3(&cursor, v)) {
                mats[current].ks[0] = clampf(v[0], 0.0f, 1.0f);
                mats[current].ks[1] = clampf(v[1], 0.0f, 1.0f);
                mats[current].ks[2] = clampf(v[2], 0.0f, 1.0f);
            }
        } else if (current >= 0 && strcmp(token, "Ke") == 0) {
            float v[3];
            if (parse_float3(&cursor, v)) {
                mats[current].ke[0] = clampf(v[0], 0.0f, 1.0f);
                mats[current].ke[1] = clampf(v[1], 0.0f, 1.0f);
                mats[current].ke[2] = clampf(v[2], 0.0f, 1.0f);
            }
        } else if (current >= 0 && strcmp(token, "Ns") == 0) {
            char *value = next_token(&cursor);
            if (value) mats[current].ns = clampf(strtof(value, NULL), 1.0f, 512.0f);
        }
        /* 未识别的关键字：跳到行尾 */
        while (*cursor && *cursor != '\n') ++cursor;
        (void)rest;
    }
    free(buffer);
    return 1;
}

/* 解析 f 行的角点 "v"、"v/vt"、"v//vn"、"v/vt/vn"，返回顶点索引（1 起） */
typedef struct { int v, vt, vn; } Corner;

static int parse_corner(const char *token, Corner *out, int nv, int nvt, int nvn)
{
    out->v = out->vt = out->vn = 0;
    char *end = NULL;
    long v = strtol(token, &end, 10);
    if (end == token) return 0;
    if (v < 0) v = nv + 1 + v; else if (v == 0) return 0;
    if (v < 1 || v > nv) return 0;
    out->v = (int)v;
    if (*end == '/') {
        ++end;
        if (*end != '/' && *end != '\0') {
            long vt = strtol(end, &end, 10);
            if (vt < 0) vt = nvt + 1 + vt;
            if (vt >= 1 && vt <= nvt) out->vt = (int)vt;
        }
        if (*end == '/') {
            ++end;
            long vn = strtol(end, &end, 10);
            if (vn < 0) vn = nvn + 1 + vn;
            if (vn >= 1 && vn <= nvn) out->vn = (int)vn;
        }
    }
    return 1;
}

static void model_free(Model *model)
{
    free(model->vertices);
    free(model->sections);
    free(model->wireVertices);
    memset(model, 0, sizeof(*model));
}

static void derive_short_name(const char *path, char *out, size_t out_size)
{
    const char *base = path;
    for (const char *p = path; *p; ++p)
        if (*p == '\\' || *p == '/') base = p + 1;
    snprintf(out, out_size, "%s", base);
    char *dot = strrchr(out, '.');
    if (dot && dot != out) *dot = '\0';
    for (char *p = out; *p; ++p)
        if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 'a' + 'A');
}

static int model_load(Model *model, const char *path)
{
    model_free(model);
    FILE *file = fopen(path, "rb");
    char resolved[1400];
    if (!file && path[0] != '\\' && path[0] != '/' && !(path[0] && path[1] == ':') &&
        g_executableDir[0] != '\0') {
        /* 相对路径在当前目录找不到时，再到可执行文件旁边找（与着色器 / 字体一致） */
        if (snprintf(resolved, sizeof(resolved), "%s%s", g_executableDir, path) < (int)sizeof(resolved)) {
            file = fopen(resolved, "rb");
            if (file) path = resolved;
        }
    }
    if (!file) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Cannot open OBJ: %s", path);
        return 0;
    }
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    if (file_size <= 0 || file_size > 256 * 1024 * 1024) {
        fclose(file);
        snprintf(g_diagnostic, sizeof(g_diagnostic), "OBJ file is empty or too large: %s", path);
        return 0;
    }
    fseek(file, 0, SEEK_SET);
    char *buffer = malloc((size_t)file_size + 1);
    if (!buffer) { fclose(file); snprintf(g_diagnostic, sizeof(g_diagnostic), "Out of memory reading OBJ."); return 0; }
    size_t got = fread(buffer, 1, (size_t)file_size, file);
    fclose(file);
    buffer[got] = '\0';

    Vec3 *positions = NULL; size_t npos = 0, cappos = 0;
    Vec3 *normals = NULL; size_t nnorm = 0, capnorm = 0;
    int has_texcoords = 0, hasnorms = 0;

    Material materials[MODEL_MAX_MATERIALS];
    char material_names[MODEL_MAX_MATERIALS][128];
    int material_count = 0;
    material_reset(&materials[0]);
    material_count = 1;
    snprintf(material_names[0], 128, "default");
    int current_material = 0;
    has_texcoords = 0;

    /* 暂存三角化后的面角点（每三角形 3 个角点），同时记住所属材质 */
    typedef struct { Corner c[3]; int material; } Tri;
    Tri *tris = NULL; size_t ntris = 0, captris = 0;
    int ok = 1;
    char error[256] = "";

    char *cursor = buffer;
    skip_bom(&cursor);
    while (*cursor) {
        /* 取一行 */
        char *line = cursor;
        char *nl = strchr(cursor, '\n');
        if (nl) { *nl = '\0'; cursor = nl + 1; } else { cursor = line + strlen(line); }
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\r') line[len - 1] = '\0';
        char *p = line;
        char *token = next_token(&p);
        if (!token || token[0] == '#') continue;

        if (strcmp(token, "v") == 0) {
            float v[3];
            if (!parse_float3(&p, v)) { ok = 0; snprintf(error, sizeof(error), "Bad vertex line in OBJ."); break; }
            if (npos == cappos) {
                size_t cap = cappos ? cappos * 2 : 4096;
                Vec3 *next = realloc(positions, cap * sizeof(Vec3));
                if (!next) { ok = 0; snprintf(error, sizeof(error), "Out of memory."); break; }
                positions = next; cappos = cap;
            }
            positions[npos++] = vec3_make(v[0], v[1], v[2]);
        } else if (strcmp(token, "vn") == 0) {
            float v[3];
            if (!parse_float3(&p, v)) { ok = 0; snprintf(error, sizeof(error), "Bad normal line in OBJ."); break; }
            if (nnorm == capnorm) {
                size_t cap = capnorm ? capnorm * 2 : 4096;
                Vec3 *next = realloc(normals, cap * sizeof(Vec3));
                if (!next) { ok = 0; snprintf(error, sizeof(error), "Out of memory."); break; }
                normals = next; capnorm = cap;
            }
            normals[nnorm++] = vec3_make(v[0], v[1], v[2]);
            hasnorms = 1;
        } else if (strcmp(token, "vt") == 0) {
            has_texcoords = 1;
        } else if (strcmp(token, "mtllib") == 0) {
            char *name = next_token(&p);
            if (name) {
                char mtl_path[1024];
                /* 与 OBJ 同目录查找 MTL */
                const char *slash = strrchr(path, '\\');
                const char *slash2 = strrchr(path, '/');
                if (slash2 && (!slash || slash2 > slash)) slash = slash2;
                if (slash) {
                    size_t dir_len = (size_t)(slash - path) + 1;
                    if (dir_len + strlen(name) + 1 < sizeof(mtl_path)) {
                        memcpy(mtl_path, path, dir_len);
                        snprintf(mtl_path + dir_len, sizeof(mtl_path) - dir_len, "%s", name);
                        parse_mtl_file(mtl_path, materials, material_names, &material_count);
                    }
                } else {
                    parse_mtl_file(name, materials, material_names, &material_count);
                }
            }
        } else if (strcmp(token, "usemtl") == 0) {
            char *name = next_token(&p);
            if (name) current_material = find_or_add_material(materials, material_names, &material_count, name);
        } else if (strcmp(token, "f") == 0) {
            Corner corners[64];
            int count = 0;
            while (1) {
                char *tok = next_token(&p);
                if (!tok) break;
                if (count >= 64) { ok = 0; snprintf(error, sizeof(error), "Face has too many vertices."); break; }
                if (!parse_corner(tok, &corners[count], (int)npos, 0, (int)nnorm)) {
                    ok = 0; snprintf(error, sizeof(error), "Bad face index in OBJ."); break;
                }
                ++count;
            }
            if (!ok) break;
            for (int i = 1; i + 1 < count; ++i) {
                if (ntris == captris) {
                    size_t cap = captris ? captris * 2 : 8192;
                    if (cap > MODEL_MAX_TRIANGLES) { ok = 0; snprintf(error, sizeof(error), "Model has too many triangles."); break; }
                    Tri *next = realloc(tris, cap * sizeof(Tri));
                    if (!next) { ok = 0; snprintf(error, sizeof(error), "Out of memory."); break; }
                    tris = next; captris = cap;
                }
                tris[ntris].c[0] = corners[0];
                tris[ntris].c[1] = corners[i];
                tris[ntris].c[2] = corners[i + 1];
                tris[ntris].material = current_material;
                ++ntris;
            }
            if (!ok) break;
        }
        /* g / o / s / 其他行忽略 */
    }
    free(buffer);
    (void)has_texcoords;

    if (!ok || npos == 0 || ntris == 0) {
        if (ok) snprintf(error, sizeof(error), "OBJ contains no faces.");
        snprintf(g_diagnostic, sizeof(g_diagnostic), "%s (%s)", error, path);
        free(positions); free(normals); free(tris);
        return 0;
    }

    /* 计算包围盒，归一化：居中 XZ、底面落到 y=0，最大边缩放到 MODEL_FIT_SIZE */
    Vec3 lo = positions[0], hi = positions[0];
    for (size_t i = 1; i < npos; ++i) {
        lo.x = minf(lo.x, positions[i].x); lo.y = minf(lo.y, positions[i].y); lo.z = minf(lo.z, positions[i].z);
        hi.x = maxf(hi.x, positions[i].x); hi.y = maxf(hi.y, positions[i].y); hi.z = maxf(hi.z, positions[i].z);
    }
    float extent = maxf(hi.x - lo.x, maxf(hi.y - lo.y, hi.z - lo.z));
    if (extent < 1e-6f) extent = 1.0f;
    float scale = MODEL_FIT_SIZE / extent;
    float cx = (lo.x + hi.x) * 0.5f, cz = (lo.z + hi.z) * 0.5f;
    float y_min = lo.y;
    float bound_radius = 0.0f;
    for (size_t i = 0; i < npos; ++i) {
        float x = (positions[i].x - cx) * scale;
        float y = (positions[i].y - y_min) * scale;
        float z = (positions[i].z - cz) * scale;
        positions[i] = vec3_make(x, y, z);
        float d = sqrtf(x * x + y * y + z * z);
        if (d > bound_radius) bound_radius = d;
    }

    /* 分节统计：按材质分段，便于渲染时按材质切换 uniform */
    size_t *mat_vertex_start = calloc((size_t)material_count + 1, sizeof(size_t));
    size_t *mat_vertex_count = calloc((size_t)material_count, sizeof(size_t));
    for (size_t i = 0; i < ntris; ++i) mat_vertex_count[tris[i].material] += 3;
    size_t running = 0;
    int section_count = 0;
    for (int m = 0; m < material_count; ++m) {
        mat_vertex_start[m] = running;
        if (mat_vertex_count[m] > 0) ++section_count;
        running += mat_vertex_count[m];
    }
    mat_vertex_start[material_count] = running;

    MeshVertex *vertices = calloc(ntris * 3, sizeof(MeshVertex));
    MeshSection *sections = calloc((size_t)section_count + 1, sizeof(MeshSection));
    size_t *mat_cursor = malloc(((size_t)material_count + 1) * sizeof(size_t));
    if (!vertices || !sections || !mat_cursor) {
        free(positions); free(normals); free(tris); free(mat_vertex_start);
        free(mat_vertex_count); free(vertices); free(sections); free(mat_cursor);
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Out of memory building mesh.");
        return 0;
    }
    memcpy(mat_cursor, mat_vertex_start, ((size_t)material_count + 1) * sizeof(size_t));

    for (size_t i = 0; i < ntris; ++i) {
        const Tri *t = &tris[i];
        Vec3 a = positions[t->c[0].v - 1], b = positions[t->c[1].v - 1], c = positions[t->c[2].v - 1];
        Vec3 face_normal = vec3_normalize(vec3_cross(vec3_sub(b, a), vec3_sub(c, a)));
        const Material *mat = &materials[t->material];
        for (int k = 0; k < 3; ++k) {
            int vi = t->c[k].v - 1;
            Vec3 p = positions[vi];
            Vec3 n = face_normal;
            if (t->c[k].vn >= 1 && t->c[k].vn <= (int)nnorm) {
                Vec3 provided = normals[t->c[k].vn - 1];
                if (vec3_dot(provided, provided) > 1e-12f) n = vec3_normalize(provided);
            }
            MeshVertex *dst = &vertices[mat_cursor[t->material]++];
            dst->pos[0] = p.x; dst->pos[1] = p.y; dst->pos[2] = p.z;
            dst->normal[0] = n.x; dst->normal[1] = n.y; dst->normal[2] = n.z;
            dst->diffuse[0] = mat->kd[0]; dst->diffuse[1] = mat->kd[1]; dst->diffuse[2] = mat->kd[2];
            dst->spec[0] = mat->ks[0]; dst->spec[1] = mat->ks[1]; dst->spec[2] = mat->ks[2];
            dst->emissive[0] = mat->ke[0]; dst->emissive[1] = mat->ke[1]; dst->emissive[2] = mat->ke[2];
            dst->shininess = mat->ns;
        }
    }

    int si = 0;
    for (int m = 0; m < material_count; ++m) {
        if (mat_vertex_count[m] == 0) continue;
        MeshSection *sec = &sections[si++];
        snprintf(sec->name, sizeof(sec->name), "%s", material_names[m]);
        sec->start = mat_vertex_start[m];
        sec->count = mat_vertex_count[m];
    }

    /* 线框叠加：一次性生成每条三角形的三条边，渲染时用 GL_LINES 批量绘制 */
    float *wire = malloc(ntris * 3u * 2u * sizeof(float) * 3u);
    size_t wire_vcount = 0;
    if (wire) {
        for (size_t i = 0; i < ntris; ++i) {
            const Tri *t = &tris[i];
            Vec3 p[3] = {positions[t->c[0].v - 1], positions[t->c[1].v - 1], positions[t->c[2].v - 1]};
            for (int e = 0; e < 3; ++e) {
                const Vec3 *a = &p[e], *b = &p[(e + 1) % 3];
                wire[wire_vcount * 3 + 0] = a->x; wire[wire_vcount * 3 + 1] = a->y; wire[wire_vcount * 3 + 2] = a->z;
                ++wire_vcount;
                wire[wire_vcount * 3 + 0] = b->x; wire[wire_vcount * 3 + 1] = b->y; wire[wire_vcount * 3 + 2] = b->z;
                ++wire_vcount;
            }
        }
    }

    free(positions); free(normals); free(tris); free(mat_vertex_start);
    free(mat_vertex_count); free(mat_cursor);

    model->wireVertices = wire;
    model->wireVertexCount = wire_vcount;

    model->vertices = vertices;
    model->vertexCount = ntris * 3;
    model->triangleCount = ntris;
    model->sections = sections;
    model->sectionCount = section_count;
    model->boundCenter = vec3_make(0.0f, MODEL_FIT_SIZE * 0.5f * ((hi.y - lo.y) / extent), 0.0f);
    model->boundRadius = bound_radius;
    model->boundMaxExtent = MODEL_FIT_SIZE;
    snprintf(model->path, sizeof(model->path), "%s", path);
    derive_short_name(path, model->name, sizeof(model->name));
    return 1;
}

/* ------------------------------------------------------------------------- */
/* 相机                                                                      */
/* ------------------------------------------------------------------------- */
static View make_view(void)
{
    View view;
    float aspect = (float)g_width / (float)g_height;
    if (aspect < 0.2f) aspect = 0.2f;

    if (g_cam.mode == 0) {
        float s = sinf(g_cam.yaw), c = cosf(g_cam.yaw);
        float sp = sinf(g_cam.pitch), cp = cosf(g_cam.pitch);
        Vec3 offset = vec3_make(g_cam.distance * s * cp, g_cam.distance * sp, g_cam.distance * c * cp);
        view.eye = vec3_add(g_cam.target, offset);
        view.back = vec3_normalize(offset);
        view.right = vec3_normalize(vec3_cross(vec3_make(0.0f, 1.0f, 0.0f), view.back));
        view.up = vec3_cross(view.back, view.right);
    } else {
        float cp = cosf(g_cam.walkPitch);
        Vec3 forward = vec3_make(sinf(g_cam.walkYaw) * cp, sinf(g_cam.walkPitch),
                                 cosf(g_cam.walkYaw) * cp);
        view.back = vec3_scale(forward, -1.0f);
        view.right = vec3_normalize(vec3_cross(vec3_make(0.0f, 1.0f, 0.0f), view.back));
        view.up = vec3_cross(view.back, view.right);
        view.eye = g_cam.walkPos;
    }
    view.half_height = tanf(0.46f * 0.5f);
    view.half_width = view.half_height * aspect;
    return view;
}

static void camera_forward_right_up(View view, Vec3 *fwd, Vec3 *right, Vec3 *up)
{
    *fwd = vec3_scale(view.back, -1.0f);
    *right = view.right;
    *up = view.up;
}

/* 在视图矩阵之上叠加平移 */
static void apply_view(View view)
{
    /* 视图矩阵：行向量 = right, up, back；平移 = -R * eye */
    GLfloat m[16] = {
        view.right.x, view.up.x, view.back.x, 0.0f,
        view.right.y, view.up.y, view.back.y, 0.0f,
        view.right.z, view.up.z, view.back.z, 0.0f,
        -vec3_dot(view.right, view.eye), -vec3_dot(view.up, view.eye), -vec3_dot(view.back, view.eye), 1.0f,
    };
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(m);
}

static void setup_projection(View view)
{
    const float near_plane = 0.05f;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-near_plane * view.half_width, near_plane * view.half_width,
              -near_plane * view.half_height, near_plane * view.half_height,
              near_plane, 200.0);
}

static void camera_reset_orbit(void)
{
    g_cam.mode = 0;
    g_cam.yaw = 0.62f;
    g_cam.pitch = 0.26f;
    g_cam.distance = 12.6f;
    g_cam.target = vec3_make(0.0f, g_model.boundCenter.y > 0.01f ? g_model.boundCenter.y : 2.0f, 0.0f);
}

static void camera_enter_walk(void)
{
    View view = make_view();
    g_cam.mode = 1;
    g_cam.walkPos = view.eye;
    /* 漫游朝向初始看向模型中心 */
    Vec3 to_center = vec3_sub(g_cam.target, g_cam.walkPos);
    float len = sqrtf(vec3_dot(to_center, to_center));
    if (len > 1e-5f) {
        g_cam.walkYaw = atan2f(to_center.x, to_center.z);
        g_cam.walkPitch = asinf(clampf(to_center.y / len, -1.0f, 1.0f));
    }
}

static void camera_toggle_mode(void)
{
    if (g_cam.mode == 0) camera_enter_walk();
    else {
        g_cam.mode = 0;
    }
    g_needRedraw = 1;
}

static void camera_update_walk(float dt)
{
    if (g_cam.mode != 1) return;
    View view = make_view();
    Vec3 fwd, right, up;
    camera_forward_right_up(view, &fwd, &right, &up);
    /* 漫游时用水平前方向，避免俯仰导致上下漂移 */
    Vec3 flat_fwd = vec3_normalize(vec3_make(fwd.x, 0.0f, fwd.z));
    float speed = 3.2f;
    if (glfwGetKey(g_window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
        glfwGetKey(g_window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS) speed = 6.5f;
    if (glfwGetKey(g_window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) speed = 1.2f;
    Vec3 move = vec3_make(0.0f, 0.0f, 0.0f);
    if (glfwGetKey(g_window, GLFW_KEY_W) == GLFW_PRESS) move = vec3_add(move, flat_fwd);
    if (glfwGetKey(g_window, GLFW_KEY_S) == GLFW_PRESS) move = vec3_sub(move, flat_fwd);
    if (glfwGetKey(g_window, GLFW_KEY_D) == GLFW_PRESS) move = vec3_add(move, right);
    if (glfwGetKey(g_window, GLFW_KEY_A) == GLFW_PRESS) move = vec3_sub(move, right);
    if (glfwGetKey(g_window, GLFW_KEY_E) == GLFW_PRESS) move = vec3_add(move, vec3_make(0.0f, 1.0f, 0.0f));
    if (glfwGetKey(g_window, GLFW_KEY_Q) == GLFW_PRESS) move = vec3_sub(move, vec3_make(0.0f, 1.0f, 0.0f));
    if (vec3_dot(move, move) > 1e-8f) {
        g_cam.walkPos = vec3_add(g_cam.walkPos, vec3_scale(move, speed * dt));
        if (g_cam.walkPos.y < 0.15f) g_cam.walkPos.y = 0.15f;
        g_needRedraw = 1;
    }
}

/* ------------------------------------------------------------------------- */
/* 场景绘制                                                                  */
/* ------------------------------------------------------------------------- */
static void draw_background(void)
{
    glBegin(GL_QUADS);
    glColor3f(0.006f, 0.016f, 0.045f); glVertex2i(0, 0);
    glColor3f(0.006f, 0.016f, 0.045f); glVertex2i(g_width, 0);
    glColor3f(0.002f, 0.006f, 0.018f); glVertex2i(g_width, g_height);
    glColor3f(0.002f, 0.006f, 0.018f); glVertex2i(0, g_height);
    glEnd();

    uint32_t seed = 20261221u;
    glBegin(GL_POINTS);
    for (int i = 0; i < 160; ++i) {
        seed = 1664525u * seed + 1013904223u;
        float x = (float)(seed >> 16) / 65536.0f;
        seed = 1664525u * seed + 1013904223u;
        float y = (float)(seed >> 16) / 65536.0f;
        seed = 1664525u * seed + 1013904223u;
        float tint = (float)((seed >> 8) & 255u) / 255.0f;
        float alpha = 0.10f + 0.40f * (float)(seed & 255u) / 255.0f;
        glColor4f(0.45f + 0.35f * tint, 0.72f + 0.20f * tint, 1.0f, alpha);
        glVertex2f(x * g_width, y * g_height * 0.72f);
    }
    glEnd();
}

static void draw_ground(void)
{
    /* 地面网格：以模型底面 y=0 为中心，向四周淡出 */
    const float limit = 9.0f;
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = -18; i <= 18; ++i) {
        float line = (float)i * 0.5f;
        float opacity = 0.20f * (1.0f - fabsf(line) / limit);
        glColor4f(0.22f, 0.62f, 0.95f, 0.0f); glVertex3f(-limit, -0.002f, line);
        glColor4f(0.22f, 0.62f, 0.95f, opacity); glVertex3f(0.0f, -0.002f, line);
        glVertex3f(0.0f, -0.002f, line);
        glColor4f(0.22f, 0.62f, 0.95f, 0.0f); glVertex3f(limit, -0.002f, line);

        glVertex3f(line, -0.002f, -limit);
        glColor4f(0.22f, 0.62f, 0.95f, opacity); glVertex3f(line, -0.002f, 0.0f);
        glVertex3f(line, -0.002f, 0.0f);
        glColor4f(0.22f, 0.62f, 0.95f, 0.0f); glVertex3f(line, -0.002f, limit);
    }
    glEnd();

    /* 模型底部的一圈青色定位环 + 柔和接触阴影 */
    float r = 2.55f;
    glLineWidth(1.4f);
    glColor4f(0.25f, 0.75f, 1.0f, 0.38f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 96; ++i) {
        float a = 2.0f * PI * i / 96;
        glVertex3f(r * cosf(a), -0.001f, r * sinf(a));
    }
    glEnd();
    glLineWidth(1.0f);

    /* 接触阴影：中心黑、外圈透明，加色反向太亮，这里用普通混合的深色椭圆 */
    glDepthMask(GL_FALSE);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.0f, 0.006f, 0.02f, 0.46f);
    glVertex3f(0.0f, -0.0005f, 0.0f);
    for (int i = 0; i <= 48; ++i) {
        float a = 2.0f * PI * i / 48;
        glColor4f(0.0f, 0.006f, 0.02f, 0.0f);
        glVertex3f(2.3f * cosf(a), -0.0005f, 2.3f * sinf(a));
    }
    glEnd();
    glDepthMask(GL_TRUE);
}

static void draw_model(View view)
{
    setup_projection(view);
    apply_view(view);

    glEnable(GL_DEPTH_TEST);
    glUseProgram(g_program);

    GLfloat projection[16], modelview[16];
    glGetFloatv(GL_PROJECTION_MATRIX, projection);
    glGetFloatv(GL_MODELVIEW_MATRIX, modelview);
    GLfloat normal_matrix[9] = {
        modelview[0], modelview[1], modelview[2],
        modelview[4], modelview[5], modelview[6],
        modelview[8], modelview[9], modelview[10],
    };
    glUniformMatrix4fv(g_uProjection, 1, GL_FALSE, projection);
    glUniformMatrix4fv(g_uModelView, 1, GL_FALSE, modelview);
    glUniformMatrix3fv(g_uNormalMatrix, 1, GL_FALSE, normal_matrix);

    /* 灯光：关闭的灯颜色置零 */
    for (int i = 0; i < 3; ++i) {
        float enabled = g_lights[i].enabled ? 1.0f : 0.0f;
        GLint dir_loc = i == 0 ? g_uKeyDir : (i == 1 ? g_uFillDir : g_uRimDir);
        GLint col_loc = i == 0 ? g_uKeyColor : (i == 1 ? g_uFillColor : g_uRimColor);
        glUniform3f(dir_loc, g_lights[i].dir[0], g_lights[i].dir[1], g_lights[i].dir[2]);
        glUniform3f(col_loc, g_lights[i].color[0] * enabled, g_lights[i].color[1] * enabled,
                    g_lights[i].color[2] * enabled);
    }
    glUniform1f(g_uExposure, 1.06f);
    glUniform1f(g_uTime, g_time);
    glUniform1f(g_uWire, 0.0f);

    glEnableVertexAttribArray((GLuint)g_aPosition);
    glEnableVertexAttribArray((GLuint)g_aNormal);
    glEnableVertexAttribArray((GLuint)g_aDiffuse);
    glEnableVertexAttribArray((GLuint)g_aSpecColor);
    glEnableVertexAttribArray((GLuint)g_aEmissive);
    glEnableVertexAttribArray((GLuint)g_aShininess);
    const unsigned char *base = (const unsigned char *)g_model.vertices;
    glVertexAttribPointer((GLuint)g_aPosition, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), base + offsetof(MeshVertex, pos));
    glVertexAttribPointer((GLuint)g_aNormal, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), base + offsetof(MeshVertex, normal));
    glVertexAttribPointer((GLuint)g_aDiffuse, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), base + offsetof(MeshVertex, diffuse));
    glVertexAttribPointer((GLuint)g_aSpecColor, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), base + offsetof(MeshVertex, spec));
    glVertexAttribPointer((GLuint)g_aEmissive, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), base + offsetof(MeshVertex, emissive));
    glVertexAttribPointer((GLuint)g_aShininess, 1, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), base + offsetof(MeshVertex, shininess));

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    for (int s = 0; s < g_model.sectionCount; ++s) {
        const MeshSection *sec = &g_model.sections[s];
        glDrawArrays(GL_TRIANGLES, (GLint)sec->start, (GLsizei)sec->count);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);

    if (g_showWireframe && g_model.wireVertices && g_model.wireVertexCount > 0) {
        /* 线框叠加：实体面已做多边形偏移，边线只绑定位置属性，用 GL_LINES 批量绘制 */
        glUniform1f(g_uWire, 1.0f);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glLineWidth(1.0f);
        glDisableVertexAttribArray((GLuint)g_aNormal);
        glDisableVertexAttribArray((GLuint)g_aDiffuse);
        glDisableVertexAttribArray((GLuint)g_aSpecColor);
        glDisableVertexAttribArray((GLuint)g_aEmissive);
        glDisableVertexAttribArray((GLuint)g_aShininess);
        glVertexAttribPointer((GLuint)g_aPosition, 3, GL_FLOAT, GL_FALSE, 0, g_model.wireVertices);
        glDrawArrays(GL_LINES, 0, (GLsizei)g_model.wireVertexCount);
        glUniform1f(g_uWire, 0.0f);
    }

    glDisableVertexAttribArray((GLuint)g_aPosition);
    glDisableVertexAttribArray((GLuint)g_aNormal);
    glDisableVertexAttribArray((GLuint)g_aDiffuse);
    glDisableVertexAttribArray((GLuint)g_aSpecColor);
    glDisableVertexAttribArray((GLuint)g_aEmissive);
    glDisableVertexAttribArray((GLuint)g_aShininess);
    glUseProgram(0);
}

static void set_screen_view(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, g_width, g_height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* ------------------------------------------------------------------------- */
/* HUD：荧光字体、倒角面板                                                   */
/* ------------------------------------------------------------------------- */
static float text_width(const char *text, float scale)
{
    float w = 0.0f;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p)
        w += FONT_TABLE[*p < 128 ? *p : 127].adv;
    return w * scale * FONT_K_UNIT;
}

static void draw_text(float x, float baseline, float scale, float r, float g, float b,
                      const char *text)
{
    if (!g_fontTexture) return;
    const float k = scale * FONT_K_UNIT;
    const float top = baseline - (float)FONT_BASELINE * k;
    const float bottom = top + (float)FONT_ATLAS_H * k;

    glPushMatrix();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, g_fontTexture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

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
    glLineWidth(1.0f);
    glColor4f(r + 0.25f * (1.0f - r), g + 0.25f * (1.0f - g), b + 0.25f * (1.0f - b), a);
    glBegin(GL_LINE_LOOP);
    chamfer_path(x1, y1, x2, y2, c);
    glEnd();
}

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

static void format_counts(char *out, size_t size)
{
    if (g_model.triangleCount >= 1000000u)
        snprintf(out, size, "%zu.%zuM TRIS", g_model.triangleCount / 1000000u,
                 (g_model.triangleCount / 100000u) % 10u);
    else if (g_model.triangleCount >= 1000u)
        snprintf(out, size, "%zu.%zuK TRIS", g_model.triangleCount / 1000u,
                 (g_model.triangleCount / 100u) % 10u);
    else
        snprintf(out, size, "%zu TRIS", g_model.triangleCount);
}

static void draw_title_card(void)
{
    float x1 = 18.0f, y1 = 16.0f, x2 = 350.0f, y2 = 82.0f;
    panel_rect(x1, y1, x2, y2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.86f);
    panel_outline(x1, y1, x2, y2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
    panel_rect(x1 + 3.0f, y1 + 10.0f, x1 + 6.0f, y2 - 14.0f, UI_CORE_R, UI_CORE_G, UI_CORE_B, 1.0f);
    draw_text(x1 + 18.0f, y1 + 28.0f, 1.7f, UI_CORE_R, UI_CORE_G, UI_CORE_B, "OBJ VIEWER // LAB 3");
    char sub[128];
    snprintf(sub, sizeof(sub), "%s  //  %s", g_cam.mode == 0 ? "ORBIT CAMERA" : "FREE WALK CAMERA",
             g_showWireframe ? "WIREFRAME" : "SOLID");
    draw_text(x1 + 18.0f, y1 + 51.0f, 1.1f, UI_DIM_R, UI_DIM_G, UI_DIM_B, sub);
}

static void draw_model_card(void)
{
    float x1 = 18.0f, y1 = 92.0f, x2 = 350.0f, y2 = 184.0f;
    panel_rect(x1, y1, x2, y2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.86f);
    panel_outline(x1, y1, x2, y2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
    draw_text(x1 + 14.0f, y1 + 18.0f, 1.0f, UI_DIM_R, UI_DIM_G, UI_DIM_B, ">> MODEL");
    draw_text(x1 + 16.0f, y1 + 41.0f, 1.35f, UI_CORE_R, UI_CORE_G, UI_CORE_B, g_model.name);
    char counts[96];
    format_counts(counts, sizeof(counts));
    char line[160];
    snprintf(line, sizeof(line), "%s  /  %d MAT", counts, g_model.sectionCount);
    draw_text(x1 + 16.0f, y1 + 61.0f, 1.05f, UI_DIM_R, UI_DIM_G, UI_DIM_B, line);
    draw_text(x1 + 16.0f, y1 + 77.0f, 0.98f, UI_DIM_R, UI_DIM_G, UI_DIM_B,
              g_cam.mode == 0 ? "// LMB ORBIT  RMB PAN  WHEEL ZOOM"
                              : "// WASD MOVE  Q/E UP-DOWN  SHIFT FAST");
}

static void draw_light_card(void)
{
    float x1 = (float)g_width - 260.0f, y1 = 16.0f, x2 = (float)g_width - 18.0f, y2 = 100.0f;
    panel_rect(x1, y1, x2, y2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.86f);
    panel_outline(x1, y1, x2, y2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
    draw_text(x1 + 14.0f, y1 + 18.0f, 1.0f, UI_DIM_R, UI_DIM_G, UI_DIM_B, ">> STUDIO LIGHTS");
    for (int i = 0; i < 3; ++i) {
        float rx1 = x1 + 10.0f, rx2 = x2 - 10.0f, ry1 = y1 + 26.0f + i * 19.0f, ry2 = ry1 + 17.0f;
        if (g_lights[i].enabled) {
            panel_rect(rx1, ry1, rx2, ry2, 0.05f, 0.24f, 0.42f, 0.92f);
            panel_rect(rx1, ry1, rx1 + 3.0f, ry2, UI_CORE_R, UI_CORE_G, UI_CORE_B, 1.0f);
        }
        char label[32];
        snprintf(label, sizeof(label), "[%d] %s", i + 1, g_lights[i].name);
        draw_text(rx1 + 10.0f, ry1 + 13.0f, 1.0f,
                  g_lights[i].enabled ? UI_CORE_R : UI_DIM_R,
                  g_lights[i].enabled ? UI_CORE_G : UI_DIM_G,
                  g_lights[i].enabled ? UI_CORE_B : UI_DIM_B, label);
        draw_text(rx2 - 12.0f, ry1 + 13.0f, 0.95f,
                  g_lights[i].enabled ? UI_CORE_R : UI_DIM_R,
                  g_lights[i].enabled ? UI_CORE_G : UI_DIM_G,
                  g_lights[i].enabled ? UI_CORE_B : UI_DIM_B,
                  g_lights[i].enabled ? "ON" : "OFF");
    }
}

static void draw_status_card(void)
{
    /* 右上角状态：相机模式 / 线框 / 三灯开关 */
    const char *mode_text = g_cam.mode == 0 ? "ORBIT" : "WALK";
    char status[96];
    snprintf(status, sizeof(status), "CAM.%s  WIRE.%s", mode_text, g_showWireframe ? "ON" : "OFF");
    float w = text_width(status, 1.1f) + 46.0f;
    float x2 = (float)g_width - 18.0f, x1 = x2 - w, y1 = 110.0f, y2 = 142.0f;
    panel_rect(x1, y1, x2, y2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.86f);
    panel_outline(x1, y1, x2, y2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
    if (g_showWireframe)
        panel_rect(x1 + 12.0f, y1 + 11.0f, x1 + 20.0f, y1 + 19.0f, UI_CORE_R, UI_CORE_G, UI_CORE_B, 1.0f);
    else
        panel_outline(x1 + 12.0f, y1 + 11.0f, x1 + 20.0f, y1 + 19.0f, UI_DIM_R, UI_DIM_G, UI_DIM_B, 1.0f);
    draw_text(x1 + 30.0f, y1 + 21.0f, 1.1f, UI_CORE_R, UI_CORE_G, UI_CORE_B, status);
}

static void draw_footer_bar(void)
{
    float x1 = 18.0f, y1 = (float)g_height - 48.0f;
    float x2 = (float)g_width - 18.0f, y2 = (float)g_height - 16.0f;
    panel_rect(x1, y1, x2, y2, UI_FILL_R, UI_FILL_G, UI_FILL_B, 0.88f);
    panel_outline(x1, y1, x2, y2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.90f);
    glColor4f(UI_CORE_R, UI_CORE_G, UI_CORE_B, 0.95f);
    glBegin(GL_LINES);
    glVertex2f(x1 + 1.0f, y1 + 4.0f); glVertex2f(x1 + 1.0f, y1 + 12.0f);
    glVertex2f(x2 - 1.0f, y2 - 12.0f); glVertex2f(x2 - 1.0f, y2 - 4.0f);
    glEnd();

    draw_text(x1 + 14.0f, y1 + 22.0f, 1.12f, UI_CORE_R, UI_CORE_G, UI_CORE_B,
              "> DRAG ORBIT   > RMB PAN   > WHEEL ZOOM");

    const struct { const char *key; const char *label; float key_w; } keys[] = {
        {"TAB", "CAMERA", 28.0f},
        {"F", "WIRE", 14.0f},
        {"1-3", "LIGHTS", 26.0f},
        {"O", "OPEN", 14.0f},
        {"R", "RESET", 14.0f},
        {"ESC", "QUIT", 26.0f},
    };
    const int key_count = (int)(sizeof(keys) / sizeof(keys[0]));
    float total = 0.0f;
    for (int i = 0; i < key_count; ++i)
        total += keys[i].key_w + 5.0f + text_width(keys[i].label, 1.0f) + 11.0f;
    float kx = x2 - 12.0f - total;
    for (int i = 0; i < key_count; ++i) {
        float ky1 = y1 + 7.0f, ky2 = y2 - 7.0f;
        panel_rect(kx, ky1, kx + keys[i].key_w, ky2, 0.03f, 0.16f, 0.30f, 0.95f);
        panel_outline(kx, ky1, kx + keys[i].key_w, ky2, UI_EDGE_R, UI_EDGE_G, UI_EDGE_B, 0.95f);
        float kw = text_width(keys[i].key, 1.0f);
        draw_text(kx + (keys[i].key_w - kw) * 0.5f, y1 + 22.0f, 1.0f,
                  UI_CORE_R, UI_CORE_G, UI_CORE_B, keys[i].key);
        kx += keys[i].key_w + 5.0f;
        draw_text(kx, y1 + 22.0f, 1.0f, UI_DIM_R, UI_DIM_G, UI_DIM_B, keys[i].label);
        kx += text_width(keys[i].label, 1.0f) + 11.0f;
    }
}

static void draw_overlay(void)
{
    draw_title_card();
    draw_model_card();
    draw_light_card();
    draw_status_card();
    draw_footer_bar();
}

static void display(void)
{
    int fb_width = g_fbWidth, fb_height = g_fbHeight;
    glfwGetFramebufferSize(g_window, &fb_width, &fb_height);
    if (fb_width <= 0) fb_width = 1;
    if (fb_height <= 0) fb_height = 1;
    glViewport(0, 0, fb_width, fb_height);

    glClearColor(0.004f, 0.010f, 0.028f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    set_screen_view();
    draw_background();

   /* 场景：模型 + 地面 */
    View view = make_view();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    draw_model(view);
    setup_projection(view);
    apply_view(view);
    glDepthMask(GL_FALSE);
    draw_ground();
    glDepthMask(GL_TRUE);

    glDisable(GL_DEPTH_TEST);
    set_screen_view();
    draw_overlay();
}

/* ------------------------------------------------------------------------- */
/* 打开文件、拖放、按键                                                      */
/* ------------------------------------------------------------------------- */
static int load_model_file(const char *path)
{
    Model fresh;
    memset(&fresh, 0, sizeof(fresh));
    if (!model_load(&fresh, path)) {
        g_needRedraw = 1;
        return 0;
    }
    model_free(&g_model);
    g_model = fresh;
    camera_reset_orbit();
    g_cam.target.y = g_model.boundCenter.y > 0.01f ? g_model.boundCenter.y : 2.0f;
    g_cam.distance = maxf(12.6f, g_model.boundRadius * 2.6f);
    return 1;
}

#ifdef _WIN32
static int open_obj_dialog(void)
{
    char file_name[MAX_PATH] = "";
    OPENFILENAMEA ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = glfwGetWin32Window(g_window);
    ofn.lpstrFilter = "Wavefront OBJ (*.obj)\0*.obj\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = file_name;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrTitle = "Open Wavefront OBJ";
    if (!GetOpenFileNameA(&ofn)) return 0;
    return load_model_file(file_name);
}
#endif

static void on_key(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (action == GLFW_REPEAT) return;
    if (action != GLFW_PRESS) return;
    switch (key) {
    case GLFW_KEY_TAB: camera_toggle_mode(); break;
    case GLFW_KEY_F: g_showWireframe = !g_showWireframe; g_needRedraw = 1; break;
    case GLFW_KEY_1: g_lights[0].enabled = !g_lights[0].enabled; g_needRedraw = 1; break;
    case GLFW_KEY_2: g_lights[1].enabled = !g_lights[1].enabled; g_needRedraw = 1; break;
    case GLFW_KEY_3: g_lights[2].enabled = !g_lights[2].enabled; g_needRedraw = 1; break;
    case GLFW_KEY_R:
        g_showWireframe = 0;
        for (int i = 0; i < 3; ++i) g_lights[i].enabled = 1;
        camera_reset_orbit();
        g_needRedraw = 1;
        break;
    case GLFW_KEY_O:
#ifdef _WIN32
        open_obj_dialog();
        g_needRedraw = 1;
#endif
        break;
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
    default: break;
    }
}

static void on_mouse_button(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    double cx = 0.0, cy = 0.0;
    glfwGetCursorPos(window, &cx, &cy);
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            g_mouseLeftDown = 1;
            g_dragMoved = 0;
            g_pressCursorX = g_lastCursorX = cx;
            g_pressCursorY = g_lastCursorY = cy;
        } else if (action == GLFW_RELEASE) {
            g_mouseLeftDown = 0;
        }
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            g_mouseRightDown = 1;
            g_lastCursorX = cx;
            g_lastCursorY = cy;
        } else if (action == GLFW_RELEASE) {
            g_mouseRightDown = 0;
        }
    }
}

static void on_cursor_pos(GLFWwindow *window, double cx, double cy)
{
    (void)window;
    float x = (float)clampf((float)cx, -32000.0f, 32000.0f);
    float y = (float)clampf((float)cy, -32000.0f, 32000.0f);
    float dx = x - (float)g_lastCursorX;
    float dy = y - (float)g_lastCursorY;
    dx = clampf(dx, -120.0f, 120.0f);
    dy = clampf(dy, -120.0f, 120.0f);
    if (g_mouseLeftDown) {
        if (!g_dragMoved && fabsf(x - (float)g_pressCursorX) <= 3.0f &&
            fabsf(y - (float)g_pressCursorY) <= 3.0f) {
            g_lastCursorX = x; g_lastCursorY = y;
            return;
        }
        g_dragMoved = 1;
        if (g_cam.mode == 0) {
            g_cam.yaw = remainderf(g_cam.yaw - dx * 0.0065f, 2.0f * PI);
            g_cam.pitch = clampf(g_cam.pitch + dy * 0.0065f, -1.25f, 1.45f);
        } else {
            g_cam.walkYaw = remainderf(g_cam.walkYaw - dx * 0.0045f, 2.0f * PI);
            g_cam.walkPitch = clampf(g_cam.walkPitch - dy * 0.0045f, -1.35f, 1.35f);
        }
        g_needRedraw = 1;
    } else if (g_mouseRightDown) {
        if (g_cam.mode == 0) {
            /* 右键平移轨道目标点：按当前距离和视野换算屏幕像素位移 */
            View view = make_view();
            float scale = 2.0f * g_cam.distance * view.half_height / (float)g_height;
            g_cam.target = vec3_sub(g_cam.target, vec3_scale(view.right, dx * scale));
            g_cam.target = vec3_add(g_cam.target, vec3_scale(view.up, dy * scale));
        } else {
            g_cam.walkYaw = remainderf(g_cam.walkYaw - dx * 0.0045f, 2.0f * PI);
            g_cam.walkPitch = clampf(g_cam.walkPitch - dy * 0.0045f, -1.35f, 1.35f);
        }
        g_needRedraw = 1;
    }
    g_lastCursorX = x;
    g_lastCursorY = y;
}

static void on_scroll(GLFWwindow *window, double xoffset, double yoffset)
{
    (void)window;
    (void)xoffset;
    if (yoffset == 0.0) return;
    if (g_cam.mode == 0) {
        g_cam.distance = clampf(g_cam.distance * (yoffset > 0.0 ? 0.90f : 1.0f / 0.90f),
                                g_model.boundRadius * 0.6f + 0.5f, g_model.boundRadius * 8.0f + 12.0f);
    }
    g_needRedraw = 1;
}

static void on_drop(GLFWwindow *window, int count, const char **paths)
{
    (void)window;
    if (count <= 0 || !paths || !paths[0]) return;
    /* 只接受 .obj 文件（不区分大小写） */
    const char *p = paths[0];
    size_t len = strlen(p);
    if (len < 4 || (p[len - 4] != '.' )) {
        return;
    }
    char ext[4];
    for (int i = 0; i < 3; ++i) ext[i] = (char)tolower((unsigned char)p[len - 3 + i]);
    ext[3] = '\0';
    if (strcmp(ext, "obj") == 0) load_model_file(p);
    g_needRedraw = 1;
}

static void on_window_size(GLFWwindow *window, int w, int h)
{
    (void)window;
    g_width = w > 0 ? w : 1;
    g_height = h > 0 ? h : 1;
    g_needRedraw = 1;
}

static void on_framebuffer_size(GLFWwindow *window, int w, int h)
{
    (void)window;
    g_fbWidth = w > 0 ? w : 1;
    g_fbHeight = h > 0 ? h : 1;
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
    if (g_fontTexture) {
        glDeleteTextures(1, &g_fontTexture);
        g_fontTexture = 0;
    }
    if (g_program) {
        glDeleteProgram(g_program);
        g_program = 0;
    }
    model_free(&g_model);
}

static int init_scene(void)
{
    init_executable_dir();

    g_program = make_program();
    if (!g_program) return 0;
    g_uProjection = glGetUniformLocation(g_program, "uProjection");
    g_uModelView = glGetUniformLocation(g_program, "uModelView");
    g_uNormalMatrix = glGetUniformLocation(g_program, "uNormalMatrix");
    g_uKeyDir = glGetUniformLocation(g_program, "uKeyDir");
    g_uKeyColor = glGetUniformLocation(g_program, "uKeyColor");
    g_uFillDir = glGetUniformLocation(g_program, "uFillDir");
    g_uFillColor = glGetUniformLocation(g_program, "uFillColor");
    g_uRimDir = glGetUniformLocation(g_program, "uRimDir");
    g_uRimColor = glGetUniformLocation(g_program, "uRimColor");
    g_uExposure = glGetUniformLocation(g_program, "uExposure");
    g_uTime = glGetUniformLocation(g_program, "uTime");
    g_uWire = glGetUniformLocation(g_program, "uWire");

    g_aPosition = glGetAttribLocation(g_program, "aPosition");
    g_aNormal = glGetAttribLocation(g_program, "aNormal");
    g_aDiffuse = glGetAttribLocation(g_program, "aDiffuse");
    g_aSpecColor = glGetAttribLocation(g_program, "aSpecColor");
    g_aEmissive = glGetAttribLocation(g_program, "aEmissive");
    g_aShininess = glGetAttribLocation(g_program, "aShininess");
    if (g_aPosition < 0 || g_aNormal < 0 || g_aDiffuse < 0 || g_aSpecColor < 0 ||
        g_aEmissive < 0 || g_aShininess < 0) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Model shader is missing a vertex attribute.");
        return 0;
    }

    g_fontTexture = load_font_texture("assets/font.bmp");
    if (!g_fontTexture) {
        snprintf(g_diagnostic, sizeof(g_diagnostic), "Cannot load assets/font.bmp (24-bit BMP).");
        return 0;
    }

    if (!load_model_file("assets/aether_beacon.obj")) {
        /* g_diagnostic 已由 model_load 填写 */
        return 0;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_TEST);
    camera_reset_orbit();
    return 1;
}

int main(int argc, char **argv)
{
    const char *arg_model = argc > 1 ? argv[1] : NULL;
    glfwSetErrorCallback(on_glfw_error);
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialise GLFW.\n");
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_SAMPLES, 4);

    g_window = glfwCreateWindow(g_width, g_height, "Aether Beacon | OBJ Viewer | Experiment 3", NULL, NULL);
    if (!g_window) {
        fprintf(stderr, "Failed to create the GLFW window.\n");
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);
    glfwGetWindowSize(g_window, &g_width, &g_height);
    glfwGetFramebufferSize(g_window, &g_fbWidth, &g_fbHeight);
    if (g_width <= 0) g_width = 1;
    if (g_height <= 0) g_height = 1;
    if (g_fbWidth <= 0) g_fbWidth = 1;
    if (g_fbHeight <= 0) g_fbHeight = 1;

    if (!init_scene()) {
        fprintf(stderr, "%s\n", g_diagnostic);
        release_resources();
        glfwDestroyWindow(g_window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    if (arg_model) {
        /* 命令行传入的 OBJ 优先于默认模型 */
        if (!load_model_file(arg_model)) {
            fprintf(stderr, "%s\n", g_diagnostic);
            release_resources();
            glfwDestroyWindow(g_window);
            glfwTerminate();
            return EXIT_FAILURE;
        }
    }

    glfwSetKeyCallback(g_window, on_key);
    glfwSetMouseButtonCallback(g_window, on_mouse_button);
    glfwSetCursorPosCallback(g_window, on_cursor_pos);
    glfwSetScrollCallback(g_window, on_scroll);
    glfwSetDropCallback(g_window, on_drop);
    glfwSetWindowSizeCallback(g_window, on_window_size);
    glfwSetFramebufferSizeCallback(g_window, on_framebuffer_size);

    double last_time = glfwGetTime();
    while (!glfwWindowShouldClose(g_window)) {
        double now = glfwGetTime();
        float dt = (float)(now - last_time);
        last_time = now;
        if (dt > 0.1f) dt = 0.1f;
        g_time += dt;
        camera_update_walk(dt);
        display();
        glfwSwapBuffers(g_window);
        glfwPollEvents();
    }

    release_resources();
    glfwDestroyWindow(g_window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
