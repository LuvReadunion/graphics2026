#pragma once
#include "scene.hpp"
#include <GLFW/glfw3.h>
#include <stdexcept>
#include <string>

struct Program {
    GLuint id;
    Program(std::string vertex, std::string fragment);
    Program(const Program&) = delete;
    Program& operator=(const Program&) = delete;
    ~Program() { glDeleteProgram(id); }
    void use() const { glUseProgram(id); }
    GLint loc(const char* key) const { return glGetUniformLocation(id, key); }
    void set(const char* name, int v) const { glUniform1i(loc(name), v); }
    void set(const char* name, float v) const { glUniform1f(loc(name), v); }
    void set(const char* name, Vec3 v) const { glUniform3f(loc(name), v.x, v.y, v.z); }
    void set(const char* name, Vec4 v) const { glUniform4f(loc(name), v.x, v.y, v.z, v.w); }
    void set(const char* name, Mat4 m) const { glUniformMatrix4fv(loc(name), 1, GL_FALSE, reinterpret_cast<const float*>(&m)); }
};

struct Mesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei count = 0;
    void sphere(int slices, int stacks);
    void path(Orbit orbit);
    Mesh() = default;
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    ~Mesh();
};

// 两极每格只生成一个三角形。
struct Grid {
    int slices, stacks;
    int triangles() const { return 2 * slices * (stacks - 1); }
};
constexpr Grid fineGrid{96, 48};
constexpr Grid coarseGrid{16, 8};

struct Settings {
    int mode = 3;
    bool orbits = true, wireframe = false, shadows = true, coarse = false;
    Grid grid() const { return coarse ? coarseGrid : fineGrid; }
};

struct Graphics {
    Program body{"body.vert", "body.frag"}, orbit{"orbit.vert", "orbit.frag"};
    Program sky{"screen.vert", "sky.frag"};
    Mesh sphere, coarseSphere, paths[2];
    GLuint textures[7]{};
    Graphics();
    ~Graphics() { glDeleteTextures(7, textures); }
    void draw(const Scene&, const Camera&, const Settings&, double days);
};
