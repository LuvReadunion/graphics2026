/*
 * Lab 2: Solar System with Custom GLSL Lighting, Image Textures & Mouse Picking
 * Student: 22651180 秦翎峰
 *
 * Features:
 *   1. Point light source located at the Sun (self-luminous Sun + lit Earth & Moon)
 *   2. Image-based texture mapping (textures/sun.bmp, earth.bmp, moon.bmp)
 *   3. Custom GLSL 330 core Vertex & Fragment shaders (Blinn-Phong lighting + attenuation)
 *   4. Mouse picking via Ray-Sphere intersection: click any sphere to highlight
 *      and display its name on the HUD overlay, window title, and console.
 */

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#elif defined(__APPLE__)
#include <OpenGL/gl3.h>
#else
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI_F 3.14159265358979323846f

/* Ensure GL 3.3 tokens/typedefs exist on all platforms (including Windows <GL/gl.h>) */
#ifndef APIENTRYP
#define APIENTRYP APIENTRY *
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_TEXTURE0 0x84C0
#define GL_CLAMP_TO_EDGE 0x812F
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef char GLchar;
#endif

/* =========================================================================
 * Minimal cross-platform OpenGL 3.3 function loader (zero GLAD/GLEW needed)
 * ========================================================================= */
typedef GLuint (APIENTRYP PFN_CreateShader)(GLenum);
typedef void   (APIENTRYP PFN_ShaderSource)(GLuint, GLsizei, const GLchar *const *, const GLint *);
typedef void   (APIENTRYP PFN_CompileShader)(GLuint);
typedef void   (APIENTRYP PFN_GetShaderiv)(GLuint, GLenum, GLint *);
typedef void   (APIENTRYP PFN_GetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void   (APIENTRYP PFN_DeleteShader)(GLuint);
typedef GLuint (APIENTRYP PFN_CreateProgram)(void);
typedef void   (APIENTRYP PFN_AttachShader)(GLuint, GLuint);
typedef void   (APIENTRYP PFN_LinkProgram)(GLuint);
typedef void   (APIENTRYP PFN_GetProgramiv)(GLuint, GLenum, GLint *);
typedef void   (APIENTRYP PFN_GetProgramInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void   (APIENTRYP PFN_UseProgram)(GLuint);
typedef void   (APIENTRYP PFN_DeleteProgram)(GLuint);
typedef GLint  (APIENTRYP PFN_GetUniformLocation)(GLuint, const GLchar *);
typedef void   (APIENTRYP PFN_Uniform1i)(GLint, GLint);
typedef void   (APIENTRYP PFN_Uniform1f)(GLint, GLfloat);
typedef void   (APIENTRYP PFN_Uniform3fv)(GLint, GLsizei, const GLfloat *);
typedef void   (APIENTRYP PFN_Uniform4fv)(GLint, GLsizei, const GLfloat *);
typedef void   (APIENTRYP PFN_UniformMatrix3fv)(GLint, GLsizei, GLboolean, const GLfloat *);
typedef void   (APIENTRYP PFN_UniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat *);
typedef void   (APIENTRYP PFN_GenVertexArrays)(GLsizei, GLuint *);
typedef void   (APIENTRYP PFN_BindVertexArray)(GLuint);
typedef void   (APIENTRYP PFN_DeleteVertexArrays)(GLsizei, const GLuint *);
typedef void   (APIENTRYP PFN_GenBuffers)(GLsizei, GLuint *);
typedef void   (APIENTRYP PFN_BindBuffer)(GLenum, GLuint);
typedef void   (APIENTRYP PFN_BufferData)(GLenum, GLsizeiptr, const void *, GLenum);
typedef void   (APIENTRYP PFN_DeleteBuffers)(GLsizei, const GLuint *);
typedef void   (APIENTRYP PFN_EnableVertexAttribArray)(GLuint);
typedef void   (APIENTRYP PFN_VertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
typedef void   (APIENTRYP PFN_ActiveTexture)(GLenum);
typedef void   (APIENTRYP PFN_GenerateMipmap)(GLenum);

static struct {
    PFN_CreateShader            CreateShader;
    PFN_ShaderSource            ShaderSource;
    PFN_CompileShader           CompileShader;
    PFN_GetShaderiv             GetShaderiv;
    PFN_GetShaderInfoLog        GetShaderInfoLog;
    PFN_DeleteShader            DeleteShader;
    PFN_CreateProgram           CreateProgram;
    PFN_AttachShader            AttachShader;
    PFN_LinkProgram             LinkProgram;
    PFN_GetProgramiv            GetProgramiv;
    PFN_GetProgramInfoLog       GetProgramInfoLog;
    PFN_UseProgram              UseProgram;
    PFN_DeleteProgram           DeleteProgram;
    PFN_GetUniformLocation      GetUniformLocation;
    PFN_Uniform1i               Uniform1i;
    PFN_Uniform1f               Uniform1f;
    PFN_Uniform3fv              Uniform3fv;
    PFN_Uniform4fv              Uniform4fv;
    PFN_UniformMatrix3fv        UniformMatrix3fv;
    PFN_UniformMatrix4fv        UniformMatrix4fv;
    PFN_GenVertexArrays         GenVertexArrays;
    PFN_BindVertexArray         BindVertexArray;
    PFN_DeleteVertexArrays      DeleteVertexArrays;
    PFN_GenBuffers              GenBuffers;
    PFN_BindBuffer              BindBuffer;
    PFN_BufferData              BufferData;
    PFN_DeleteBuffers           DeleteBuffers;
    PFN_EnableVertexAttribArray EnableVertexAttribArray;
    PFN_VertexAttribPointer     VertexAttribPointer;
    PFN_ActiveTexture           ActiveTexture;
    PFN_GenerateMipmap          GenerateMipmap;
} glx_fn;

static int loadGLFunctions(void) {
    #define LOAD_GL(field, name) do { \
        GLFWglproc p = glfwGetProcAddress(name); \
        if (!p) { fprintf(stderr, "Failed to load OpenGL symbol: %s\n", name); return 0; } \
        memcpy(&glx_fn.field, &p, sizeof(p)); \
    } while (0)

    LOAD_GL(CreateShader,            "glCreateShader");
    LOAD_GL(ShaderSource,            "glShaderSource");
    LOAD_GL(CompileShader,           "glCompileShader");
    LOAD_GL(GetShaderiv,             "glGetShaderiv");
    LOAD_GL(GetShaderInfoLog,        "glGetShaderInfoLog");
    LOAD_GL(DeleteShader,            "glDeleteShader");
    LOAD_GL(CreateProgram,           "glCreateProgram");
    LOAD_GL(AttachShader,            "glAttachShader");
    LOAD_GL(LinkProgram,             "glLinkProgram");
    LOAD_GL(GetProgramiv,            "glGetProgramiv");
    LOAD_GL(GetProgramInfoLog,       "glGetProgramInfoLog");
    LOAD_GL(UseProgram,              "glUseProgram");
    LOAD_GL(DeleteProgram,           "glDeleteProgram");
    LOAD_GL(GetUniformLocation,      "glGetUniformLocation");
    LOAD_GL(Uniform1i,               "glUniform1i");
    LOAD_GL(Uniform1f,               "glUniform1f");
    LOAD_GL(Uniform3fv,              "glUniform3fv");
    LOAD_GL(Uniform4fv,              "glUniform4fv");
    LOAD_GL(UniformMatrix3fv,        "glUniformMatrix3fv");
    LOAD_GL(UniformMatrix4fv,        "glUniformMatrix4fv");
    LOAD_GL(GenVertexArrays,         "glGenVertexArrays");
    LOAD_GL(BindVertexArray,         "glBindVertexArray");
    LOAD_GL(DeleteVertexArrays,      "glDeleteVertexArrays");
    LOAD_GL(GenBuffers,              "glGenBuffers");
    LOAD_GL(BindBuffer,              "glBindBuffer");
    LOAD_GL(BufferData,              "glBufferData");
    LOAD_GL(DeleteBuffers,           "glDeleteBuffers");
    LOAD_GL(EnableVertexAttribArray, "glEnableVertexAttribArray");
    LOAD_GL(VertexAttribPointer,     "glVertexAttribPointer");
    LOAD_GL(ActiveTexture,           "glActiveTexture");
    LOAD_GL(GenerateMipmap,          "glGenerateMipmap");
    #undef LOAD_GL
    return 1;
}

/* =========================================================================
 * Vector & Matrix Math (column-major Mat4 matching OpenGL)
 * ========================================================================= */
typedef struct { float x, y, z; } Vec3;
typedef struct { float m[16]; } Mat4;

static Vec3 v3(float x, float y, float z) { Vec3 r = {x, y, z}; return r; }
static Vec3 v3Sub(Vec3 a, Vec3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vec3 v3Scale(Vec3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static float v3Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec3 v3Cross(Vec3 a, Vec3 b) {
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static Vec3 v3Norm(Vec3 a) {
    float len = sqrtf(v3Dot(a, a));
    return (len > 1e-6f) ? v3Scale(a, 1.0f / len) : v3(0.0f, 1.0f, 0.0f);
}

static Mat4 m4Identity(void) {
    Mat4 r;
    memset(r.m, 0, sizeof(r.m));
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

static Mat4 m4Mul(Mat4 a, Mat4 b) {
    Mat4 r;
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            r.m[col * 4 + row] =
                a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return r;
}

static Mat4 m4Translate(Vec3 t) {
    Mat4 r = m4Identity();
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
    return r;
}

static Mat4 m4Scale(float s) {
    Mat4 r = m4Identity();
    r.m[0] = r.m[5] = r.m[10] = s;
    return r;
}

static Mat4 m4RotateY(float rad) {
    Mat4 r = m4Identity();
    float c = cosf(rad), s = sinf(rad);
    r.m[0] = c;  r.m[8]  = s;
    r.m[2] = -s; r.m[10] = c;
    return r;
}

static Mat4 m4RotateZ(float rad) {
    Mat4 r = m4Identity();
    float c = cosf(rad), s = sinf(rad);
    r.m[0] = c; r.m[4] = -s;
    r.m[1] = s; r.m[5] = c;
    return r;
}

static Mat4 m4Perspective(float fovDeg, float aspect, float zNear, float zFar) {
    Mat4 r;
    memset(r.m, 0, sizeof(r.m));
    float f = 1.0f / tanf(fovDeg * 0.5f * PI_F / 180.0f);
    r.m[0] = f / aspect;
    r.m[5] = f;
    r.m[10] = (zFar + zNear) / (zNear - zFar);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
    return r;
}

static Mat4 m4LookAt(Vec3 eye, Vec3 center, Vec3 up) {
    Vec3 f = v3Norm(v3Sub(center, eye));
    Vec3 s = v3Norm(v3Cross(f, up));
    Vec3 u = v3Cross(s, f);
    Mat4 r = m4Identity();
    r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;  r.m[12] = -v3Dot(s, eye);
    r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;  r.m[13] = -v3Dot(u, eye);
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] =  v3Dot(f, eye);
    return r;
}

/* General 4x4 matrix inverse for unprojecting mouse ray into world space */
static int m4Inverse(Mat4 m, Mat4 *out) {
    float inv[16];
    const float *a = m.m;
    inv[0]  =  a[5]*a[10]*a[15] - a[5]*a[11]*a[14] - a[9]*a[6]*a[15] + a[9]*a[7]*a[14] + a[13]*a[6]*a[11] - a[13]*a[7]*a[10];
    inv[4]  = -a[4]*a[10]*a[15] + a[4]*a[11]*a[14] + a[8]*a[6]*a[15] - a[8]*a[7]*a[14] - a[12]*a[6]*a[11] + a[12]*a[7]*a[10];
    inv[8]  =  a[4]*a[9]*a[15]  - a[4]*a[11]*a[13] - a[8]*a[5]*a[15] + a[8]*a[7]*a[13] + a[12]*a[5]*a[11] - a[12]*a[7]*a[9];
    inv[12] = -a[4]*a[9]*a[14]  + a[4]*a[10]*a[13] + a[8]*a[5]*a[14] - a[8]*a[6]*a[13] - a[12]*a[5]*a[10] + a[12]*a[6]*a[9];
    inv[1]  = -a[1]*a[10]*a[15] + a[1]*a[11]*a[14] + a[9]*a[2]*a[15] - a[9]*a[3]*a[14] - a[13]*a[2]*a[11] + a[13]*a[3]*a[10];
    inv[5]  =  a[0]*a[10]*a[15] - a[0]*a[11]*a[14] - a[8]*a[2]*a[15] + a[8]*a[3]*a[14] + a[12]*a[2]*a[11] - a[12]*a[3]*a[10];
    inv[9]  = -a[0]*a[9]*a[15]  + a[0]*a[11]*a[13] + a[8]*a[1]*a[15] - a[8]*a[3]*a[13] - a[12]*a[1]*a[11] + a[12]*a[3]*a[9];
    inv[13] =  a[0]*a[9]*a[14]  - a[0]*a[10]*a[13] - a[8]*a[1]*a[14] + a[8]*a[2]*a[13] + a[12]*a[1]*a[10] - a[12]*a[2]*a[9];
    inv[2]  =  a[1]*a[6]*a[15]  - a[1]*a[7]*a[14]  - a[5]*a[2]*a[15] + a[5]*a[3]*a[14] + a[13]*a[2]*a[7]  - a[13]*a[3]*a[6];
    inv[6]  = -a[0]*a[6]*a[15]  + a[0]*a[7]*a[14]  + a[4]*a[2]*a[15] - a[4]*a[3]*a[14] - a[12]*a[2]*a[7]  + a[12]*a[3]*a[6];
    inv[10] =  a[0]*a[5]*a[15]  - a[0]*a[7]*a[13]  - a[4]*a[1]*a[15] + a[4]*a[3]*a[13] + a[12]*a[1]*a[7]  - a[12]*a[3]*a[5];
    inv[14] = -a[0]*a[5]*a[14]  + a[0]*a[6]*a[13]  + a[4]*a[1]*a[14] - a[4]*a[2]*a[13] - a[12]*a[1]*a[6]  + a[12]*a[2]*a[5];
    inv[3]  = -a[1]*a[6]*a[11]  + a[1]*a[7]*a[10]  + a[5]*a[2]*a[11] - a[5]*a[3]*a[10] - a[9]*a[2]*a[7]   + a[9]*a[3]*a[6];
    inv[7]  =  a[0]*a[6]*a[11]  - a[0]*a[7]*a[10]  - a[4]*a[2]*a[11] + a[4]*a[3]*a[10] + a[8]*a[2]*a[7]   - a[8]*a[3]*a[6];
    inv[11] = -a[0]*a[5]*a[11]  + a[0]*a[7]*a[9]   + a[4]*a[1]*a[11] - a[4]*a[3]*a[9]  - a[8]*a[1]*a[7]   + a[8]*a[3]*a[5];
    inv[15] =  a[0]*a[5]*a[10]  - a[0]*a[6]*a[9]   - a[4]*a[1]*a[10] + a[4]*a[2]*a[9]  + a[8]*a[1]*a[6]   - a[8]*a[2]*a[5];
    float det = a[0]*inv[0] + a[1]*inv[4] + a[2]*inv[8] + a[3]*inv[12];
    if (fabsf(det) < 1e-8f) return 0;
    float invDet = 1.0f / det;
    for (int i = 0; i < 16; ++i) out->m[i] = inv[i] * invDet;
    return 1;
}

static void m4ExtractNormal3(Mat4 m, float out3x3[9]) {
    /* Since sphere models use uniform scale + rotation + translation,
       normal matrix = upper-left 3x3 normalized by uniform scale. */
    out3x3[0] = m.m[0]; out3x3[1] = m.m[1]; out3x3[2] = m.m[2];
    out3x3[3] = m.m[4]; out3x3[4] = m.m[5]; out3x3[5] = m.m[6];
    out3x3[6] = m.m[8]; out3x3[7] = m.m[9]; out3x3[8] = m.m[10];
}

/* =========================================================================
 * Resource Loaders (Multi-path file resolver, BMP texture & GLSL shaders)
 * ========================================================================= */
static FILE *openAssetFile(const char *relPath, const char *mode) {
    static const char *prefixes[] = {"", "../", "../../", "实验2/", "../实验2/"};
    char buf[512];
    for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); ++i) {
        snprintf(buf, sizeof(buf), "%s%s", prefixes[i], relPath);
        FILE *fp = fopen(buf, mode);
        if (fp) return fp;
    }
    return NULL;
}

static char *readTextAsset(const char *relPath) {
    FILE *fp = openAssetFile(relPath, "rb");
    if (!fp) {
        fprintf(stderr, "Cannot open asset: %s\n", relPath);
        return NULL;
    }
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(fp); return NULL; }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf); fclose(fp); return NULL;
    }
    buf[sz] = '\0';
    fclose(fp);
    return buf;
}

static uint16_t rdU16(const unsigned char *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t rdU32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static int32_t rdI32(const unsigned char *p) { return (int32_t)rdU32(p); }

static GLuint loadBMPTexture(const char *relPath) {
    FILE *fp = openAssetFile(relPath, "rb");
    if (!fp) {
        fprintf(stderr, "Failed to open BMP texture: %s\n", relPath);
        return 0;
    }
    unsigned char hdr[54];
    if (fread(hdr, 1, 54, fp) != 54 || hdr[0] != 'B' || hdr[1] != 'M') {
        fprintf(stderr, "Invalid BMP header: %s\n", relPath);
        fclose(fp);
        return 0;
    }
    uint32_t dataOffset = rdU32(hdr + 10);
    int32_t width = rdI32(hdr + 18);
    int32_t heightSigned = rdI32(hdr + 22);
    uint16_t bpp = rdU16(hdr + 28);
    int topDown = (heightSigned < 0);
    int height = topDown ? -heightSigned : heightSigned;
    if (width <= 0 || height <= 0 || (bpp != 24 && bpp != 32)) {
        fprintf(stderr, "Unsupported BMP format (%dx%d, %u bpp): %s\n", width, height, bpp, relPath);
        fclose(fp);
        return 0;
    }

    int bytesPerPx = bpp / 8;
    size_t rowStride = ((size_t)width * (size_t)bytesPerPx + 3u) & ~3u;
    unsigned char *rowBuf = (unsigned char *)malloc(rowStride);
    unsigned char *rgb = (unsigned char *)malloc((size_t)width * (size_t)height * 3u);
    if (!rowBuf || !rgb) {
        free(rowBuf); free(rgb); fclose(fp);
        return 0;
    }

    fseek(fp, (long)dataOffset, SEEK_SET);
    for (int y = 0; y < height; ++y) {
        if (fread(rowBuf, 1, rowStride, fp) != rowStride) break;
        /* Store with row 0 at top of image matching sphere v=0 (north pole) -> v=1 (south pole) */
        int dstY = topDown ? y : (height - 1 - y);
        unsigned char *dst = rgb + (size_t)dstY * (size_t)width * 3u;
        for (int x = 0; x < width; ++x) {
            dst[x * 3 + 0] = rowBuf[x * bytesPerPx + 2];
            dst[x * 3 + 1] = rowBuf[x * bytesPerPx + 1];
            dst[x * 3 + 2] = rowBuf[x * bytesPerPx + 0];
        }
    }
    free(rowBuf);
    fclose(fp);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    glx_fn.GenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    free(rgb);
    return tex;
}

static GLuint compileShaderFromSrc(GLenum type, const char *src, const char *label) {
    GLuint s = glx_fn.CreateShader(type);
    glx_fn.ShaderSource(s, 1, &src, NULL);
    glx_fn.CompileShader(s);
    GLint ok = 0;
    glx_fn.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glx_fn.GetShaderInfoLog(s, sizeof(log), NULL, log);
        fprintf(stderr, "Shader compile error (%s):\n%s\n", label, log);
        glx_fn.DeleteShader(s);
        return 0;
    }
    return s;
}

static GLuint buildProgram(const char *vertSrc, const char *fragSrc, const char *label) {
    GLuint vs = compileShaderFromSrc(GL_VERTEX_SHADER, vertSrc, label);
    GLuint fs = compileShaderFromSrc(GL_FRAGMENT_SHADER, fragSrc, label);
    if (!vs || !fs) {
        if (vs) glx_fn.DeleteShader(vs);
        if (fs) glx_fn.DeleteShader(fs);
        return 0;
    }
    GLuint prog = glx_fn.CreateProgram();
    glx_fn.AttachShader(prog, vs);
    glx_fn.AttachShader(prog, fs);
    glx_fn.LinkProgram(prog);
    glx_fn.DeleteShader(vs);
    glx_fn.DeleteShader(fs);
    GLint ok = 0;
    glx_fn.GetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glx_fn.GetProgramInfoLog(prog, sizeof(log), NULL, log);
        fprintf(stderr, "Program link error (%s):\n%s\n", label, log);
        glx_fn.DeleteProgram(prog);
        return 0;
    }
    return prog;
}

/* =========================================================================
 * Geometry Builders (UV Sphere, Ground Grid, Orbit Circle, Starfield)
 * ========================================================================= */
typedef struct {
    GLuint vao, vbo, ebo;
    GLsizei count;
} Mesh;

static Mesh createSphereMesh(int stacks, int slices) {
    int vertCount = (stacks + 1) * (slices + 1);
    int idxCount = stacks * slices * 6;
    float *verts = (float *)malloc((size_t)vertCount * 8u * sizeof(float));
    unsigned int *idxs = (unsigned int *)malloc((size_t)idxCount * sizeof(unsigned int));

    int v = 0;
    for (int i = 0; i <= stacks; ++i) {
        float vTex = (float)i / (float)stacks;
        float phi = vTex * PI_F;
        float sp = sinf(phi), cp = cosf(phi);
        for (int j = 0; j <= slices; ++j) {
            float uTex = (float)j / (float)slices;
            float theta = uTex * 2.0f * PI_F;
            float nx = sp * cosf(theta);
            float ny = cp;
            float nz = sp * sinf(theta);
            verts[v++] = nx; verts[v++] = ny; verts[v++] = nz;
            verts[v++] = nx; verts[v++] = ny; verts[v++] = nz;
            verts[v++] = uTex; verts[v++] = vTex;
        }
    }

    int k = 0;
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            unsigned int r1 = (unsigned int)(i * (slices + 1) + j);
            unsigned int r2 = (unsigned int)((i + 1) * (slices + 1) + j);
            idxs[k++] = r1;     idxs[k++] = r2;     idxs[k++] = r1 + 1;
            idxs[k++] = r1 + 1; idxs[k++] = r2;     idxs[k++] = r2 + 1;
        }
    }

    Mesh m = {0, 0, 0, idxCount};
    glx_fn.GenVertexArrays(1, &m.vao);
    glx_fn.GenBuffers(1, &m.vbo);
    glx_fn.GenBuffers(1, &m.ebo);
    glx_fn.BindVertexArray(m.vao);
    glx_fn.BindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glx_fn.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)vertCount * 8u * sizeof(float)), verts, GL_STATIC_DRAW);
    glx_fn.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
    glx_fn.BufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)((size_t)idxCount * sizeof(unsigned int)), idxs, GL_STATIC_DRAW);
    glx_fn.EnableVertexAttribArray(0);
    glx_fn.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * (GLsizei)sizeof(float), (const void *)0);
    glx_fn.EnableVertexAttribArray(1);
    glx_fn.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * (GLsizei)sizeof(float), (const void *)(3 * sizeof(float)));
    glx_fn.EnableVertexAttribArray(2);
    glx_fn.VertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * (GLsizei)sizeof(float), (const void *)(6 * sizeof(float)));
    glx_fn.BindVertexArray(0);

    free(verts);
    free(idxs);
    return m;
}

static Mesh createLineMesh(const float *posData, int vertexCount) {
    float *verts = (float *)calloc((size_t)vertexCount * 8u, sizeof(float));
    for (int i = 0; i < vertexCount; ++i) {
        verts[i * 8 + 0] = posData[i * 3 + 0];
        verts[i * 8 + 1] = posData[i * 3 + 1];
        verts[i * 8 + 2] = posData[i * 3 + 2];
        verts[i * 8 + 4] = 1.0f;
    }
    Mesh m = {0, 0, 0, vertexCount};
    glx_fn.GenVertexArrays(1, &m.vao);
    glx_fn.GenBuffers(1, &m.vbo);
    glx_fn.BindVertexArray(m.vao);
    glx_fn.BindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glx_fn.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)vertexCount * 8u * sizeof(float)), verts, GL_STATIC_DRAW);
    glx_fn.EnableVertexAttribArray(0);
    glx_fn.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * (GLsizei)sizeof(float), (const void *)0);
    glx_fn.EnableVertexAttribArray(1);
    glx_fn.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * (GLsizei)sizeof(float), (const void *)(3 * sizeof(float)));
    glx_fn.EnableVertexAttribArray(2);
    glx_fn.VertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * (GLsizei)sizeof(float), (const void *)(6 * sizeof(float)));
    glx_fn.BindVertexArray(0);
    free(verts);
    return m;
}

static Mesh createGroundGridMesh(float halfExtent, float step, float yLevel) {
    int linesPerAxis = (int)(2.0f * halfExtent / step) + 1;
    int maxVerts = linesPerAxis * 4;
    float *pos = (float *)malloc((size_t)maxVerts * 3u * sizeof(float));
    int n = 0;
    for (int i = 0; i < linesPerAxis; ++i) {
        float c = -halfExtent + (float)i * step;
        pos[n*3+0] = c;           pos[n*3+1] = yLevel; pos[n*3+2] = -halfExtent; n++;
        pos[n*3+0] = c;           pos[n*3+1] = yLevel; pos[n*3+2] =  halfExtent; n++;
        pos[n*3+0] = -halfExtent; pos[n*3+1] = yLevel; pos[n*3+2] = c;           n++;
        pos[n*3+0] =  halfExtent; pos[n*3+1] = yLevel; pos[n*3+2] = c;           n++;
    }
    Mesh m = createLineMesh(pos, n);
    free(pos);
    return m;
}

static Mesh createUnitCircleMesh(int segments) {
    float *pos = (float *)malloc((size_t)segments * 3u * sizeof(float));
    for (int i = 0; i < segments; ++i) {
        float a = (float)i / (float)segments * 2.0f * PI_F;
        pos[i * 3 + 0] = cosf(a);
        pos[i * 3 + 1] = 0.0f;
        pos[i * 3 + 2] = sinf(a);
    }
    Mesh m = createLineMesh(pos, segments);
    free(pos);
    return m;
}

/* =========================================================================
 * Built-in 5x7 Bitmap Font & 2D HUD Renderer (Zero External Font Deps)
 * ========================================================================= */
static const char *kHudVertSrc =
    "#version 330 core\n"
    "layout(location = 0) in vec2 aPos;\n"
    "void main() { gl_Position = vec4(aPos, 0.0, 1.0); }\n";

static const char *kHudFragSrc =
    "#version 330 core\n"
    "uniform vec4 uColor;\n"
    "out vec4 FragColor;\n"
    "void main() { FragColor = uColor; }\n";

static const uint8_t *getGlyph5x7(char c) {
    static const uint8_t g_space[7] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    static const uint8_t g_colon[7] = {0x00,0x04,0x04,0x00,0x04,0x04,0x00};
    static const uint8_t g_dash[7]  = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00};
    static const uint8_t g_dot[7]   = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C};
    static const uint8_t g_comma[7] = {0x00,0x00,0x00,0x00,0x04,0x04,0x08};
    static const uint8_t g_slash[7] = {0x01,0x02,0x02,0x04,0x08,0x08,0x10};
    static const uint8_t g_bar[7]   = {0x04,0x04,0x04,0x04,0x04,0x04,0x04};
    static const uint8_t g_lp[7]    = {0x02,0x04,0x08,0x08,0x08,0x04,0x02};
    static const uint8_t g_rp[7]    = {0x08,0x04,0x02,0x02,0x02,0x04,0x08};
    static const uint8_t g_lb[7]    = {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E};
    static const uint8_t g_rb[7]    = {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E};
    static const uint8_t digits[10][7] = {
        {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* 0 */
        {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
        {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, /* 2 */
        {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}, /* 3 */
        {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
        {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* 5 */
        {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
        {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
        {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
        {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, /* 9 */
    };
    static const uint8_t letters[26][7] = {
        {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* A */
        {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* B */
        {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, /* C */
        {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, /* D */
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* E */
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* F */
        {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, /* G */
        {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* H */
        {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* I */
        {0x07,0x02,0x02,0x02,0x12,0x12,0x0C}, /* J */
        {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* K */
        {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, /* L */
        {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, /* M */
        {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, /* N */
        {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, /* O */
        {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, /* P */
        {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, /* Q */
        {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, /* R */
        {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, /* S */
        {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, /* T */
        {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, /* U */
        {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, /* V */
        {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, /* W */
        {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, /* X */
        {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, /* Y */
        {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, /* Z */
    };
    unsigned char uc = (unsigned char)toupper((unsigned char)c);
    if (uc >= 'A' && uc <= 'Z') return letters[uc - 'A'];
    if (uc >= '0' && uc <= '9') return digits[uc - '0'];
    switch (uc) {
        case ':': return g_colon;
        case '-': return g_dash;
        case '.': return g_dot;
        case ',': return g_comma;
        case '/': return g_slash;
        case '|': return g_bar;
        case '(': return g_lp;
        case ')': return g_rp;
        case '[': return g_lb;
        case ']': return g_rb;
        default:  return g_space;
    }
}

static void pushQuad2D(float *buf, int *nVerts, float x0, float y0, float x1, float y1, int fbW, int fbH) {
    float nx0 = (x0 / (float)fbW) * 2.0f - 1.0f;
    float nx1 = (x1 / (float)fbW) * 2.0f - 1.0f;
    float ny0 = 1.0f - (y0 / (float)fbH) * 2.0f;
    float ny1 = 1.0f - (y1 / (float)fbH) * 2.0f;
    int i = (*nVerts) * 2;
    buf[i+0] = nx0; buf[i+1] = ny0;
    buf[i+2] = nx0; buf[i+3] = ny1;
    buf[i+4] = nx1; buf[i+5] = ny1;
    buf[i+6] = nx0; buf[i+7] = ny0;
    buf[i+8] = nx1; buf[i+9] = ny1;
    buf[i+10]= nx1; buf[i+11]= ny0;
    *nVerts += 6;
}

static void drawHudRect(GLuint hudProg, GLuint hudVao, GLuint hudVbo,
                        float x, float y, float w, float h,
                        int fbW, int fbH, const float color[4]) {
    float verts[12];
    int n = 0;
    pushQuad2D(verts, &n, x, y, x + w, y + h, fbW, fbH);
    glx_fn.UseProgram(hudProg);
    glx_fn.Uniform4fv(glx_fn.GetUniformLocation(hudProg, "uColor"), 1, color);
    glx_fn.BindVertexArray(hudVao);
    glx_fn.BindBuffer(GL_ARRAY_BUFFER, hudVbo);
    glx_fn.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(verts)), verts, GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, n);
}

static void drawHudText(GLuint hudProg, GLuint hudVao, GLuint hudVbo,
                        float startX, float startY, float pxScale,
                        const char *text, int fbW, int fbH, const float color[4]) {
    size_t len = strlen(text);
    if (len == 0) return;
    /* Max 35 pixels per char -> 210 vertices per char */
    float *verts = (float *)malloc(len * 210u * 2u * sizeof(float));
    if (!verts) return;
    int n = 0;
    float cx = startX;
    for (size_t ci = 0; ci < len; ++ci) {
        const uint8_t *rows = getGlyph5x7(text[ci]);
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (rows[r] & (1u << (4 - c))) {
                    float px = cx + (float)c * pxScale;
                    float py = startY + (float)r * pxScale;
                    pushQuad2D(verts, &n, px, py, px + pxScale, py + pxScale, fbW, fbH);
                }
            }
        }
        cx += 6.0f * pxScale;
    }
    if (n > 0) {
        glx_fn.UseProgram(hudProg);
        glx_fn.Uniform4fv(glx_fn.GetUniformLocation(hudProg, "uColor"), 1, color);
        glx_fn.BindVertexArray(hudVao);
        glx_fn.BindBuffer(GL_ARRAY_BUFFER, hudVbo);
        glx_fn.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)n * 2u * sizeof(float)), verts, GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, n);
    }
    free(verts);
}

/* =========================================================================
 * Scene State & Celestial Body Definitions
 * ========================================================================= */
enum BodyId { BODY_NONE = -1, BODY_SUN = 0, BODY_EARTH = 1, BODY_MOON = 2 };

typedef struct {
    const char *name;
    const char *role;
    float radius;
    float orbitRadius;
    float orbitSpeed;
    float spinSpeed;
    float axialTiltDeg;
    float ambient;
    float specStrength;
    float shininess;
    int isEmissive;
    GLuint texture;
    Vec3 worldPos;
} CelestialBody;

typedef struct {
    GLFWwindow *window;
    GLuint solarProg;
    GLuint hudProg;
    GLuint hudVao, hudVbo;
    Mesh sphereMesh;
    Mesh gridMesh;
    Mesh circleMesh;

    CelestialBody bodies[3];
    int selectedBody;

    float simTime;
    int paused;
    int lightMode;  /* 0: Blinn-Phong, 1: Diffuse, 2: Unlit */
    int showGrid;

    /* Orbit Camera */
    float camYawDeg;
    float camPitchDeg;
    float camDist;

    /* Mouse interaction */
    int mouseDown;
    int dragged;
    double pressX, pressY;
    double lastX, lastY;

    Mat4 lastView;
    Mat4 lastProj;
    Vec3 lastCamPos;
} AppState;

static AppState gApp;

static void updateBodyPositions(AppState *app) {
    float t = app->simTime;
    /* Sun fixed at origin as point light source */
    app->bodies[BODY_SUN].worldPos = v3(0.0f, 0.0f, 0.0f);

    /* Earth orbits Sun in XZ plane */
    float ea = 0.35f + t * app->bodies[BODY_EARTH].orbitSpeed;
    float er = app->bodies[BODY_EARTH].orbitRadius;
    app->bodies[BODY_EARTH].worldPos = v3(er * cosf(ea), 0.0f, er * sinf(ea));

    /* Moon orbits Earth with slight 8-degree inclination */
    float ma = 0.05f + t * app->bodies[BODY_MOON].orbitSpeed;
    float mr = app->bodies[BODY_MOON].orbitRadius;
    Vec3 ep = app->bodies[BODY_EARTH].worldPos;
    app->bodies[BODY_MOON].worldPos = v3(
        ep.x + mr * cosf(ma),
        ep.y + mr * sinf(ma) * 0.14f,
        ep.z + mr * sinf(ma)
    );
}

static void updateWindowTitle(AppState *app) {
    char title[160];
    if (app->selectedBody >= 0 && app->selectedBody < 3) {
        snprintf(title, sizeof(title),
                 "Solar System (Lab 2) - Selected: %s (%s)",
                 app->bodies[app->selectedBody].name,
                 app->bodies[app->selectedBody].role);
    } else {
        snprintf(title, sizeof(title),
                 "Solar System (Lab 2) - Click Sun / Earth / Moon to Select");
    }
    glfwSetWindowTitle(app->window, title);
}

/* Ray-Sphere Intersection Picking */
static int pickCelestialBody(AppState *app, double mouseX, double mouseY) {
    int winW = 1, winH = 1;
    glfwGetWindowSize(app->window, &winW, &winH);
    if (winW <= 0 || winH <= 0) return BODY_NONE;

    float ndcX = (2.0f * (float)mouseX) / (float)winW - 1.0f;
    float ndcY = 1.0f - (2.0f * (float)mouseY) / (float)winH;

    Mat4 invProj, invView;
    if (!m4Inverse(app->lastProj, &invProj) || !m4Inverse(app->lastView, &invView)) {
        return BODY_NONE;
    }

    /* Unproject NDC point on near plane to eye space */
    float cx = ndcX, cy = ndcY, cz = -1.0f, cw = 1.0f;
    float ex = invProj.m[0]*cx + invProj.m[4]*cy + invProj.m[8]*cz  + invProj.m[12]*cw;
    float ey = invProj.m[1]*cx + invProj.m[5]*cy + invProj.m[9]*cz  + invProj.m[13]*cw;
    float ez = -1.0f;

    /* Transform direction to world space */
    Vec3 rayDir = v3Norm(v3(
        invView.m[0]*ex + invView.m[4]*ey + invView.m[8]*ez,
        invView.m[1]*ex + invView.m[5]*ey + invView.m[9]*ez,
        invView.m[2]*ex + invView.m[6]*ey + invView.m[10]*ez
    ));
    Vec3 rayOrig = app->lastCamPos;

    int bestId = BODY_NONE;
    float bestT = 1e9f;
    for (int i = 0; i < 3; ++i) {
        Vec3 oc = v3Sub(rayOrig, app->bodies[i].worldPos);
        /* Slightly enlarge pick radius for tiny Moon so clicking is comfortable */
        float r = app->bodies[i].radius * (i == BODY_MOON ? 1.25f : 1.04f);
        float b = v3Dot(oc, rayDir);
        float c = v3Dot(oc, oc) - r * r;
        float disc = b * b - c;
        if (disc >= 0.0f) {
            float t = -b - sqrtf(disc);
            if (t < 0.0f) t = -b + sqrtf(disc);
            if (t > 0.0f && t < bestT) {
                bestT = t;
                bestId = i;
            }
        }
    }
    return bestId;
}

/* =========================================================================
 * GLFW Input Callbacks
 * ========================================================================= */
static void onMouseButton(GLFWwindow *win, int button, int action, int mods) {
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(win, &mx, &my);
    if (action == GLFW_PRESS) {
        gApp.mouseDown = 1;
        gApp.dragged = 0;
        gApp.pressX = gApp.lastX = mx;
        gApp.pressY = gApp.lastY = my;
    } else if (action == GLFW_RELEASE) {
        if (gApp.mouseDown && !gApp.dragged) {
            int hit = pickCelestialBody(&gApp, mx, my);
            gApp.selectedBody = hit;
            updateWindowTitle(&gApp);
            if (hit >= 0) {
                printf("[Pick] Selected: %s (%s)\n", gApp.bodies[hit].name, gApp.bodies[hit].role);
            } else {
                printf("[Pick] Selection cleared.\n");
            }
            fflush(stdout);
        }
        gApp.mouseDown = 0;
    }
}

static void onCursorPos(GLFWwindow *win, double mx, double my) {
    (void)win;
    if (!gApp.mouseDown) return;
    double dx = mx - gApp.lastX;
    double dy = my - gApp.lastY;
    if (fabs(mx - gApp.pressX) + fabs(my - gApp.pressY) > 5.0) {
        gApp.dragged = 1;
    }
    if (gApp.dragged) {
        gApp.camYawDeg += (float)dx * 0.35f;
        gApp.camPitchDeg += (float)dy * 0.30f;
        if (gApp.camPitchDeg > 80.0f) gApp.camPitchDeg = 80.0f;
        if (gApp.camPitchDeg < -20.0f) gApp.camPitchDeg = -20.0f;
    }
    gApp.lastX = mx;
    gApp.lastY = my;
}

static void onScroll(GLFWwindow *win, double xoff, double yoff) {
    (void)win; (void)xoff;
    gApp.camDist -= (float)yoff * 0.75f;
    if (gApp.camDist < 4.0f) gApp.camDist = 4.0f;
    if (gApp.camDist > 26.0f) gApp.camDist = 26.0f;
}

static void onKey(GLFWwindow *win, int key, int scancode, int action, int mods) {
    (void)scancode; (void)mods;
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(win, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        gApp.paused = !gApp.paused;
    } else if (key == GLFW_KEY_L) {
        gApp.lightMode = (gApp.lightMode + 1) % 3;
    } else if (key == GLFW_KEY_G) {
        gApp.showGrid = !gApp.showGrid;
    } else if (key == GLFW_KEY_R) {
        gApp.camYawDeg = 18.0f;
        gApp.camPitchDeg = 16.0f;
        gApp.camDist = 11.2f;
        gApp.selectedBody = BODY_NONE;
        gApp.lightMode = 0;
        gApp.paused = 0;
        updateWindowTitle(&gApp);
    }
}

/* =========================================================================
 * Render Scene & HUD
 * ========================================================================= */
static void renderFrame(AppState *app, int fbW, int fbH) {
    glViewport(0, 0, fbW, fbH);
    glClearColor(0.08f, 0.09f, 0.11f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    float aspect = (fbH > 0) ? ((float)fbW / (float)fbH) : 1.6f;
    float yaw = app->camYawDeg * PI_F / 180.0f;
    float pitch = app->camPitchDeg * PI_F / 180.0f;
    Vec3 camPos = v3(
        app->camDist * cosf(pitch) * sinf(yaw),
        app->camDist * sinf(pitch),
        app->camDist * cosf(pitch) * cosf(yaw)
    );
    Vec3 target = v3(1.1f, -0.25f, 0.0f);
    Mat4 view = m4LookAt(camPos, target, v3(0.0f, 1.0f, 0.0f));
    Mat4 proj = m4Perspective(42.0f, aspect, 0.1f, 120.0f);
    app->lastView = view;
    app->lastProj = proj;
    app->lastCamPos = camPos;

    GLuint prog = app->solarProg;
    glx_fn.UseProgram(prog);

    GLint locModel   = glx_fn.GetUniformLocation(prog, "uModel");
    GLint locView    = glx_fn.GetUniformLocation(prog, "uView");
    GLint locProj    = glx_fn.GetUniformLocation(prog, "uProjection");
    GLint locNorm    = glx_fn.GetUniformLocation(prog, "uNormalMat");
    GLint locLightP  = glx_fn.GetUniformLocation(prog, "uLightPos");
    GLint locViewP   = glx_fn.GetUniformLocation(prog, "uViewPos");
    GLint locLightC  = glx_fn.GetUniformLocation(prog, "uLightColor");
    GLint locUseTex  = glx_fn.GetUniformLocation(prog, "uUseTex");
    GLint locEmiss   = glx_fn.GetUniformLocation(prog, "uIsEmissive");
    GLint locLMode   = glx_fn.GetUniformLocation(prog, "uLightMode");
    GLint locSel     = glx_fn.GetUniformLocation(prog, "uSelected");
    GLint locAmb     = glx_fn.GetUniformLocation(prog, "uAmbientStrength");
    GLint locSpec    = glx_fn.GetUniformLocation(prog, "uSpecStrength");
    GLint locShin    = glx_fn.GetUniformLocation(prog, "uShininess");
    GLint locSolid   = glx_fn.GetUniformLocation(prog, "uSolidColor");
    GLint locFade    = glx_fn.GetUniformLocation(prog, "uGridFade");

    float lightPos[3]   = {0.0f, 0.0f, 0.0f};
    float viewPosArr[3] = {camPos.x, camPos.y, camPos.z};
    float lightCol[3]   = {1.0f, 0.96f, 0.88f};
    glx_fn.UniformMatrix4fv(locView, 1, GL_FALSE, view.m);
    glx_fn.UniformMatrix4fv(locProj, 1, GL_FALSE, proj.m);
    glx_fn.Uniform3fv(locLightP, 1, lightPos);
    glx_fn.Uniform3fv(locViewP,  1, viewPosArr);
    glx_fn.Uniform3fv(locLightC, 1, lightCol);
    glx_fn.Uniform1i(glx_fn.GetUniformLocation(prog, "uTex"), 0);
    glx_fn.Uniform1i(locLMode, app->lightMode);

    /* 1. Draw green reference ground grid & planetary orbit rings */
    if (app->showGrid) {
        Mat4 id = m4Identity();
        float n3[9];
        m4ExtractNormal3(id, n3);
        glx_fn.UniformMatrix4fv(locModel, 1, GL_FALSE, id.m);
        glx_fn.UniformMatrix3fv(locNorm, 1, GL_FALSE, n3);
        glx_fn.Uniform1i(locUseTex, 0);
        glx_fn.Uniform1i(locSel, 0);

        float gridColor[3] = {0.26f, 0.72f, 0.30f};
        glx_fn.Uniform3fv(locSolid, 1, gridColor);
        glx_fn.Uniform1f(locFade, 16.5f);
        glx_fn.BindVertexArray(app->gridMesh.vao);
        glDrawArrays(GL_LINES, 0, app->gridMesh.count);

        /* Earth orbit ring */
        float orbitCol[3] = {0.25f, 0.42f, 0.56f};
        glx_fn.Uniform3fv(locSolid, 1, orbitCol);
        glx_fn.Uniform1f(locFade, 0.0f);
        Mat4 earthOrbit = m4Scale(app->bodies[BODY_EARTH].orbitRadius);
        glx_fn.UniformMatrix4fv(locModel, 1, GL_FALSE, earthOrbit.m);
        glx_fn.BindVertexArray(app->circleMesh.vao);
        glDrawArrays(GL_LINE_LOOP, 0, app->circleMesh.count);

        /* Moon orbit ring around Earth */
        Mat4 moonOrbit = m4Mul(
            m4Translate(app->bodies[BODY_EARTH].worldPos),
            m4Scale(app->bodies[BODY_MOON].orbitRadius)
        );
        glx_fn.UniformMatrix4fv(locModel, 1, GL_FALSE, moonOrbit.m);
        glDrawArrays(GL_LINE_LOOP, 0, app->circleMesh.count);
    }

    /* 2. Draw Sun, Earth, Moon with custom GLSL lighting & image textures */
    glx_fn.ActiveTexture(GL_TEXTURE0);
    glx_fn.BindVertexArray(app->sphereMesh.vao);
    glx_fn.Uniform1i(locUseTex, 1);
    glx_fn.Uniform1f(locFade, 0.0f);

    for (int i = 0; i < 3; ++i) {
        const CelestialBody *b = &app->bodies[i];
        Mat4 model = m4Mul(
            m4Translate(b->worldPos),
            m4Mul(
                m4RotateZ(b->axialTiltDeg * PI_F / 180.0f),
                m4Mul(m4RotateY(app->simTime * b->spinSpeed), m4Scale(b->radius))
            )
        );
        float n3[9];
        m4ExtractNormal3(model, n3);
        glx_fn.UniformMatrix4fv(locModel, 1, GL_FALSE, model.m);
        glx_fn.UniformMatrix3fv(locNorm, 1, GL_FALSE, n3);
        glx_fn.Uniform1i(locEmiss, b->isEmissive);
        glx_fn.Uniform1i(locSel, (app->selectedBody == i) ? 1 : 0);
        glx_fn.Uniform1f(locAmb, b->ambient);
        glx_fn.Uniform1f(locSpec, b->specStrength);
        glx_fn.Uniform1f(locShin, b->shininess);
        glBindTexture(GL_TEXTURE_2D, b->texture);
        glDrawElements(GL_TRIANGLES, app->sphereMesh.count, GL_UNSIGNED_INT, (const void *)0);
    }

    /* 3. Highlight halo ring around currently selected celestial body */
    if (app->selectedBody >= 0 && app->selectedBody < 3) {
        const CelestialBody *b = &app->bodies[app->selectedBody];
        glx_fn.Uniform1i(locUseTex, 0);
        glx_fn.Uniform1i(locSel, 0);
        glx_fn.Uniform1f(locFade, 0.0f);
        float selCol[3] = {0.35f, 0.95f, 1.00f};
        glx_fn.Uniform3fv(locSolid, 1, selCol);

        Mat4 ringM = m4Mul(m4Translate(b->worldPos), m4Scale(b->radius * 1.24f));
        glx_fn.UniformMatrix4fv(locModel, 1, GL_FALSE, ringM.m);
        glx_fn.BindVertexArray(app->circleMesh.vao);
        glDrawArrays(GL_LINE_LOOP, 0, app->circleMesh.count);
    }

    /* 4. 2D HUD Overlay: display selected object name clearly on screen */
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float uiScale = (fbW >= 1200) ? 2.6f : 2.1f;
    float panelBg[4]     = {0.04f, 0.09f, 0.17f, 0.82f};
    float panelBorder[4] = {0.26f, 0.68f, 0.96f, 0.92f};
    float textAccent[4]  = {0.42f, 0.95f, 1.00f, 1.00f};
    float textWhite[4]   = {0.95f, 0.97f, 1.00f, 1.00f};
    float textMuted[4]   = {0.72f, 0.80f, 0.90f, 1.00f};

    char line1[128], line2[128], footer[160];
    if (app->selectedBody >= 0 && app->selectedBody < 3) {
        const CelestialBody *b = &app->bodies[app->selectedBody];
        snprintf(line1, sizeof(line1), "SELECTED: %s (%s)", b->name, b->role);
        snprintf(line2, sizeof(line2), "RADIUS: %.2f  |  POS: (%.1f, %.1f, %.1f)",
                 b->radius, b->worldPos.x, b->worldPos.y, b->worldPos.z);
    } else {
        snprintf(line1, sizeof(line1), "SELECTED: NONE");
        snprintf(line2, sizeof(line2), "CLICK SUN / EARTH / MOON TO PICK");
    }

    const char *modeName = (app->lightMode == 0) ? "BLINN-PHONG"
                         : (app->lightMode == 1) ? "DIFFUSE ONLY"
                         : "UNLIT TEXTURE";
    snprintf(footer, sizeof(footer), "SHADER: %s  |  [CLICK] PICK  [DRAG] ORBIT  [SPACE] %s  [L] LIGHT",
             modeName, app->paused ? "RESUME" : "PAUSE");

    float px = 18.0f, py = 18.0f;
    float pw = 450.0f * (uiScale / 2.1f);
    float ph = 66.0f * (uiScale / 2.1f);
    drawHudRect(app->hudProg, app->hudVao, app->hudVbo, px - 2.0f, py - 2.0f, pw + 4.0f, ph + 4.0f, fbW, fbH, panelBorder);
    drawHudRect(app->hudProg, app->hudVao, app->hudVbo, px, py, pw, ph, fbW, fbH, panelBg);
    drawHudText(app->hudProg, app->hudVao, app->hudVbo, px + 14.0f, py + 12.0f, uiScale, line1, fbW, fbH,
                (app->selectedBody >= 0) ? textAccent : textWhite);
    drawHudText(app->hudProg, app->hudVao, app->hudVbo, px + 14.0f, py + 12.0f + 11.5f * uiScale, uiScale * 0.80f,
                line2, fbW, fbH, textMuted);

    float footScale = uiScale * 0.72f;
    drawHudRect(app->hudProg, app->hudVao, app->hudVbo, 0.0f, (float)fbH - 30.0f, (float)fbW, 30.0f, fbW, fbH, panelBg);
    drawHudText(app->hudProg, app->hudVao, app->hudVbo, 18.0f, (float)fbH - 20.0f, footScale, footer, fbW, fbH, textMuted);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

/* =========================================================================
 * Lifecycle: myInit / myClose / main
 * ========================================================================= */
static int myInit(AppState *app) {
    if (!loadGLFunctions()) return 0;

    char *vertSrc = readTextAsset("shaders/solar.vert");
    char *fragSrc = readTextAsset("shaders/solar.frag");
    if (!vertSrc || !fragSrc) {
        free(vertSrc); free(fragSrc);
        return 0;
    }
    app->solarProg = buildProgram(vertSrc, fragSrc, "solar");
    free(vertSrc);
    free(fragSrc);
    if (!app->solarProg) return 0;

    app->hudProg = buildProgram(kHudVertSrc, kHudFragSrc, "hud");
    if (!app->hudProg) return 0;

    glx_fn.GenVertexArrays(1, &app->hudVao);
    glx_fn.GenBuffers(1, &app->hudVbo);
    glx_fn.BindVertexArray(app->hudVao);
    glx_fn.BindBuffer(GL_ARRAY_BUFFER, app->hudVbo);
    glx_fn.EnableVertexAttribArray(0);
    glx_fn.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * (GLsizei)sizeof(float), (const void *)0);
    glx_fn.BindVertexArray(0);

    app->sphereMesh = createSphereMesh(48, 64);
    app->gridMesh   = createGroundGridMesh(16.0f, 1.0f, -2.15f);
    app->circleMesh = createUnitCircleMesh(128);

    app->bodies[BODY_SUN] = (CelestialBody){
        "SUN", "LIGHT SOURCE", 1.55f, 0.0f, 0.0f, 0.25f, 0.0f,
        1.0f, 0.0f, 1.0f, 1, loadBMPTexture("textures/sun.bmp"), v3(0, 0, 0)
    };
    app->bodies[BODY_EARTH] = (CelestialBody){
        "EARTH", "PLANET", 0.66f, 4.45f, 0.42f, 1.30f, 23.4f,
        0.16f, 0.58f, 36.0f, 0, loadBMPTexture("textures/earth.bmp"), v3(0, 0, 0)
    };
    app->bodies[BODY_MOON] = (CelestialBody){
        "MOON", "SATELLITE", 0.28f, 1.38f, 1.75f, 0.60f, 6.7f,
        0.18f, 0.16f, 12.0f, 0, loadBMPTexture("textures/moon.bmp"), v3(0, 0, 0)
    };

    for (int i = 0; i < 3; ++i) {
        if (!app->bodies[i].texture) return 0;
    }

    app->selectedBody = BODY_NONE;
    app->simTime = 0.0f;
    app->paused = 0;
    app->lightMode = 0;
    app->showGrid = 1;
    app->camYawDeg = 18.0f;
    app->camPitchDeg = 16.0f;
    app->camDist = 11.2f;
    updateBodyPositions(app);
    return 1;
}

static void myClose(AppState *app) {
    for (int i = 0; i < 3; ++i) {
        if (app->bodies[i].texture) glDeleteTextures(1, &app->bodies[i].texture);
    }
    if (app->sphereMesh.vao) glx_fn.DeleteVertexArrays(1, &app->sphereMesh.vao);
    if (app->sphereMesh.vbo) glx_fn.DeleteBuffers(1, &app->sphereMesh.vbo);
    if (app->sphereMesh.ebo) glx_fn.DeleteBuffers(1, &app->sphereMesh.ebo);
    if (app->gridMesh.vao)   glx_fn.DeleteVertexArrays(1, &app->gridMesh.vao);
    if (app->gridMesh.vbo)   glx_fn.DeleteBuffers(1, &app->gridMesh.vbo);
    if (app->circleMesh.vao) glx_fn.DeleteVertexArrays(1, &app->circleMesh.vao);
    if (app->circleMesh.vbo) glx_fn.DeleteBuffers(1, &app->circleMesh.vbo);
    if (app->hudVao)         glx_fn.DeleteVertexArrays(1, &app->hudVao);
    if (app->hudVbo)         glx_fn.DeleteBuffers(1, &app->hudVbo);
    if (app->solarProg)      glx_fn.DeleteProgram(app->solarProg);
    if (app->hudProg)        glx_fn.DeleteProgram(app->hudProg);
}

int main(void) {
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW.\n");
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);

    gApp.window = glfwCreateWindow(1080, 660, "Solar System (Lab 2)", NULL, NULL);
    if (!gApp.window) {
        fprintf(stderr, "Failed to create GLFW OpenGL 3.3 window.\n");
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(gApp.window);
    glfwSwapInterval(1);

    if (!myInit(&gApp)) {
        fprintf(stderr, "Initialization failed. Make sure shaders/ and textures/ exist.\n");
        myClose(&gApp);
        glfwDestroyWindow(gApp.window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    updateWindowTitle(&gApp);
    glfwSetMouseButtonCallback(gApp.window, onMouseButton);
    glfwSetCursorPosCallback(gApp.window, onCursorPos);
    glfwSetScrollCallback(gApp.window, onScroll);
    glfwSetKeyCallback(gApp.window, onKey);

    double prevTime = glfwGetTime();
    while (!glfwWindowShouldClose(gApp.window)) {
        double now = glfwGetTime();
        float dt = (float)(now - prevTime);
        prevTime = now;
        if (dt > 0.1f) dt = 0.1f;

        if (!gApp.paused) {
            gApp.simTime += dt;
            updateBodyPositions(&gApp);
        }

        int fbW = 1, fbH = 1;
        glfwGetFramebufferSize(gApp.window, &fbW, &fbH);
        renderFrame(&gApp, fbW, fbH);

        glfwSwapBuffers(gApp.window);
        glfwPollEvents();
    }

    myClose(&gApp);
    glfwDestroyWindow(gApp.window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
