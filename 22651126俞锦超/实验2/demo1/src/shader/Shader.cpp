#include "shader/Shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

namespace {

// 读取整个文件；文件不存在返回 false。
bool readFile(const std::string& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    std::ostringstream stream;
    stream << file.rdbuf();
    out = stream.str();
    return true;
}

// 只有空白字符或没有内容，视为“空着色器槽位”。
bool isBlank(const std::string& text) {
    for (unsigned char c : text) {
        if (!std::isspace(c)) {
            return false;
        }
    }
    return true;
}

GLuint compileStage(GLenum type, const std::string& source, const std::string& path,
                    std::string& error) {
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<size_t>(length > 0 ? length : 1));
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        error = "着色器编译失败: " + path + "\n" + std::string(log.data());
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint linkProgram(GLuint vertexShader, GLuint fragmentShader, std::string& error) {
    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<size_t>(length > 0 ? length : 1));
        glGetProgramInfoLog(program, length, nullptr, log.data());
        error = "着色器链接失败:\n" + std::string(log.data());
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

}  // namespace

Shader::~Shader() {
    release();
}

Shader::Shader(Shader&& other) noexcept
    : mProgram(other.mProgram), mUniformCache(std::move(other.mUniformCache)) {
    other.mProgram = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        release();
        mProgram = other.mProgram;
        mUniformCache = std::move(other.mUniformCache);
        other.mProgram = 0;
    }
    return *this;
}

void Shader::release() {
    if (mProgram != 0) {
        glDeleteProgram(mProgram);
        mProgram = 0;
    }
    mUniformCache.clear();
}

bool Shader::loadFromFiles(const std::string& vertexPath,
                           const std::string& fragmentPath,
                           std::string& error) {
    std::string vertexSource;
    std::string fragmentSource;
    if (!readFile(vertexPath, vertexSource)) {
        error = "无法打开顶点着色器: " + vertexPath;
        return false;
    }
    if (!readFile(fragmentPath, fragmentSource)) {
        error = "无法打开片段着色器: " + fragmentPath;
        return false;
    }

    GLuint vertexShader = compileStage(GL_VERTEX_SHADER, vertexSource, vertexPath, error);
    if (vertexShader == 0) {
        return false;
    }
    GLuint fragmentShader = compileStage(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath, error);
    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return false;
    }

    GLuint program = linkProgram(vertexShader, fragmentShader, error);
    if (program == 0) {
        return false;
    }

    release();
    mProgram = program;
    return true;
}

bool Shader::loadFromSource(const std::string& vertexSource,
                            const std::string& fragmentSource,
                            std::string& error) {
    GLuint vertexShader = compileStage(GL_VERTEX_SHADER, vertexSource, "<inline vertex>", error);
    if (vertexShader == 0) {
        return false;
    }
    GLuint fragmentShader = compileStage(GL_FRAGMENT_SHADER, fragmentSource, "<inline fragment>", error);
    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return false;
    }

    GLuint program = linkProgram(vertexShader, fragmentShader, error);
    if (program == 0) {
        return false;
    }

    release();
    mProgram = program;
    return true;
}

bool Shader::loadPipeline(const std::string& vertexMainPath,
                          const std::string& fragmentMainPath,
                          const std::string& vertexBasePath,
                          const std::string& fragmentBasePath,
                          Shader& out,
                          std::string& error) {
    // 逐阶段决定使用自定义版本还是默认版本，互不影响。
    std::string vertexPath = vertexBasePath;
    std::string fragmentPath = fragmentBasePath;

    std::string mainSource;
    if (readFile(vertexMainPath, mainSource) && !isBlank(mainSource)) {
        vertexPath = vertexMainPath;
        std::printf("[shader] 顶点阶段使用自定义: %s\n", vertexMainPath.c_str());
    } else {
        std::printf("[shader] 顶点阶段使用默认: %s\n", vertexBasePath.c_str());
    }

    mainSource.clear();
    if (readFile(fragmentMainPath, mainSource) && !isBlank(mainSource)) {
        fragmentPath = fragmentMainPath;
        std::printf("[shader] 片段阶段使用自定义: %s\n", fragmentMainPath.c_str());
    } else {
        std::printf("[shader] 片段阶段使用默认: %s\n", fragmentBasePath.c_str());
    }

    return out.loadFromFiles(vertexPath, fragmentPath, error);
}

void Shader::use() const {
    glUseProgram(mProgram);
}

GLint Shader::uniform(const char* name) const {
    auto it = mUniformCache.find(name);
    if (it != mUniformCache.end()) {
        return it->second;
    }
    GLint location = glGetUniformLocation(mProgram, name);
    mUniformCache.emplace(name, location);
    return location;
}

void Shader::setBool(const char* name, bool value) const {
    glUniform1i(uniform(name), value ? 1 : 0);
}

void Shader::setInt(const char* name, int value) const {
    glUniform1i(uniform(name), value);
}

void Shader::setFloat(const char* name, float value) const {
    glUniform1f(uniform(name), value);
}

void Shader::setVec2(const char* name, const glm::vec2& value) const {
    glUniform2fv(uniform(name), 1, glm::value_ptr(value));
}

void Shader::setVec3(const char* name, const glm::vec3& value) const {
    glUniform3fv(uniform(name), 1, glm::value_ptr(value));
}

void Shader::setVec4(const char* name, const glm::vec4& value) const {
    glUniform4fv(uniform(name), 1, glm::value_ptr(value));
}

void Shader::setMat3(const char* name, const glm::mat3& value) const {
    glUniformMatrix3fv(uniform(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setMat4(const char* name, const glm::mat4& value) const {
    glUniformMatrix4fv(uniform(name), 1, GL_FALSE, glm::value_ptr(value));
}
