#include "graphics.hpp"
#include <ImageIO/ImageIO.h>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

static const std::filesystem::path resources = RESOURCE_DIR;

static GLuint compile(std::string filename, GLenum stage) {
    std::ifstream file(resources / "shaders" / filename);
    if (!file) throw std::runtime_error("无法读取 " + filename);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();
    const char* text = source.c_str();
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(filename + "\n" + log);
    }
    return shader;
}

Program::Program(std::string vertex, std::string fragment) {
    GLuint vs = compile(vertex, GL_VERTEX_SHADER);
    GLuint fs;
    try { fs = compile(fragment, GL_FRAGMENT_SHADER); }
    catch (...) { glDeleteShader(vs); throw; }
    id = glCreateProgram();
    glAttachShader(id, vs);
    glAttachShader(id, fs);
    glLinkProgram(id);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(id, sizeof(log), nullptr, log);
        glDeleteProgram(id);
        throw std::runtime_error(fragment + "\n" + log);
    }
}

struct Vertex { float x, y, z, u, v; };

void Mesh::sphere(int slices, int stacks) {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    // 经纬度网格。接缝处复制一个顶点，使 u=0 和 u=1 分别属于左右边界。
    for (int j = 0; j <= stacks; ++j) {
        float v = float(j) / stacks;
        float latitude = (0.5f - v) * pi;
        float r = std::cos(latitude);
        for (int i = 0; i <= slices; ++i) {
            float u = float(i) / slices;
            float longitude = (u - 0.5f) * turn;
            vertices.push_back({r * std::sin(longitude), std::sin(latitude),
                                r * std::cos(longitude), u, v});
        }
    }
    // 用索引把每格拆成两个逆时针三角形，跳过南北极退化的三角形。
    for (int j = 0; j < stacks; ++j) {
        for (int i = 0; i < slices; ++i) {
            unsigned a = j * (slices + 1) + i, b = a + slices + 1;
            if (j > 0)          indices.insert(indices.end(), {a, b, a+1});
            if (j < stacks - 1) indices.insert(indices.end(), {a+1, b, b+1});
        }
    }
    // 一次上传，三个天体反复使用同一张网格。
    count = GLsizei(indices.size());
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size()*sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, u)));
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size()*sizeof(unsigned), indices.data(), GL_STATIC_DRAW);
}

void Mesh::path(Orbit orbit) {
    count = 360;
    std::vector<Vec3> points;
    for (int i = 0; i < count; ++i) points.push_back(orbit.point(turn * i / count));
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, points.size()*sizeof(Vec3), points.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), nullptr);
}

Mesh::~Mesh() {
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
}

// macOS 的 ImageIO 把 JPEG / TIFF 解码为同一种 RGBA 数组。
static void loadImage(GLuint texture, std::string name) {
    std::string path = (resources / "textures" / name).string();
    auto url = CFURLCreateFromFileSystemRepresentation(nullptr, (const UInt8*)path.data(), path.size(), false);
    if (!url) throw std::runtime_error("无效的图片路径 " + path);
    auto source = CGImageSourceCreateWithURL(url, nullptr);
    CFRelease(url);
    CGImageRef image = source ? CGImageSourceCreateImageAtIndex(source, 0, nullptr) : nullptr;
    if (source) CFRelease(source);
    if (!image) throw std::runtime_error("无法读取贴图 " + path);
    int w = int(CGImageGetWidth(image)), h = int(CGImageGetHeight(image));
    std::vector<unsigned char> pixels(w*h*4);
    auto rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto ctx = CGBitmapContextCreate(pixels.data(), w, h, 8, 4*w, rgb, kCGImageAlphaPremultipliedLast);
    if (!ctx) {
        CGColorSpaceRelease(rgb);
        CGImageRelease(image);
        throw std::runtime_error("图片解码失败 " + path);
    }
    CGContextDrawImage(ctx, CGRectMake(0, 0, w, h), image);
    CGContextRelease(ctx);
    CGColorSpaceRelease(rgb);
    CGImageRelease(image);

    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
}

Graphics::Graphics() {
    sphere.sphere(fineGrid.slices, fineGrid.stacks);
    coarseSphere.sphere(coarseGrid.slices, coarseGrid.stacks);
    paths[0].path(year);
    paths[1].path(month);
    const char* files[] = {"sun.jpg", "earth_daymap.jpg", "moon.jpg", "earth_nightmap.jpg",
                           "earth_clouds.jpg", "earth_specular_map.tif", "stars_milky_way.jpg"};
    glGenTextures(7, textures);
    for (int i = 0; i < 7; ++i) loadImage(textures[i], files[i]);
    body.use();
    body.set("surfaceMap", 0);
    body.set("nightMap", 1);
    body.set("cloudMap", 2);
    body.set("waterMap", 3);
}

void Graphics::draw(const Scene& s, const Camera& cam, const Settings& opt, double days) {
    Mat4 vp = cam.viewProjection();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 背景不写入深度。星空和光晕只需要一个全屏三角形。
    glDisable(GL_DEPTH_TEST);
    glBindVertexArray(sphere.vao);
    sky.use();
    sky.set("rightDir", cam.rightDir);
    sky.set("upDir", cam.upDir);
    sky.set("towardEye", cam.towardEye);
    glUniform2f(sky.loc("extent"), cam.right, cam.top);
    auto disc = [&](Body b) -> Vec3 {
        Vec3 p = b.center - cam.target;
        return {simd_dot(p, cam.rightDir), simd_dot(p, cam.upDir), b.radius};
    };
    sky.set("sun", disc(s[Sun]));
    sky.set("earth", disc(s[Earth]));
    sky.set("effects", int(opt.mode == 3 && !opt.wireframe && !opt.coarse));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures[6]);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // 轨道是辅助线，放在背景之后、球体之前绘制，避免遮住球面细节。
    if (opt.orbits) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        orbit.use();
        orbit.set("viewProjection", vp);
        for (int i = 0; i < 2; ++i) {
            glBindVertexArray(paths[i].vao);
            orbit.set("center", s[i].center);
            orbit.set("tint", i == 0 ? Vec4{0.52f,0.75f,1,0.45f} : Vec4{0.88f,0.9f,1,0.52f});
            glDrawArrays(GL_LINE_LOOP, 0, paths[i].count);
        }
        glDisable(GL_BLEND);
    }

    // 不透明球体。每次只换模型矩阵、主纹理和遮挡物。
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    const Mesh& mesh = opt.coarse ? coarseSphere : sphere;
    glBindVertexArray(mesh.vao);
    body.use();
    body.set("viewProjection", vp);
    body.set("towardEye", cam.towardEye);
    body.set("sunCenter", s[Sun].center);
    body.set("sunRadius", s[Sun].radius);
    body.set("mode", opt.mode);
    body.set("shadows", int(opt.shadows));
    body.set("cloudOffset", float(std::remainder(-days * 0.006, 1.0)));
    for (int unit = 1; unit <= 3; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, textures[unit+2]);
    }
    glActiveTexture(GL_TEXTURE0);
    if (opt.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    for (int i = 0; i < 3; ++i) {
        body.set("model", modelMatrix(s[i]));
        body.set("body", i);
        Body other = s[i == Moon ? Earth : Moon];
        body.set("blockerCenter", other.center);
        body.set("blockerRadius", other.radius);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glDrawElements(GL_TRIANGLES, mesh.count, GL_UNSIGNED_INT, nullptr);
    }
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_CULL_FACE);
}
