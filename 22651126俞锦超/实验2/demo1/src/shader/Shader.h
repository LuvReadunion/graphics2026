#pragma once

#include <GL/glew.h>

#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

// 着色器程序封装：读取 GLSL 文件、编译链接、缓存 uniform 位置。
// 渲染管线替换规则：
//   * src/shader/vertex/main.vert 与 src/shader/fragment/main.frag 是“自定义槽位”；
//   * 某个文件不存在或内容为空白时，对应阶段自动使用 src/shader/base 下的默认实现；
//   * 两个槽位都为空时，整个程序即为 base 目录中的默认渲染管线。
class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    // 从两个 GLSL 文件创建程序；失败时通过 error 返回带行号的日志。
    bool loadFromFiles(const std::string& vertexPath,
                       const std::string& fragmentPath,
                       std::string& error);

    // 从内存中的 GLSL 字符串创建程序（UI 等内置着色器使用）。
    bool loadFromSource(const std::string& vertexSource,
                        const std::string& fragmentSource,
                        std::string& error);

    // 带默认着色器回退的加载：逐阶段判断 main 文件是否为空。
    static bool loadPipeline(const std::string& vertexMainPath,
                             const std::string& fragmentMainPath,
                             const std::string& vertexBasePath,
                             const std::string& fragmentBasePath,
                             Shader& out,
                             std::string& error);

    void use() const;

    GLint uniform(const char* name) const;

    void setBool(const char* name, bool value) const;
    void setInt(const char* name, int value) const;
    void setFloat(const char* name, float value) const;
    void setVec2(const char* name, const glm::vec2& value) const;
    void setVec3(const char* name, const glm::vec3& value) const;
    void setVec4(const char* name, const glm::vec4& value) const;
    void setMat3(const char* name, const glm::mat3& value) const;
    void setMat4(const char* name, const glm::mat4& value) const;

    bool valid() const { return mProgram != 0; }

private:
    void release();

    GLuint mProgram = 0;
    mutable std::unordered_map<std::string, GLint> mUniformCache;
};
