#pragma once
#include <GLFW/glfw3.h>
#if defined(__APPLE__)
#include <OpenGL/glext.h>
#else
#include <GL/glext.h>
#endif
#include <stdexcept>
#include <string>

// 只加载本项目使用的现代 OpenGL 入口；不依赖固定管线。
#define SOLAR_GL_FUNCTIONS(X) \
 X(PFNGLGENVERTEXARRAYSPROC,GenVertexArrays) \
 X(PFNGLBINDVERTEXARRAYPROC,BindVertexArray) \
 X(PFNGLDELETEVERTEXARRAYSPROC,DeleteVertexArrays) \
 X(PFNGLGENBUFFERSPROC,GenBuffers) \
 X(PFNGLBINDBUFFERPROC,BindBuffer) \
 X(PFNGLBUFFERDATAPROC,BufferData) \
 X(PFNGLDELETEBUFFERSPROC,DeleteBuffers) \
 X(PFNGLENABLEVERTEXATTRIBARRAYPROC,EnableVertexAttribArray) \
 X(PFNGLVERTEXATTRIBPOINTERPROC,VertexAttribPointer) \
 X(PFNGLCREATESHADERPROC,CreateShader) \
 X(PFNGLSHADERSOURCEPROC,ShaderSource) \
 X(PFNGLCOMPILESHADERPROC,CompileShader) \
 X(PFNGLGETSHADERIVPROC,GetShaderiv) \
 X(PFNGLGETSHADERINFOLOGPROC,GetShaderInfoLog) \
 X(PFNGLDELETESHADERPROC,DeleteShader) \
 X(PFNGLCREATEPROGRAMPROC,CreateProgram) \
 X(PFNGLATTACHSHADERPROC,AttachShader) \
 X(PFNGLLINKPROGRAMPROC,LinkProgram) \
 X(PFNGLGETPROGRAMIVPROC,GetProgramiv) \
 X(PFNGLGETPROGRAMINFOLOGPROC,GetProgramInfoLog) \
 X(PFNGLUSEPROGRAMPROC,UseProgram) \
 X(PFNGLDELETEPROGRAMPROC,DeleteProgram) \
 X(PFNGLGETUNIFORMLOCATIONPROC,GetUniformLocation) \
 X(PFNGLUNIFORMMATRIX4FVPROC,UniformMatrix4fv) \
 X(PFNGLUNIFORM1IPROC,Uniform1i) \
 X(PFNGLUNIFORM1FPROC,Uniform1f) \
 X(PFNGLUNIFORM2FPROC,Uniform2f) \
 X(PFNGLUNIFORM3FPROC,Uniform3f) \
 X(PFNGLUNIFORM4FPROC,Uniform4f) \
 X(PFNGLACTIVETEXTUREPROC,ActiveTexture) \
 X(PFNGLGENERATEMIPMAPPROC,GenerateMipmap)
namespace glapi {
#define DECLARE_GL(type,name) inline type name=nullptr;
SOLAR_GL_FUNCTIONS(DECLARE_GL)
#undef DECLARE_GL
inline void load(){
#define LOAD_GL(type,name) name=reinterpret_cast<type>(glfwGetProcAddress("gl" #name)); if(!name)throw std::runtime_error("Missing OpenGL function: gl" #name);
SOLAR_GL_FUNCTIONS(LOAD_GL)
#undef LOAD_GL
}
}
#undef SOLAR_GL_FUNCTIONS
