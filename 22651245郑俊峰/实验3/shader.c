#include "viewer.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

enum {
    VERTEX_SHADER = 0x8B31, FRAGMENT_SHADER = 0x8B30,
    COMPILE_STATUS = 0x8B81, LINK_STATUS = 0x8B82,
    FRAMEBUFFER = 0x8D40, DEPTH_ATTACHMENT = 0x8D00,
    COMPLETE = 0x8CD5, SHADOW_SIZE = 2048, CLAMP_TO_EDGE = 0x812F
};

// Windows 的 opengl32.lib 只直接导出 OpenGL 1.1，后续接口由当前上下文提供。
#define GL_FUNCTIONS(X) \
    X(GLuint, CreateShader, (GLenum)) \
    X(void, ShaderSource, (GLuint, GLsizei, const char *const *, const GLint *)) \
    X(void, CompileShader, (GLuint)) \
    X(void, GetShaderiv, (GLuint, GLenum, GLint *)) \
    X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei *, char *)) \
    X(void, DeleteShader, (GLuint)) \
    X(GLuint, CreateProgram, (void)) \
    X(void, AttachShader, (GLuint, GLuint)) \
    X(void, LinkProgram, (GLuint)) \
    X(void, GetProgramiv, (GLuint, GLenum, GLint *)) \
    X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei *, char *)) \
    X(void, UseProgram, (GLuint)) \
    X(void, DeleteProgram, (GLuint)) \
    X(GLint, GetUniformLocation, (GLuint, const char *)) \
    X(void, Uniform1i, (GLint, GLint)) \
    X(void, Uniform3f, (GLint, GLfloat, GLfloat, GLfloat)) \
    X(void, UniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat *)) \
    X(void, GenFramebuffers, (GLsizei, GLuint *)) \
    X(void, BindFramebuffer, (GLenum, GLuint)) \
    X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
    X(GLenum, CheckFramebufferStatus, (GLenum)) \
    X(void, DeleteFramebuffers, (GLsizei, const GLuint *))

#define DECLARE(ret, name, args) typedef ret (APIENTRY *name##Fn) args; static name##Fn name;
GL_FUNCTIONS(DECLARE)
#undef DECLARE

static GLuint program, depthMap, shadowBuffer;
static GLint viewPos, lightState, groundPass, shadowTransform;

static BOOL loadFunctions(void)
{
#define LOAD(ret, name, args) \
    name = (name##Fn)wglGetProcAddress("gl" #name); \
    if ((uintptr_t)name <= 3 || (uintptr_t)name == UINTPTR_MAX) return FALSE;
    GL_FUNCTIONS(LOAD)
#undef LOAD
    return TRUE;
}

BOOL assetPath(wchar_t *path, size_t capacity, const wchar_t *relative)
{
    DWORD length = GetModuleFileNameW(NULL, path, (DWORD)capacity);
    if (length == 0 || length >= capacity) return FALSE;
    wchar_t *slash = wcsrchr(path, L'\\');
    if (!slash || (size_t)(slash + 1 - path) + wcslen(relative) >= capacity) return FALSE;
    wcscpy_s(slash + 1, capacity - (size_t)(slash + 1 - path), relative);
    return TRUE;
}

static GLuint compileShader(GLenum type, const wchar_t *filename)
{
    wchar_t path[1024];
    FILE *file = NULL;
    if (!assetPath(path, 1024, filename) || _wfopen_s(&file, path, L"rb") != 0) {
        MessageBoxW(NULL, filename, L"找不到着色器文件", MB_ICONERROR);
        return 0;
    }

    char source[16384];
    size_t length = fread(source, 1, sizeof source - 1, file);
    BOOL valid = length > 0 && feof(file) && !ferror(file);
    fclose(file);
    if (!valid) {
        MessageBoxW(NULL, filename, L"着色器读取失败或超出 16 KiB", MB_ICONERROR);
        return 0;
    }
    source[length] = '\0';
    GLuint shader = CreateShader(type);
    const char *code = source;
    ShaderSource(shader, 1, &code, NULL);
    CompileShader(shader);
    GLint ok = 0;
    GetShaderiv(shader, COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = {0};
        GetShaderInfoLog(shader, sizeof log, NULL, log);
        MessageBoxA(NULL, log, "GLSL compile error", MB_ICONERROR);
        DeleteShader(shader);
        return 0;
    }
    return shader;
}

static BOOL buildProgram(void)
{
    GLuint vertex = compileShader(VERTEX_SHADER, L"shaders\\model.vert");
    if (!vertex) return FALSE;
    GLuint fragment = compileShader(FRAGMENT_SHADER, L"shaders\\model.frag");
    if (!fragment) {
        DeleteShader(vertex);
        return FALSE;
    }
    program = CreateProgram();
    AttachShader(program, vertex);
    AttachShader(program, fragment);
    LinkProgram(program);
    DeleteShader(vertex);
    DeleteShader(fragment);

    GLint linked = 0;
    GetProgramiv(program, LINK_STATUS, &linked);
    if (!linked) {
        char log[2048] = {0};
        GetProgramInfoLog(program, sizeof log, NULL, log);
        MessageBoxA(NULL, log, "GLSL link error", MB_ICONERROR);
        return FALSE;
    }

    UseProgram(program);
    Uniform1i(GetUniformLocation(program, "shadowMap"), 0);
    viewPos = GetUniformLocation(program, "eye");
    lightState = GetUniformLocation(program, "lights");
    groundPass = GetUniformLocation(program, "ground");
    shadowTransform = GetUniformLocation(program, "lightMatrix");
    UseProgram(0);
    return TRUE;
}

BOOL initShader(void)
{
    if (!loadFunctions() || !buildProgram()) return FALSE;
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_SIZE, SHADOW_SIZE,
                 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, CLAMP_TO_EDGE);
    GenFramebuffers(1, &shadowBuffer);
    BindFramebuffer(FRAMEBUFFER, shadowBuffer);
    FramebufferTexture2D(FRAMEBUFFER, DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    BOOL complete = CheckFramebufferStatus(FRAMEBUFFER) == COMPLETE;
    BindFramebuffer(FRAMEBUFFER, 0);
    return complete;
}

void freeShader(void)
{
    if (shadowBuffer) DeleteFramebuffers(1, &shadowBuffer);
    glDeleteTextures(1, &depthMap);
    if (program) DeleteProgram(program);
}

// Light and geometry are fixed in world space. Rebuild only when the mesh changes.
void buildShadow(const Mesh *mesh)
{
    BindFramebuffer(FRAMEBUFFER, shadowBuffer);
    glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glClear(GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1.18, 1.18, -1.18, 1.18, -3, 3);
    glRotatef(48, 1, 0, 0);
    glRotatef(38, 0, 1, 0);
    GLfloat lightMatrix[16];
    glGetFloatv(GL_PROJECTION_MATRIX, lightMatrix);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.6f, 3.0f);
    drawMesh(mesh);
    glDisable(GL_POLYGON_OFFSET_FILL);
    BindFramebuffer(FRAMEBUFFER, 0);
    UseProgram(program);
    UniformMatrix4fv(shadowTransform, 1, GL_FALSE, lightMatrix);
    UseProgram(0);
}

void beginShader(const View *view, Vec3 eye, BOOL floor)
{
    UseProgram(program);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    Uniform3f(viewPos, eye.x, eye.y, eye.z);
    Uniform3f(lightState, (float)view->lights[0], (float)view->lights[1], (float)view->lights[2]);
    Uniform1i(groundPass, floor);
}

void endShader(void)
{
    UseProgram(0);
}
