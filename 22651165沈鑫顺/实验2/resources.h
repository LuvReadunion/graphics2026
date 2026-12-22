#ifndef RESOURCES_H
#define RESOURCES_H
#define GL_SILENCE_DEPRECATION
#include <GLFW/glfw3.h>

#ifdef _WIN32
#define GL_CALL __stdcall
#else
#define GL_CALL
#endif

/* OpenGL 2.1 entry points are obtained from the current GLFW context. */
#define GL_FUNCTIONS(X) \
    X(GLuint, CreateShader, (GLenum)) \
    X(void, ShaderSource, (GLuint, GLsizei, const char **, const GLint *)) \
    X(void, CompileShader, (GLuint)) \
    X(void, GetShaderiv, (GLuint, GLenum, GLint *)) \
    X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei *, char *)) \
    X(void, DeleteShader, (GLuint)) \
    X(GLuint, CreateProgram, (void)) \
    X(void, AttachShader, (GLuint, GLuint)) \
    X(void, LinkProgram, (GLuint)) \
    X(void, GetProgramiv, (GLuint, GLenum, GLint *)) \
    X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei *, char *)) \
    X(void, DeleteProgram, (GLuint)) \
    X(void, UseProgram, (GLuint)) \
    X(GLint, GetUniformLocation, (GLuint, const char *)) \
    X(void, Uniform1i, (GLint, GLint)) \
    X(void, Uniform1f, (GLint, GLfloat)) \
    X(void, Uniform3f, (GLint, GLfloat, GLfloat, GLfloat)) \
    X(void, ActiveTexture, (GLenum))

typedef struct {
#define DECLARE(result, name, args) result (GL_CALL *name) args;
    GL_FUNCTIONS(DECLARE)
#undef DECLARE
} GLFunctions;
extern GLFunctions gpu;
int loadGL(void);
GLuint loadProgram(void);
GLuint loadBitmap(const char *path);
void useDataDirectory(const char *exe);
#endif
