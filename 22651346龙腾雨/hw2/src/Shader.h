#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// 路径解析辅助函数：同时兼容从项目根目录或 build/Debug 子目录运行可执行文件
inline std::string resolveAssetPath(const std::string& relativePath)
{
    const std::vector<std::string> prefixes = {"", "./", "../", "../../", "../../../"};
    for (const auto& prefix : prefixes) {
        std::string candidate = prefix + relativePath;
        std::ifstream f(candidate, std::ios::binary);
        if (f.good()) {
            return candidate;
        }
    }
    return relativePath;
}

/**
 * GLSL 着色器程序封装类
 * 负责读取顶点/片段着色器源码、编译链接、输出详细编译日志及设置 Uniform 变量
 */
class Shader
{
public:
    GLuint id = 0;

    Shader() = default;

    Shader(const std::string& vertexPath, const std::string& fragmentPath)
    {
        load(vertexPath, fragmentPath);
    }

    ~Shader()
    {
        if (id != 0) {
            glDeleteProgram(id);
        }
    }

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept : id(other.id) { other.id = 0; }
    Shader& operator=(Shader&& other) noexcept
    {
        if (this != &other) {
            if (id != 0) glDeleteProgram(id);
            id = other.id;
            other.id = 0;
        }
        return *this;
    }

    bool load(const std::string& vertexPath, const std::string& fragmentPath)
    {
        std::string resolvedVert = resolveAssetPath(vertexPath);
        std::string resolvedFrag = resolveAssetPath(fragmentPath);

        std::string vertCode, fragCode;
        if (!readTextFile(resolvedVert, vertCode)) {
            std::cerr << "[Shader Error] 无法读取顶点着色器文件: " << resolvedVert << std::endl;
            return false;
        }
        if (!readTextFile(resolvedFrag, fragCode)) {
            std::cerr << "[Shader Error] 无法读取片段着色器文件: " << resolvedFrag << std::endl;
            return false;
        }

        GLuint vertShader = compileStage(GL_VERTEX_SHADER, vertCode.c_str(), resolvedVert);
        GLuint fragShader = compileStage(GL_FRAGMENT_SHADER, fragCode.c_str(), resolvedFrag);
        if (vertShader == 0 || fragShader == 0) {
            if (vertShader) glDeleteShader(vertShader);
            if (fragShader) glDeleteShader(fragShader);
            return false;
        }

        if (id != 0) glDeleteProgram(id);
        id = glCreateProgram();
        glAttachShader(id, vertShader);
        glAttachShader(id, fragShader);
        glLinkProgram(id);

        GLint success = 0;
        glGetProgramiv(id, GL_LINK_STATUS, &success);
        if (!success) {
            GLchar infoLog[1024];
            glGetProgramInfoLog(id, sizeof(infoLog), nullptr, infoLog);
            std::cerr << "[Shader Error] 着色器程序链接失败 (" << resolvedVert << " + " << resolvedFrag << "):\n"
                      << infoLog << std::endl;
            glDeleteProgram(id);
            id = 0;
        }

        glDeleteShader(vertShader);
        glDeleteShader(fragShader);
        return id != 0;
    }

    void use() const { glUseProgram(id); }

    void setInt(const std::string& name, int value) const
    {
        glUniform1i(glGetUniformLocation(id, name.c_str()), value);
    }

    void setFloat(const std::string& name, float value) const
    {
        glUniform1f(glGetUniformLocation(id, name.c_str()), value);
    }

    void setVec3(const std::string& name, const glm::vec3& v) const
    {
        glUniform3fv(glGetUniformLocation(id, name.c_str()), 1, glm::value_ptr(v));
    }

    void setMat3(const std::string& name, const glm::mat3& m) const
    {
        glUniformMatrix3fv(glGetUniformLocation(id, name.c_str()), 1, GL_FALSE, glm::value_ptr(m));
    }

    void setMat4(const std::string& name, const glm::mat4& m) const
    {
        glUniformMatrix4fv(glGetUniformLocation(id, name.c_str()), 1, GL_FALSE, glm::value_ptr(m));
    }

private:
    static bool readTextFile(const std::string& path, std::string& outText)
    {
        std::ifstream file(path);
        if (!file.is_open()) return false;
        std::stringstream ss;
        ss << file.rdbuf();
        outText = ss.str();
        return true;
    }

    static GLuint compileStage(GLenum type, const char* source, const std::string& label)
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            GLchar infoLog[1024];
            glGetShaderInfoLog(shader, sizeof(infoLog), nullptr, infoLog);
            std::cerr << "[Shader Error] 编译失败 [" << label << "]:\n" << infoLog << std::endl;
            glDeleteShader(shader);
            return 0;
        }
        return shader;
    }
};
