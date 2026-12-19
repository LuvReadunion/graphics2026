#include "resources.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
#else
#include <unistd.h>
#endif

GLFunctions gpu;

void useDataDirectory(const char *exe)
{
#ifdef _WIN32
    (void)exe;
    wchar_t path[32768];
    DWORD len = GetModuleFileNameW(NULL, path, 32768);
    if (len == 0 || len >= 32768) return;
    wchar_t *slash = wcsrchr(path, L'\\');
    if (slash) {
        *slash = 0;
        SetCurrentDirectoryW(path);
    }
#else
    const char *slash = strrchr(exe, '/');
    if (!slash) return;
    size_t len = (size_t)(slash - exe) + 1;
    char *path = malloc(len + 1);
    if (!path) return;
    memcpy(path, exe, len);
    path[len] = 0;
    if (chdir(path) != 0) perror(path);
    free(path);
#endif
}

int loadGL(void)
{
#define LOAD(result, name, args) \
    gpu.name = (result (GL_CALL *) args)glfwGetProcAddress("gl" #name); \
    if (!gpu.name) { fprintf(stderr, "Missing gl%s\n", #name); return 0; }
    GL_FUNCTIONS(LOAD)
#undef LOAD
    return 1;
}

static GLuint compile(const char *path, GLenum type)
{
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return 0; }
    char source[16384];
    size_t size = fread(source, 1, sizeof(source) - 1, f);
    int ok = feof(f) && !ferror(f);
    fclose(f);
    if (!ok || !size) { fprintf(stderr, "Invalid shader size: %s\n", path); return 0; }
    source[size] = 0;
    const char *text = source;
    GLuint shader = gpu.CreateShader(type);
    gpu.ShaderSource(shader, 1, &text, NULL);
    gpu.CompileShader(shader);
    GLint status = 0;
    gpu.GetShaderiv(shader, 0x8B81 /* GL_COMPILE_STATUS */, &status);
    if (!status) {
        char log[2048] = {0};
        gpu.GetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "%s: %s\n", path, log);
        gpu.DeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint loadProgram(void)
{
    GLuint vertex = compile("shaders/sphere.vert", 0x8B31);
    GLuint fragment = compile("shaders/sphere.frag", 0x8B30);
    GLuint program = 0;
    if (vertex && fragment) {
        program = gpu.CreateProgram();
        gpu.AttachShader(program, vertex);
        gpu.AttachShader(program, fragment);
        gpu.LinkProgram(program);
        GLint status = 0;
        gpu.GetProgramiv(program, 0x8B82 /* GL_LINK_STATUS */, &status);
        if (!status) {
            char log[2048] = {0};
            gpu.GetProgramInfoLog(program, sizeof(log), NULL, log);
            fprintf(stderr, "Link: %s\n", log);
            gpu.DeleteProgram(program);
            program = 0;
        }
    }
    if (vertex) gpu.DeleteShader(vertex);
    if (fragment) gpu.DeleteShader(fragment);
    return program;
}

static uint32_t littleEndian(const unsigned char *bytes)
{
    return bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

/* The supplied BMPs are uncompressed 24-bit, stored bottom row first. */
GLuint loadBitmap(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return 0; }
    unsigned char header[54];
    unsigned char *pixels = NULL;
    GLuint texture = 0;
    if (fread(header, 1, sizeof(header), f) != sizeof(header) ||
        header[0] != 'B' || header[1] != 'M' || littleEndian(header + 14) < 40 ||
        littleEndian(header + 26) != 0x00180001 || littleEndian(header + 30) != 0) goto done;
    uint32_t w = littleEndian(header + 18), h = littleEndian(header + 22);
    if (!w || !h || w > 4096 || h > 4096) goto done;
    size_t size = ((3 * w + 3) & ~3u) * h;
    pixels = malloc(size);
    if (!pixels || fseek(f, (long)littleEndian(header + 10), SEEK_SET) ||
        fread(pixels, 1, size, f) != size) goto done;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F /* GL_CLAMP_TO_EDGE */);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, 0x80E0 /* GL_BGR */, GL_UNSIGNED_BYTE, pixels);
    if (glGetError() != GL_NO_ERROR) {
        glDeleteTextures(1, &texture);
        texture = 0;
    }
done:
    fclose(f);
    free(pixels);
    if (!texture) fprintf(stderr, "Cannot load %s\n", path);
    return texture;
}
