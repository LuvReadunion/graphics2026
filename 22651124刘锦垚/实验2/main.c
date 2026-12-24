#include <GLFW/glfw3.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI_F 3.14159265358979323846f

/* ------------------------------------------------------------------------- */
/* OpenGL 3.3 常量与极简跨平台函数指针加载器（无需 GLAD / GLEW 外部依赖）     */
/* ------------------------------------------------------------------------- */
#ifndef APIENTRY
#ifdef _WIN32
#define APIENTRY __stdcall
#else
#define APIENTRY
#endif
#endif

typedef ptrdiff_t GLsizeiptr_t;
typedef char      GLchar_t;

#define GL_ARRAY_BUFFER_X         0x8892
#define GL_ELEMENT_ARRAY_BUFFER_X 0x8893
#define GL_STATIC_DRAW_X          0x88E4
#define GL_FRAGMENT_SHADER_X      0x8B30
#define GL_VERTEX_SHADER_X        0x8B31
#define GL_COMPILE_STATUS_X       0x8B81
#define GL_LINK_STATUS_X          0x8B82
#define GL_TEXTURE0_X             0x84C0
#define GL_CLAMP_TO_EDGE_X        0x812F
#define GL_MULTISAMPLE_X          0x809D
#define GL_PROGRAM_POINT_SIZE_X   0x8642

typedef void   (APIENTRY *PFN_glGenVertexArrays)(GLsizei, GLuint *);
typedef void   (APIENTRY *PFN_glBindVertexArray)(GLuint);
typedef void   (APIENTRY *PFN_glDeleteVertexArrays)(GLsizei, const GLuint *);
typedef void   (APIENTRY *PFN_glGenBuffers)(GLsizei, GLuint *);
typedef void   (APIENTRY *PFN_glBindBuffer)(GLenum, GLuint);
typedef void   (APIENTRY *PFN_glBufferData)(GLenum, GLsizeiptr_t, const void *, GLenum);
typedef void   (APIENTRY *PFN_glDeleteBuffers)(GLsizei, const GLuint *);
typedef void   (APIENTRY *PFN_glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
typedef void   (APIENTRY *PFN_glEnableVertexAttribArray)(GLuint);
typedef GLuint (APIENTRY *PFN_glCreateShader)(GLenum);
typedef void   (APIENTRY *PFN_glShaderSource)(GLuint, GLsizei, const GLchar_t *const *, const GLint *);
typedef void   (APIENTRY *PFN_glCompileShader)(GLuint);
typedef void   (APIENTRY *PFN_glGetShaderiv)(GLuint, GLenum, GLint *);
typedef void   (APIENTRY *PFN_glGetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar_t *);
typedef void   (APIENTRY *PFN_glDeleteShader)(GLuint);
typedef GLuint (APIENTRY *PFN_glCreateProgram)(void);
typedef void   (APIENTRY *PFN_glAttachShader)(GLuint, GLuint);
typedef void   (APIENTRY *PFN_glLinkProgram)(GLuint);
typedef void   (APIENTRY *PFN_glGetProgramiv)(GLuint, GLenum, GLint *);
typedef void   (APIENTRY *PFN_glGetProgramInfoLog)(GLuint, GLsizei, GLsizei *, GLchar_t *);
typedef void   (APIENTRY *PFN_glUseProgram)(GLuint);
typedef void   (APIENTRY *PFN_glDeleteProgram)(GLuint);
typedef GLint  (APIENTRY *PFN_glGetUniformLocation)(GLuint, const GLchar_t *);
typedef void   (APIENTRY *PFN_glUniform1i)(GLint, GLint);
typedef void   (APIENTRY *PFN_glUniform1f)(GLint, GLfloat);
typedef void   (APIENTRY *PFN_glUniform3f)(GLint, GLfloat, GLfloat, GLfloat);
typedef void   (APIENTRY *PFN_glUniform4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
typedef void   (APIENTRY *PFN_glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat *);
typedef void   (APIENTRY *PFN_glActiveTexture)(GLenum);
typedef void   (APIENTRY *PFN_glGenerateMipmap)(GLenum);

static PFN_glGenVertexArrays         p_glGenVertexArrays;
static PFN_glBindVertexArray         p_glBindVertexArray;
static PFN_glDeleteVertexArrays      p_glDeleteVertexArrays;
static PFN_glGenBuffers              p_glGenBuffers;
static PFN_glBindBuffer              p_glBindBuffer;
static PFN_glBufferData              p_glBufferData;
static PFN_glDeleteBuffers           p_glDeleteBuffers;
static PFN_glVertexAttribPointer     p_glVertexAttribPointer;
static PFN_glEnableVertexAttribArray p_glEnableVertexAttribArray;
static PFN_glCreateShader            p_glCreateShader;
static PFN_glShaderSource            p_glShaderSource;
static PFN_glCompileShader           p_glCompileShader;
static PFN_glGetShaderiv             p_glGetShaderiv;
static PFN_glGetShaderInfoLog        p_glGetShaderInfoLog;
static PFN_glDeleteShader            p_glDeleteShader;
static PFN_glCreateProgram           p_glCreateProgram;
static PFN_glAttachShader            p_glAttachShader;
static PFN_glLinkProgram             p_glLinkProgram;
static PFN_glGetProgramiv            p_glGetProgramiv;
static PFN_glGetProgramInfoLog       p_glGetProgramInfoLog;
static PFN_glUseProgram              p_glUseProgram;
static PFN_glDeleteProgram           p_glDeleteProgram;
static PFN_glGetUniformLocation      p_glGetUniformLocation;
static PFN_glUniform1i               p_glUniform1i;
static PFN_glUniform1f               p_glUniform1f;
static PFN_glUniform3f               p_glUniform3f;
static PFN_glUniform4f               p_glUniform4f;
static PFN_glUniformMatrix4fv        p_glUniformMatrix4fv;
static PFN_glActiveTexture           p_glActiveTexture;
static PFN_glGenerateMipmap          p_glGenerateMipmap;

#define LOAD_GL(fn) do { \
    p_##fn = (PFN_##fn)glfwGetProcAddress(#fn); \
    if (!p_##fn) { fprintf(stderr, "Failed to load GL function: %s\n", #fn); return -1; } \
} while (0)

static int loadGLFunctions(void)
{
    LOAD_GL(glGenVertexArrays);
    LOAD_GL(glBindVertexArray);
    LOAD_GL(glDeleteVertexArrays);
    LOAD_GL(glGenBuffers);
    LOAD_GL(glBindBuffer);
    LOAD_GL(glBufferData);
    LOAD_GL(glDeleteBuffers);
    LOAD_GL(glVertexAttribPointer);
    LOAD_GL(glEnableVertexAttribArray);
    LOAD_GL(glCreateShader);
    LOAD_GL(glShaderSource);
    LOAD_GL(glCompileShader);
    LOAD_GL(glGetShaderiv);
    LOAD_GL(glGetShaderInfoLog);
    LOAD_GL(glDeleteShader);
    LOAD_GL(glCreateProgram);
    LOAD_GL(glAttachShader);
    LOAD_GL(glLinkProgram);
    LOAD_GL(glGetProgramiv);
    LOAD_GL(glGetProgramInfoLog);
    LOAD_GL(glUseProgram);
    LOAD_GL(glDeleteProgram);
    LOAD_GL(glGetUniformLocation);
    LOAD_GL(glUniform1i);
    LOAD_GL(glUniform1f);
    LOAD_GL(glUniform3f);
    LOAD_GL(glUniform4f);
    LOAD_GL(glUniformMatrix4fv);
    LOAD_GL(glActiveTexture);
    LOAD_GL(glGenerateMipmap);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* 极简向量与 4x4 列主序矩阵运算                                              */
/* ------------------------------------------------------------------------- */
typedef struct { float x, y, z; } Vec3;
typedef struct { float m[16]; } Mat4;

static Vec3 v3(float x, float y, float z) { Vec3 r = {x, y, z}; return r; }
static Vec3 v3Add(Vec3 a, Vec3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static Vec3 v3Sub(Vec3 a, Vec3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vec3 v3Scale(Vec3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static float v3Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec3 v3Cross(Vec3 a, Vec3 b)
{
    return v3(a.y * b.z - a.z * b.y,
              a.z * b.x - a.x * b.z,
              a.x * b.y - a.y * b.x);
}
static Vec3 v3Norm(Vec3 a)
{
    float len = sqrtf(v3Dot(a, a));
    return (len > 1e-6f) ? v3Scale(a, 1.0f / len) : v3(0.0f, 1.0f, 0.0f);
}

static Mat4 mat4Identity(void)
{
    Mat4 r;
    memset(&r, 0, sizeof(r));
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

static Mat4 mat4Mul(Mat4 a, Mat4 b)
{
    Mat4 r;
    for (int col = 0; col < 4; ++col)
    {
        for (int row = 0; row < 4; ++row)
        {
            r.m[col * 4 + row] =
                a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return r;
}

static Mat4 mat4Translate(Vec3 t)
{
    Mat4 r = mat4Identity();
    r.m[12] = t.x;
    r.m[13] = t.y;
    r.m[14] = t.z;
    return r;
}

static Mat4 mat4Scale(float s)
{
    Mat4 r = mat4Identity();
    r.m[0] = r.m[5] = r.m[10] = s;
    return r;
}

static Mat4 mat4RotateY(float rad)
{
    Mat4 r = mat4Identity();
    float c = cosf(rad), s = sinf(rad);
    r.m[0] =  c; r.m[8]  = s;
    r.m[2] = -s; r.m[10] = c;
    return r;
}

static Mat4 mat4RotateZ(float rad)
{
    Mat4 r = mat4Identity();
    float c = cosf(rad), s = sinf(rad);
    r.m[0] = c; r.m[4] = -s;
    r.m[1] = s; r.m[5] =  c;
    return r;
}

static Mat4 mat4Perspective(float fovYDeg, float aspect, float zNear, float zFar)
{
    Mat4 r;
    memset(&r, 0, sizeof(r));
    float f = 1.0f / tanf(fovYDeg * PI_F / 360.0f);
    r.m[0]  = f / aspect;
    r.m[5]  = f;
    r.m[10] = (zFar + zNear) / (zNear - zFar);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
    return r;
}

static Mat4 mat4LookAt(Vec3 eye, Vec3 target, Vec3 up)
{
    Vec3 f = v3Norm(v3Sub(target, eye));
    Vec3 s = v3Norm(v3Cross(f, up));
    Vec3 u = v3Cross(s, f);

    Mat4 r = mat4Identity();
    r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;  r.m[12] = -v3Dot(s, eye);
    r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;  r.m[13] = -v3Dot(u, eye);
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] =  v3Dot(f, eye);
    return r;
}

/* ------------------------------------------------------------------------- */
/* 资源路径查找、文件读取、BMP 纹理与 GLSL 着色器加载                          */
/* ------------------------------------------------------------------------- */
static FILE *openAssetFile(const char *relPath, const char *mode)
{
    static const char *kPrefixes[] = {
        "assets/",
        "../assets/",
        "../../assets/"
    };
    char fullPath[512];
    for (size_t i = 0; i < sizeof(kPrefixes) / sizeof(kPrefixes[0]); ++i)
    {
        snprintf(fullPath, sizeof(fullPath), "%s%s", kPrefixes[i], relPath);
        FILE *fp = fopen(fullPath, mode);
        if (fp) return fp;
    }
    fprintf(stderr, "Cannot open asset: %s\n", relPath);
    return NULL;
}

static char *readAssetText(const char *relPath)
{
    FILE *fp = openAssetFile(relPath, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(fp); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, fp);
    buf[n] = '\0';
    fclose(fp);
    return buf;
}

static uint32_t readU32LE(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t readU16LE(const unsigned char *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

/* 读取 24 位或 32 位无压缩 BMP 并上传为 OpenGL 2D 纹理 */
static GLuint loadBMPTexture(const char *relPath, int clampEdge)
{
    FILE *fp = openAssetFile(relPath, "rb");
    if (!fp) return 0;

    unsigned char hdr[54];
    if (fread(hdr, 1, 54, fp) != 54 || hdr[0] != 'B' || hdr[1] != 'M')
    {
        fprintf(stderr, "Invalid BMP header: %s\n", relPath);
        fclose(fp);
        return 0;
    }

    uint32_t dataOffset = readU32LE(hdr + 10);
    int32_t width       = (int32_t)readU32LE(hdr + 18);
    int32_t height      = (int32_t)readU32LE(hdr + 22);
    uint16_t bpp        = readU16LE(hdr + 28);

    int flipY = 1;
    if (height < 0)
    {
        height = -height;
        flipY = 0;
    }

    if ((bpp != 24 && bpp != 32) || width <= 0 || height <= 0)
    {
        fprintf(stderr, "Unsupported BMP format (%u bpp) in %s\n", (unsigned)bpp, relPath);
        fclose(fp);
        return 0;
    }

    int channels = bpp / 8;
    int rowStride = ((width * channels + 3) / 4) * 4;
    unsigned char *rawRow = (unsigned char *)malloc((size_t)rowStride);
    unsigned char *pixels = (unsigned char *)malloc((size_t)width * (size_t)height * (size_t)channels);
    if (!rawRow || !pixels)
    {
        free(rawRow);
        free(pixels);
        fclose(fp);
        return 0;
    }

    fseek(fp, (long)dataOffset, SEEK_SET);
    for (int y = 0; y < height; ++y)
    {
        if (fread(rawRow, 1, (size_t)rowStride, fp) != (size_t)rowStride) break;
        int dstY = flipY ? (height - 1 - y) : y;
        unsigned char *dst = pixels + (size_t)dstY * (size_t)width * (size_t)channels;
        for (int x = 0; x < width; ++x)
        {
            /* BMP 存储顺序为 BGR(A)，转换为 RGB(A) */
            dst[x * channels + 0] = rawRow[x * channels + 2];
            dst[x * channels + 1] = rawRow[x * channels + 1];
            dst[x * channels + 2] = rawRow[x * channels + 0];
            if (channels == 4)
            {
                dst[x * channels + 3] = rawRow[x * channels + 3];
            }
        }
    }
    fclose(fp);
    free(rawRow);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    GLenum fmt = (channels == 4) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, (GLint)fmt, width, height, 0, fmt, GL_UNSIGNED_BYTE, pixels);
    p_glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, clampEdge ? GL_CLAMP_TO_EDGE_X : GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE_X);

    free(pixels);
    return tex;
}

static GLuint compileShaderFromSrc(GLenum type, const char *src, const char *tag)
{
    GLuint sh = p_glCreateShader(type);
    p_glShaderSource(sh, 1, &src, NULL);
    p_glCompileShader(sh);
    GLint ok = 0;
    p_glGetShaderiv(sh, GL_COMPILE_STATUS_X, &ok);
    if (!ok)
    {
        char log[1024];
        p_glGetShaderInfoLog(sh, sizeof(log), NULL, log);
        fprintf(stderr, "Shader compile error (%s):\n%s\n", tag, log);
        p_glDeleteShader(sh);
        return 0;
    }
    return sh;
}

static GLuint createProgramFromSrc(const char *vertSrc, const char *fragSrc, const char *tag)
{
    GLuint vs = compileShaderFromSrc(GL_VERTEX_SHADER_X, vertSrc, tag);
    GLuint fs = compileShaderFromSrc(GL_FRAGMENT_SHADER_X, fragSrc, tag);
    if (!vs || !fs)
    {
        if (vs) p_glDeleteShader(vs);
        if (fs) p_glDeleteShader(fs);
        return 0;
    }

    GLuint prog = p_glCreateProgram();
    p_glAttachShader(prog, vs);
    p_glAttachShader(prog, fs);
    p_glLinkProgram(prog);
    p_glDeleteShader(vs);
    p_glDeleteShader(fs);

    GLint ok = 0;
    p_glGetProgramiv(prog, GL_LINK_STATUS_X, &ok);
    if (!ok)
    {
        char log[1024];
        p_glGetProgramInfoLog(prog, sizeof(log), NULL, log);
        fprintf(stderr, "Program link error (%s):\n%s\n", tag, log);
        p_glDeleteProgram(prog);
        return 0;
    }
    return prog;
}

static GLuint createProgramFromFiles(const char *vertFile, const char *fragFile)
{
    char *vs = readAssetText(vertFile);
    char *fs = readAssetText(fragFile);
    if (!vs || !fs)
    {
        free(vs);
        free(fs);
        return 0;
    }
    GLuint prog = createProgramFromSrc(vs, fs, vertFile);
    free(vs);
    free(fs);
    return prog;
}

/* 辅助线/网格与背景星点着色器（内联） */
static const char *kLineVertSrc =
    "#version 330 core\n"
    "layout(location = 0) in vec3 aPos;\n"
    "uniform mat4 uView;\n"
    "uniform mat4 uProj;\n"
    "uniform float uPointSize;\n"
    "void main() {\n"
    "    gl_Position = uProj * uView * vec4(aPos, 1.0);\n"
    "    gl_PointSize = uPointSize;\n"
    "}\n";

static const char *kLineFragSrc =
    "#version 330 core\n"
    "uniform vec4 uColor;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "    FragColor = uColor;\n"
    "}\n";

/* 屏幕空间透明名牌 HUD 着色器（内联） */
static const char *kHudVertSrc =
    "#version 330 core\n"
    "layout(location = 0) in vec2 aPos;\n"
    "layout(location = 1) in vec2 aUV;\n"
    "uniform vec4 uRect;\n"     /* x0, y0, width, height in NDC */
    "uniform vec4 uUVRect;\n"   /* u0, v0, u1, v1 */
    "out vec2 vUV;\n"
    "void main() {\n"
    "    vec2 p = uRect.xy + aPos * uRect.zw;\n"
    "    gl_Position = vec4(p, 0.0, 1.0);\n"
    "    vUV = mix(uUVRect.xy, uUVRect.zw, aUV);\n"
    "}\n";

static const char *kHudFragSrc =
    "#version 330 core\n"
    "in vec2 vUV;\n"
    "uniform sampler2D uTex;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "    vec4 c = texture(uTex, vUV);\n"
    "    if (c.a < 0.02) discard;\n"
    "    FragColor = c;\n"
    "}\n";

/* ------------------------------------------------------------------------- */
/* 场景状态与天体数据                                                         */
/* ------------------------------------------------------------------------- */
typedef struct {
    const char *titleName;
    const char *texFile;
    Vec3        pos;
    float       radius;
    float       tiltDeg;
    float       spinDeg;
    float       specStrength;
    int         isSun;
    GLuint      tex;
} Body;

static GLFWwindow *g_window = NULL;

static Body g_bodies[3] = {
    {"Sun (太阳)",   "sun.bmp",   {0.0f, 0.0f, 0.0f}, 1.45f,   0.0f,   0.0f, 0.00f, 1, 0},
    {"Earth (地球)", "earth.bmp", {4.4f, 0.0f, 0.0f}, 0.78f, -15.0f, 210.0f, 0.30f, 0, 0},
    {"Moon (月球)",  "moon.bmp",  {5.9f, 0.0f, 0.0f}, 0.30f,   0.0f,  40.0f, 0.04f, 0, 0}
};

/* 相机轨道参数（聚焦在日地月整体中心偏右处，初始画面三颗球构图饱满） */
static Vec3  g_camTarget   = {1.45f, -0.25f, 0.0f};
static float g_camYaw      = 12.0f;
static float g_camPitch    = 14.0f;
static float g_camDist     = 10.6f;
static float g_fovY        = 40.0f;

/* 动画与交互状态 */
static float  g_earthOrbitDeg = -18.0f;
static float  g_moonOrbitDeg  = 24.0f;
static int    g_paused        = 1;     /* 默认静止便于细致观察与点击，按 Space 开始/暂停公转 */
static int    g_enableLight   = 1;     /* L 键切换自定义着色器太阳光照开关 */
static int    g_showGrid      = 1;     /* G 键切换底部参考网格与轨道显示 */
static int    g_selectedBody  = -1;    /* -1: 无, 0: 太阳, 1: 地球, 2: 月球 */

static int    g_mouseDown     = 0;
static int    g_isDragging    = 0;
static double g_pressX        = 0.0;
static double g_pressY        = 0.0;
static double g_lastX         = 0.0;
static double g_lastY         = 0.0;
static double g_lastTime      = 0.0;

/* OpenGL 资源句柄 */
static GLuint g_sphereProg = 0;
static GLuint g_lineProg   = 0;
static GLuint g_hudProg    = 0;

static GLuint g_sphereVAO = 0, g_sphereVBO = 0, g_sphereEBO = 0;
static GLsizei g_sphereIndexCount = 0;

static GLuint g_gridVAO = 0, g_gridVBO = 0;
static GLsizei g_gridVertexCount = 0;

static GLuint g_starsVAO = 0, g_starsVBO = 0;
static GLsizei g_starsCount = 0;

static GLuint g_ringVAO = 0, g_ringVBO = 0;
static GLsizei g_ringVertexCount = 0;

static GLuint g_hudVAO = 0, g_hudVBO = 0;
static GLuint g_labelsTex = 0;

/* 更新三颗天体的世界坐标 */
static void updateBodyPositions(void)
{
    const float earthOrbitR = 4.65f;
    const float moonOrbitR  = 1.62f;

    float ea = g_earthOrbitDeg * PI_F / 180.0f;
    float ma = g_moonOrbitDeg  * PI_F / 180.0f;

    g_bodies[0].pos = v3(0.0f, 0.0f, 0.0f);
    g_bodies[1].pos = v3(earthOrbitR * cosf(ea), 0.0f, earthOrbitR * sinf(ea));
    g_bodies[2].pos = v3(
        g_bodies[1].pos.x + moonOrbitR * cosf(ma),
        0.22f * sinf(ma),
        g_bodies[1].pos.z + moonOrbitR * sinf(ma)
    );
}

static Vec3 getCameraPos(void)
{
    float yaw   = g_camYaw   * PI_F / 180.0f;
    float pitch = g_camPitch * PI_F / 180.0f;
    float cp = cosf(pitch);
    return v3(
        g_camTarget.x + g_camDist * cp * sinf(yaw),
        g_camTarget.y + g_camDist * sinf(pitch),
        g_camTarget.z + g_camDist * cp * cosf(yaw)
    );
}

static void updateWindowTitle(void)
{
    char title[160];
    if (g_selectedBody >= 0 && g_selectedBody < 3)
    {
        snprintf(title, sizeof(title), "Solar System - Selected: %s", g_bodies[g_selectedBody].titleName);
    }
    else
    {
        snprintf(title, sizeof(title), "Solar System - Click a sphere to select");
    }
    glfwSetWindowTitle(g_window, title);
}

/* ------------------------------------------------------------------------- */
/* 几何网格构建：单位球体、绿色参考网格、轨道圆环、星空与 HUD 四边形           */
/* ------------------------------------------------------------------------- */
static void buildSphereMesh(int stacks, int slices)
{
    int vertCount = (stacks + 1) * (slices + 1);
    float *verts = (float *)malloc((size_t)vertCount * 8 * sizeof(float));
    unsigned int *indices = (unsigned int *)malloc((size_t)stacks * (size_t)slices * 6 * sizeof(unsigned int));

    int vi = 0;
    for (int i = 0; i <= stacks; ++i)
    {
        float v = (float)i / (float)stacks;      /* 0 = 北极, 1 = 南极 */
        float phi = v * PI_F;
        float sp = sinf(phi), cp = cosf(phi);

        for (int j = 0; j <= slices; ++j)
        {
            float u = (float)j / (float)slices;
            float theta = u * 2.0f * PI_F;
            float x = -sp * cosf(theta);
            float y =  cp;
            float z =  sp * sinf(theta);

            verts[vi++] = x; verts[vi++] = y; verts[vi++] = z; /* pos */
            verts[vi++] = x; verts[vi++] = y; verts[vi++] = z; /* normal */
            verts[vi++] = u; verts[vi++] = v;                  /* uv */
        }
    }

    int ii = 0;
    for (int i = 0; i < stacks; ++i)
    {
        for (int j = 0; j < slices; ++j)
        {
            unsigned int a = (unsigned int)(i * (slices + 1) + j);
            unsigned int b = (unsigned int)((i + 1) * (slices + 1) + j);
            unsigned int c = b + 1;
            unsigned int d = a + 1;

            indices[ii++] = a; indices[ii++] = b; indices[ii++] = d;
            indices[ii++] = d; indices[ii++] = b; indices[ii++] = c;
        }
    }
    g_sphereIndexCount = ii;

    p_glGenVertexArrays(1, &g_sphereVAO);
    p_glGenBuffers(1, &g_sphereVBO);
    p_glGenBuffers(1, &g_sphereEBO);

    p_glBindVertexArray(g_sphereVAO);
    p_glBindBuffer(GL_ARRAY_BUFFER_X, g_sphereVBO);
    p_glBufferData(GL_ARRAY_BUFFER_X, (GLsizeiptr_t)((size_t)vertCount * 8 * sizeof(float)), verts, GL_STATIC_DRAW_X);

    p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER_X, g_sphereEBO);
    p_glBufferData(GL_ELEMENT_ARRAY_BUFFER_X, (GLsizeiptr_t)((size_t)ii * sizeof(unsigned int)), indices, GL_STATIC_DRAW_X);

    p_glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
    p_glEnableVertexAttribArray(0);
    p_glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
    p_glEnableVertexAttribArray(1);
    p_glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(6 * sizeof(float)));
    p_glEnableVertexAttribArray(2);

    p_glBindVertexArray(0);
    free(verts);
    free(indices);
}

static void buildReferenceGrid(float yLevel, int halfLines, float step)
{
    float extent = (float)halfLines * step;
    int lineCount = (halfLines * 2 + 1) * 2;
    g_gridVertexCount = lineCount * 2;
    float *verts = (float *)malloc((size_t)g_gridVertexCount * 3 * sizeof(float));

    int idx = 0;
    for (int i = -halfLines; i <= halfLines; ++i)
    {
        float p = (float)i * step;
        verts[idx++] = -extent; verts[idx++] = yLevel; verts[idx++] = p;
        verts[idx++] =  extent; verts[idx++] = yLevel; verts[idx++] = p;

        verts[idx++] = p; verts[idx++] = yLevel; verts[idx++] = -extent;
        verts[idx++] = p; verts[idx++] = yLevel; verts[idx++] =  extent;
    }

    p_glGenVertexArrays(1, &g_gridVAO);
    p_glGenBuffers(1, &g_gridVBO);
    p_glBindVertexArray(g_gridVAO);
    p_glBindBuffer(GL_ARRAY_BUFFER_X, g_gridVBO);
    p_glBufferData(GL_ARRAY_BUFFER_X, (GLsizeiptr_t)((size_t)idx * sizeof(float)), verts, GL_STATIC_DRAW_X);
    p_glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    p_glEnableVertexAttribArray(0);
    p_glBindVertexArray(0);
    free(verts);
}

static void buildUnitRing(int segments)
{
    g_ringVertexCount = segments;
    float *verts = (float *)malloc((size_t)segments * 3 * sizeof(float));
    for (int i = 0; i < segments; ++i)
    {
        float a = 2.0f * PI_F * (float)i / (float)segments;
        verts[i * 3 + 0] = cosf(a);
        verts[i * 3 + 1] = 0.0f;
        verts[i * 3 + 2] = sinf(a);
    }

    p_glGenVertexArrays(1, &g_ringVAO);
    p_glGenBuffers(1, &g_ringVBO);
    p_glBindVertexArray(g_ringVAO);
    p_glBindBuffer(GL_ARRAY_BUFFER_X, g_ringVBO);
    p_glBufferData(GL_ARRAY_BUFFER_X, (GLsizeiptr_t)((size_t)segments * 3 * sizeof(float)), verts, GL_STATIC_DRAW_X);
    p_glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    p_glEnableVertexAttribArray(0);
    p_glBindVertexArray(0);
    free(verts);
}

static void buildStarField(int count)
{
    g_starsCount = count;
    float *verts = (float *)malloc((size_t)count * 3 * sizeof(float));
    uint32_t seed = 20261218u;
    for (int i = 0; i < count; ++i)
    {
        seed = seed * 1664525u + 1013904223u;
        float u = (float)(seed & 0xFFFFu) / 65535.0f;
        seed = seed * 1664525u + 1013904223u;
        float v = (float)(seed & 0xFFFFu) / 65535.0f;

        float theta = u * 2.0f * PI_F;
        float cosPhi = 2.0f * v - 1.0f;
        float sinPhi = sqrtf(fmaxf(0.0f, 1.0f - cosPhi * cosPhi));
        float r = 42.0f;

        verts[i * 3 + 0] = r * sinPhi * cosf(theta);
        verts[i * 3 + 1] = r * cosPhi;
        verts[i * 3 + 2] = r * sinPhi * sinf(theta);
    }

    p_glGenVertexArrays(1, &g_starsVAO);
    p_glGenBuffers(1, &g_starsVBO);
    p_glBindVertexArray(g_starsVAO);
    p_glBindBuffer(GL_ARRAY_BUFFER_X, g_starsVBO);
    p_glBufferData(GL_ARRAY_BUFFER_X, (GLsizeiptr_t)((size_t)count * 3 * sizeof(float)), verts, GL_STATIC_DRAW_X);
    p_glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    p_glEnableVertexAttribArray(0);
    p_glBindVertexArray(0);
    free(verts);
}

static void buildHudQuad(void)
{
    const float quad[24] = {
        0.0f, 0.0f,  0.0f, 1.0f,
        1.0f, 0.0f,  1.0f, 1.0f,
        1.0f, 1.0f,  1.0f, 0.0f,
        0.0f, 0.0f,  0.0f, 1.0f,
        1.0f, 1.0f,  1.0f, 0.0f,
        0.0f, 1.0f,  0.0f, 0.0f
    };

    p_glGenVertexArrays(1, &g_hudVAO);
    p_glGenBuffers(1, &g_hudVBO);
    p_glBindVertexArray(g_hudVAO);
    p_glBindBuffer(GL_ARRAY_BUFFER_X, g_hudVBO);
    p_glBufferData(GL_ARRAY_BUFFER_X, sizeof(quad), quad, GL_STATIC_DRAW_X);
    p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
    p_glEnableVertexAttribArray(0);
    p_glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
    p_glEnableVertexAttribArray(1);
    p_glBindVertexArray(0);
}

/* ------------------------------------------------------------------------- */
/* 三维射线-球体求交（鼠标选择不同球体）                                      */
/* ------------------------------------------------------------------------- */
static void pickBodyAtCursor(double mx, double my)
{
    int winW = 1, winH = 1;
    glfwGetWindowSize(g_window, &winW, &winH);
    if (winW <= 0 || winH <= 0) return;

    float aspect = (float)winW / (float)winH;
    float ndcX = (float)(2.0 * mx / (double)winW - 1.0);
    float ndcY = (float)(1.0 - 2.0 * my / (double)winH);

    Vec3 eye = getCameraPos();
    Vec3 forward = v3Norm(v3Sub(g_camTarget, eye));
    Vec3 right   = v3Norm(v3Cross(forward, v3(0.0f, 1.0f, 0.0f)));
    Vec3 up      = v3Cross(right, forward);

    float tanHalfFov = tanf(g_fovY * PI_F / 360.0f);
    Vec3 rayDir = v3Norm(v3Add(
        forward,
        v3Add(v3Scale(right, ndcX * aspect * tanHalfFov),
              v3Scale(up,    ndcY * tanHalfFov))
    ));

    int bestIdx = -1;
    float bestT = 1e9f;

    for (int i = 0; i < 3; ++i)
    {
        Vec3 oc = v3Sub(eye, g_bodies[i].pos);
        float b = v3Dot(oc, rayDir);
        float c = v3Dot(oc, oc) - g_bodies[i].radius * g_bodies[i].radius;
        float disc = b * b - c;
        if (disc >= 0.0f)
        {
            float t = -b - sqrtf(disc);
            if (t < 0.0f) t = -b + sqrtf(disc);
            if (t > 0.0f && t < bestT)
            {
                bestT = t;
                bestIdx = i;
            }
        }
    }

    g_selectedBody = bestIdx;
    updateWindowTitle();
    if (g_selectedBody >= 0)
    {
        printf("Selected: %s\n", g_bodies[g_selectedBody].titleName);
    }
    else
    {
        printf("Selected: None\n");
    }
    fflush(stdout);
}

/* ------------------------------------------------------------------------- */
/* 键鼠事件回调                                                               */
/* ------------------------------------------------------------------------- */
static void resetViewState(void)
{
    g_camYaw = 12.0f;
    g_camPitch = 14.0f;
    g_camDist = 10.6f;
    g_earthOrbitDeg = -18.0f;
    g_moonOrbitDeg = 24.0f;
    g_bodies[0].spinDeg = 0.0f;
    g_bodies[1].spinDeg = 210.0f;
    g_bodies[2].spinDeg = 40.0f;
    g_enableLight = 1;
    g_showGrid = 1;
    g_selectedBody = -1;
    updateBodyPositions();
    updateWindowTitle();
}

static void myMouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;

    if (action == GLFW_PRESS)
    {
        g_mouseDown = 1;
        g_isDragging = 0;
        glfwGetCursorPos(window, &g_pressX, &g_pressY);
        g_lastX = g_pressX;
        g_lastY = g_pressY;
    }
    else if (action == GLFW_RELEASE)
    {
        double curX = 0.0, curY = 0.0;
        glfwGetCursorPos(window, &curX, &curY);
        if (g_mouseDown && !g_isDragging)
        {
            pickBodyAtCursor(curX, curY);
        }
        g_mouseDown = 0;
        g_isDragging = 0;
    }
}

static void myCursorPosCallback(GLFWwindow *window, double xpos, double ypos)
{
    (void)window;
    if (!g_mouseDown) return;

    double totalDx = xpos - g_pressX;
    double totalDy = ypos - g_pressY;
    if (!g_isDragging && (totalDx * totalDx + totalDy * totalDy) >= 25.0)
    {
        g_isDragging = 1;
    }

    if (g_isDragging)
    {
        float dx = (float)(xpos - g_lastX);
        float dy = (float)(ypos - g_lastY);
        g_camYaw   -= dx * 0.35f;
        g_camPitch += dy * 0.35f;
        if (g_camPitch >  80.0f) g_camPitch =  80.0f;
        if (g_camPitch < -70.0f) g_camPitch = -70.0f;
    }

    g_lastX = xpos;
    g_lastY = ypos;
}

static void myScrollCallback(GLFWwindow *window, double xoffset, double yoffset)
{
    (void)window;
    (void)xoffset;
    g_camDist -= (float)yoffset * 0.65f;
    if (g_camDist < 4.5f)  g_camDist = 4.5f;
    if (g_camDist > 24.0f) g_camDist = 24.0f;
}

static void myKeyCallback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (action != GLFW_PRESS) return;

    switch (key)
    {
        case GLFW_KEY_SPACE:
            g_paused = !g_paused;
            break;
        case GLFW_KEY_L:
            g_enableLight = !g_enableLight;
            break;
        case GLFW_KEY_G:
            g_showGrid = !g_showGrid;
            break;
        case GLFW_KEY_R:
            resetViewState();
            break;
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            break;
        default:
            break;
    }
}

/* ------------------------------------------------------------------------- */
/* 渲染函数：星空、参考网格/轨道、自定义着色器三球、选中高亮与名称名牌         */
/* ------------------------------------------------------------------------- */
static void drawRing(Mat4 view, Mat4 proj, Vec3 center, float radius, float r, float g, float b, float a, float lineWidth)
{
    Mat4 model = mat4Mul(mat4Translate(center), mat4Scale(radius));
    Mat4 mv = mat4Mul(view, model);

    p_glUseProgram(g_lineProg);
    p_glUniformMatrix4fv(p_glGetUniformLocation(g_lineProg, "uView"), 1, GL_FALSE, mv.m);
    p_glUniformMatrix4fv(p_glGetUniformLocation(g_lineProg, "uProj"), 1, GL_FALSE, proj.m);
    p_glUniform1f(p_glGetUniformLocation(g_lineProg, "uPointSize"), 1.0f);
    p_glUniform4f(p_glGetUniformLocation(g_lineProg, "uColor"), r, g, b, a);

    glLineWidth(lineWidth);
    p_glBindVertexArray(g_ringVAO);
    glDrawArrays(GL_LINE_LOOP, 0, g_ringVertexCount);
}

static void myDisplay(void)
{
    double now = glfwGetTime();
    float dt = (float)(now - g_lastTime);
    g_lastTime = now;

    if (!g_paused)
    {
        g_earthOrbitDeg += dt * 16.0f;
        g_moonOrbitDeg  += dt * 68.0f;
        g_bodies[0].spinDeg += dt * 8.0f;
        g_bodies[1].spinDeg += dt * 36.0f;
        g_bodies[2].spinDeg += dt * 20.0f;
        updateBodyPositions();
    }

    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(g_window, &fbW, &fbH);
    if (fbW <= 0 || fbH <= 0) return;

    float aspect = (float)fbW / (float)fbH;
    glViewport(0, 0, fbW, fbH);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    Vec3 eye = getCameraPos();
    Mat4 view = mat4LookAt(eye, g_camTarget, v3(0.0f, 1.0f, 0.0f));
    Mat4 proj = mat4Perspective(g_fovY, aspect, 0.1f, 120.0f);

    /* 1. 远景星空点 */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    p_glUseProgram(g_lineProg);
    p_glUniformMatrix4fv(p_glGetUniformLocation(g_lineProg, "uView"), 1, GL_FALSE, view.m);
    p_glUniformMatrix4fv(p_glGetUniformLocation(g_lineProg, "uProj"), 1, GL_FALSE, proj.m);
    p_glUniform1f(p_glGetUniformLocation(g_lineProg, "uPointSize"), 2.0f);
    p_glUniform4f(p_glGetUniformLocation(g_lineProg, "uColor"), 0.80f, 0.86f, 0.96f, 0.65f);
    p_glBindVertexArray(g_starsVAO);
    glDrawArrays(GL_POINTS, 0, g_starsCount);
    glDepthMask(GL_TRUE);

    /* 2. 绿色参考网格平面与轨道圆环 */
    if (g_showGrid)
    {
        p_glUseProgram(g_lineProg);
        p_glUniformMatrix4fv(p_glGetUniformLocation(g_lineProg, "uView"), 1, GL_FALSE, view.m);
        p_glUniformMatrix4fv(p_glGetUniformLocation(g_lineProg, "uProj"), 1, GL_FALSE, proj.m);
        p_glUniform1f(p_glGetUniformLocation(g_lineProg, "uPointSize"), 1.0f);
        p_glUniform4f(p_glGetUniformLocation(g_lineProg, "uColor"), 0.22f, 0.72f, 0.34f, 0.38f);
        glLineWidth(1.0f);
        p_glBindVertexArray(g_gridVAO);
        glDrawArrays(GL_LINES, 0, g_gridVertexCount);

        /* 地球与月球轨道示意环 */
        drawRing(view, proj, v3(0.0f, 0.0f, 0.0f), 4.65f, 0.38f, 0.62f, 0.88f, 0.32f, 1.2f);
        drawRing(view, proj, g_bodies[1].pos,      1.62f, 0.65f, 0.70f, 0.80f, 0.28f, 1.0f);
    }

    /* 3. 使用自定义顶点与片段着色器绘制太阳、地球、月球 */
    glDisable(GL_BLEND);
    p_glUseProgram(g_sphereProg);
    p_glUniformMatrix4fv(p_glGetUniformLocation(g_sphereProg, "uView"), 1, GL_FALSE, view.m);
    p_glUniformMatrix4fv(p_glGetUniformLocation(g_sphereProg, "uProj"), 1, GL_FALSE, proj.m);
    p_glUniform3f(p_glGetUniformLocation(g_sphereProg, "uSunPos"),
                  g_bodies[0].pos.x, g_bodies[0].pos.y, g_bodies[0].pos.z);
    p_glUniform3f(p_glGetUniformLocation(g_sphereProg, "uViewPos"), eye.x, eye.y, eye.z);
    p_glUniform1i(p_glGetUniformLocation(g_sphereProg, "uEnableLight"), g_enableLight);
    p_glUniform1i(p_glGetUniformLocation(g_sphereProg, "uTex"), 0);

    p_glBindVertexArray(g_sphereVAO);
    p_glActiveTexture(GL_TEXTURE0_X);

    for (int i = 0; i < 3; ++i)
    {
        Mat4 model = mat4Translate(g_bodies[i].pos);
        model = mat4Mul(model, mat4RotateZ(g_bodies[i].tiltDeg * PI_F / 180.0f));
        model = mat4Mul(model, mat4RotateY(g_bodies[i].spinDeg * PI_F / 180.0f));
        model = mat4Mul(model, mat4Scale(g_bodies[i].radius));

        p_glUniformMatrix4fv(p_glGetUniformLocation(g_sphereProg, "uModel"), 1, GL_FALSE, model.m);
        p_glUniform1i(p_glGetUniformLocation(g_sphereProg, "uIsSun"), g_bodies[i].isSun);
        p_glUniform1i(p_glGetUniformLocation(g_sphereProg, "uSelected"), (g_selectedBody == i) ? 1 : 0);
        p_glUniform1f(p_glGetUniformLocation(g_sphereProg, "uSpecStrength"), g_bodies[i].specStrength);

        glBindTexture(GL_TEXTURE_2D, g_bodies[i].tex);
        glDrawElements(GL_TRIANGLES, g_sphereIndexCount, GL_UNSIGNED_INT, 0);
    }

    /* 4. 若选中某个球体，在地面绘制定位圆环并在屏幕顶部居中显示清晰中英文名牌 */
    if (g_selectedBody >= 0 && g_selectedBody < 3)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        Vec3 bp = g_bodies[g_selectedBody].pos;
        float r = g_bodies[g_selectedBody].radius * 1.18f;
        drawRing(view, proj, v3(bp.x, -1.64f, bp.z), r, 0.45f, 0.85f, 1.00f, 0.85f, 2.0f);

        /* 在屏幕顶部居中绘制透明胶囊名牌（保持 512:96 原始宽高比） */
        float boxH = 0.165f;
        float boxW = boxH * (512.0f / 96.0f) / aspect;
        float x0 = -0.5f * boxW;
        float y0 =  0.76f;

        float v0 = (float)g_selectedBody / 3.0f;
        float v1 = (float)(g_selectedBody + 1) / 3.0f;

        glDisable(GL_DEPTH_TEST);
        p_glUseProgram(g_hudProg);
        p_glUniform4f(p_glGetUniformLocation(g_hudProg, "uRect"), x0, y0, boxW, boxH);
        p_glUniform4f(p_glGetUniformLocation(g_hudProg, "uUVRect"), 0.0f, v0, 1.0f, v1);
        p_glUniform1i(p_glGetUniformLocation(g_hudProg, "uTex"), 0);

        p_glActiveTexture(GL_TEXTURE0_X);
        glBindTexture(GL_TEXTURE_2D, g_labelsTex);
        p_glBindVertexArray(g_hudVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
    }

    p_glBindVertexArray(0);
}

/* ------------------------------------------------------------------------- */
/* 初始化与清理                                                               */
/* ------------------------------------------------------------------------- */
static int myInit(void)
{
    if (!glfwInit())
    {
        fprintf(stderr, "Failed to initialize GLFW.\n");
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);

    g_window = glfwCreateWindow(1000, 620, "Solar System - Click a sphere to select", NULL, NULL);
    if (!g_window)
    {
        fprintf(stderr, "Failed to create GLFW window.\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);

    if (loadGLFunctions() != 0)
    {
        glfwDestroyWindow(g_window);
        glfwTerminate();
        return -1;
    }

    glfwSetMouseButtonCallback(g_window, myMouseButtonCallback);
    glfwSetCursorPosCallback(g_window, myCursorPosCallback);
    glfwSetScrollCallback(g_window, myScrollCallback);
    glfwSetKeyCallback(g_window, myKeyCallback);

    g_sphereProg = createProgramFromFiles("sphere.vert", "sphere.frag");
    g_lineProg   = createProgramFromSrc(kLineVertSrc, kLineFragSrc, "line");
    g_hudProg    = createProgramFromSrc(kHudVertSrc,  kHudFragSrc,  "hud");
    if (!g_sphereProg || !g_lineProg || !g_hudProg)
    {
        return -1;
    }

    for (int i = 0; i < 3; ++i)
    {
        g_bodies[i].tex = loadBMPTexture(g_bodies[i].texFile, 0);
        if (!g_bodies[i].tex) return -1;
    }
    g_labelsTex = loadBMPTexture("labels.bmp", 1);
    if (!g_labelsTex) return -1;

    buildSphereMesh(48, 96);
    buildReferenceGrid(-1.65f, 18, 0.85f);
    buildUnitRing(128);
    buildStarField(420);
    buildHudQuad();

    updateBodyPositions();
    updateWindowTitle();

    glClearColor(0.03f, 0.04f, 0.07f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE_X);
    glEnable(GL_PROGRAM_POINT_SIZE_X);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    g_lastTime = glfwGetTime();
    return 0;
}

static void myClose(void)
{
    for (int i = 0; i < 3; ++i)
    {
        if (g_bodies[i].tex) glDeleteTextures(1, &g_bodies[i].tex);
    }
    if (g_labelsTex) glDeleteTextures(1, &g_labelsTex);

    if (g_sphereProg) p_glDeleteProgram(g_sphereProg);
    if (g_lineProg)   p_glDeleteProgram(g_lineProg);
    if (g_hudProg)    p_glDeleteProgram(g_hudProg);

    if (g_sphereVAO) p_glDeleteVertexArrays(1, &g_sphereVAO);
    if (g_sphereVBO) p_glDeleteBuffers(1, &g_sphereVBO);
    if (g_sphereEBO) p_glDeleteBuffers(1, &g_sphereEBO);
    if (g_gridVAO)   p_glDeleteVertexArrays(1, &g_gridVAO);
    if (g_gridVBO)   p_glDeleteBuffers(1, &g_gridVBO);
    if (g_starsVAO)  p_glDeleteVertexArrays(1, &g_starsVAO);
    if (g_starsVBO)  p_glDeleteBuffers(1, &g_starsVBO);
    if (g_ringVAO)   p_glDeleteVertexArrays(1, &g_ringVAO);
    if (g_ringVBO)   p_glDeleteBuffers(1, &g_ringVBO);
    if (g_hudVAO)    p_glDeleteVertexArrays(1, &g_hudVAO);
    if (g_hudVBO)    p_glDeleteBuffers(1, &g_hudVBO);

    if (g_window)
    {
        glfwDestroyWindow(g_window);
        g_window = NULL;
    }
    glfwTerminate();
}

int main(void)
{
    if (myInit() != 0)
    {
        return -1;
    }

    while (!glfwWindowShouldClose(g_window))
    {
        myDisplay();
        glfwSwapBuffers(g_window);
        glfwPollEvents();
    }

    myClose();
    return 0;
}
