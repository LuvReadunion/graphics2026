#define COBJMACROS
#include "solar.h"
#include <wincodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

enum {
    VERTEX_SHADER = 0x8B31, FRAGMENT_SHADER = 0x8B30,
    COMPILE_STATUS = 0x8B81, LINK_STATUS = 0x8B82,
    TEXTURE0 = 0x84C0, CLAMP_TO_EDGE = 0x812F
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
    X(void, Uniform1f, (GLint, GLfloat)) \
    X(void, Uniform3f, (GLint, GLfloat, GLfloat, GLfloat)) \
    X(void, ActiveTexture, (GLenum)) \
    X(void, GenerateMipmap, (GLenum))

#define DECLARE(ret, name, args) typedef ret (APIENTRY *name##Fn) args; static name##Fn name;
GL_FUNCTIONS(DECLARE)
#undef DECLARE

static GLuint program, maps[MAP_COUNT];
static GLint sunLocation, bodyLocation, lightLocation, textureLocation, cloudLocation;

static BOOL loadFunctions(void)
{
#define LOAD(ret, name, args) \
    name = (name##Fn)wglGetProcAddress("gl" #name); \
    if ((uintptr_t)name <= 3 || (uintptr_t)name == UINTPTR_MAX) return FALSE;
    GL_FUNCTIONS(LOAD)
#undef LOAD
    return TRUE;
}

static BOOL assetPath(wchar_t *path, size_t capacity, const wchar_t *relative)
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
    GLuint vertex = compileShader(VERTEX_SHADER, L"shaders\\sphere.vert");
    if (!vertex) return FALSE;
    GLuint fragment = compileShader(FRAGMENT_SHADER, L"shaders\\sphere.frag");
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
    Uniform1i(GetUniformLocation(program, "surfaceMap"), 0);
    Uniform1i(GetUniformLocation(program, "nightMap"), 1);
    Uniform1i(GetUniformLocation(program, "cloudMap"), 2);
    sunLocation = GetUniformLocation(program, "sunEye");
    bodyLocation = GetUniformLocation(program, "body");
    lightLocation = GetUniformLocation(program, "lighting");
    textureLocation = GetUniformLocation(program, "textured");
    cloudLocation = GetUniformLocation(program, "cloudOffset");
    UseProgram(0);
    return TRUE;
}

static BOOL uploadJpeg(IWICImagingFactory *factory, GLuint texture, const wchar_t *name)
{
    wchar_t path[1024];
    if (!assetPath(path, 1024, name)) return FALSE;
    IWICBitmapDecoder *decoder = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICFormatConverter *converter = NULL;
    BYTE *pixels = NULL;
    BOOL success = FALSE;
    UINT w = 0, h = 0;

    if (FAILED(IWICImagingFactory_CreateDecoderFromFilename(factory, path, NULL, GENERIC_READ,
                    WICDecodeMetadataCacheOnLoad, &decoder))) goto cleanup;
    if (FAILED(IWICBitmapDecoder_GetFrame(decoder, 0, &frame))) goto cleanup;
    if (FAILED(IWICBitmapFrameDecode_GetSize(frame, &w, &h)) ||
        !w || !h || w > 8192 || h > 8192) goto cleanup;
    if (FAILED(IWICImagingFactory_CreateFormatConverter(factory, &converter))) goto cleanup;
    if (FAILED(IWICFormatConverter_Initialize(converter, (IWICBitmapSource *)frame,
                    &GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, NULL, 0,
                    WICBitmapPaletteTypeCustom))) goto cleanup;
    pixels = malloc((size_t)w * h * 4);
    if (!pixels || FAILED(IWICFormatConverter_CopyPixels(converter, NULL, 4 * w,
                                                        4 * w * h, pixels))) goto cleanup;
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)w, (GLsizei)h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    GenerateMipmap(GL_TEXTURE_2D);
    success = glGetError() == GL_NO_ERROR;

cleanup:
    free(pixels);
    if (converter) IWICFormatConverter_Release(converter);
    if (frame) IWICBitmapFrameDecode_Release(frame);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    return success;
}

BOOL loadResources(void)
{
    if (!loadFunctions()) {
        MessageBoxW(NULL, L"需要支持 OpenGL 3.0 兼容功能的显卡驱动。", L"OpenGL 初始化失败", MB_ICONERROR);
        return FALSE;
    }
    if (!buildProgram()) return FALSE;

    IWICImagingFactory *factory = NULL;
    if (FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                                &IID_IWICImagingFactory, (void **)&factory))) {
        MessageBoxW(NULL, L"无法创建 Windows 图像解码器。", L"WIC", MB_ICONERROR);
        return FALSE;
    }
    const wchar_t *names[MAP_COUNT] = {
        L"textures\\sun.jpg", L"textures\\earth_daymap.jpg", L"textures\\moon.jpg",
        L"textures\\earth_nightmap.jpg", L"textures\\earth_clouds.jpg"
    };
    glGenTextures(MAP_COUNT, maps);
    BOOL loaded = TRUE;
    for (int i = 0; i < MAP_COUNT; ++i) {
        if (!uploadJpeg(factory, maps[i], names[i])) {
            MessageBoxW(NULL, names[i], L"纹理加载失败", MB_ICONERROR);
            loaded = FALSE;
            break;
        }
    }
    IWICImagingFactory_Release(factory);
    return loaded;
}

void freeResources(void)
{
    glDeleteTextures(MAP_COUNT, maps);
    if (program) DeleteProgram(program);
}

void beginBodies(Vec3 sun, const View *view)
{
    UseProgram(program);
    Uniform3f(sunLocation, sun.x, sun.y, sun.z);
    Uniform1i(lightLocation, view->lighting);
    Uniform1i(textureLocation, view->textured);
    Uniform1f(cloudLocation, (float)(view->time * 0.004));
    ActiveTexture(TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, maps[NIGHT_MAP]);
    ActiveTexture(TEXTURE0 + 2);
    glBindTexture(GL_TEXTURE_2D, maps[CLOUD_MAP]);
    ActiveTexture(TEXTURE0);
}

void bindBody(enum Body body)
{
    Uniform1i(bodyLocation, body);
    glBindTexture(GL_TEXTURE_2D, maps[body]);
}

void endBodies(void)
{
    UseProgram(0);
}
