
#pragma once

#include <glad/gl.h>
#include <string>

// 加载图片并创建 OpenGL 纹理
GLuint loadTexture(const std::string& path);
