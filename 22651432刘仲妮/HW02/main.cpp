#define GL_SILENCE_DEPRECATION
#define NOMINMAX
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct Ball {
    const char *name, *file;
    float x, y, z, r;
    GLuint tex = 0;
};

// 从 z 轴正方向往里看。把太阳往前放一点，能看清地球的亮面。
Ball ball[3] = {
    {"太阳", "sun.bmp",   -2.10f,  0.10f,  3.50f, 1.46f},
    {"地球", "earth.bmp",  0.85f, -0.12f, -0.35f, 0.87f},
    {"月亮", "moon.bmp",   2.95f,  0.42f,  0.35f, 0.43f}
};

const int rows = 64, cols = 128;
const char *title = "太阳、地球和月亮 | 单击球体查看名称";
int selected = -1;
GLuint program, vao, vbo, stars, names;
filesystem::path assets;

struct Vertex {
    float x, y, z;
    float u, v;
};

Vertex spherePoint(int i, int j) {
    const float pi = 3.1415926f;
    float u = float(j) / cols;
    float v = float(i) / rows;
    float a = (u - 0.5f) * 2 * pi;  // 经度
    float b = (0.5f - v) * pi;      // 图片从上往下读，第一行是北极
    return {cos(b) * sin(a), sin(b), cos(b) * cos(a), u, v};
}

void makeVertices() {
    // 前四个点留给背景和名字，它们都是矩形。
    vector<Vertex> points = {
        {-1,  1, 0, 0, 0}, {-1, -1, 0, 0, 1},
        { 1,  1, 0, 1, 0}, { 1, -1, 0, 1, 1}
    };

    // 在上下两条纬线之间交替取点，连成一条三角形带。
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j <= cols; j++) {
            points.push_back(spherePoint(i, j));
            points.push_back(spherePoint(i + 1, j));
        }
    }

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(Vertex), points.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
}

// BMP 里的整数低字节在前。
int read16(const unsigned char *p) {
    return p[0] + 256 * p[1];
}

uint32_t read32(const unsigned char *p) {
    return read16(p) + (uint32_t(read16(p + 2)) << 16);
}

GLuint loadBMP(const char *file) {
    ifstream in(assets / file, ios::binary);
    if (!in) throw runtime_error(string("找不到贴图 ") + file);

    unsigned char head[54];
    if (!in.read((char*)head, sizeof(head)) || head[0] != 'B' || head[1] != 'M')
        throw runtime_error(string("BMP 文件头有误 ") + file);

    uint32_t offset = read32(head + 10);  // 像素数据的起始位置
    int w = int32_t(read32(head + 18));
    int h = int32_t(read32(head + 22));
    int planes = read16(head + 26);
    int bits = read16(head + 28);
    uint32_t compression = read32(head + 30);
    if (read32(head + 14) != 40 || offset < 54 || planes != 1 ||
        compression != 0 || (bits != 24 && bits != 32))
        throw runtime_error(string("需要未压缩的 24 位或 32 位 BMP ") + file);

    int limit;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
    if (w <= 0 || w > limit || h == 0 || h < -limit || h > limit)
        throw runtime_error(string("贴图尺寸有误 ") + file);

    // BMP 每行补齐到 4 字节。高度为正时，文件里最先存的是最下面一行。
    int stride = (w * (bits / 8) + 3) / 4 * 4;
    int height = abs(h);
    size_t size = size_t(stride) * height;
    if (filesystem::file_size(assets / file) < offset + size)
        throw runtime_error(string("贴图数据不完整 ") + file);
    vector<unsigned char> data(size);
    in.seekg(offset);
    for (int i = 0; i < height; i++) {
        int y = h > 0 ? height - 1 - i : i;
        if (!in.read((char*)data.data() + size_t(y) * stride, stride))
            throw runtime_error(string("读取贴图失败 ") + file);
    }

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    // BMP 先存蓝色，再存绿色和红色。名字贴图还多一个透明度分量。
    GLenum format = bits == 24 ? GL_BGR : GL_BGRA;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, height, 0, format, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return tex;
}

GLuint loadShader(GLenum type, const char *file) {
    ifstream in(assets / file);
    if (!in) throw runtime_error(string("找不到 ") + file);
    stringstream buffer;
    buffer << in.rdbuf();
    string code = buffer.str();
    const char *src = code.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    int ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        throw runtime_error(string(file) + "\n" + log);
    }
    return shader;
}

void initShader() {
    GLuint vs = loadShader(GL_VERTEX_SHADER, "sphere.vert");
    GLuint fs = loadShader(GL_FRAGMENT_SHADER, "sphere.frag");
    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    int ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        throw runtime_error(log);
    }
    glUseProgram(program);
}

GLint loc(const char *name) {
    return glGetUniformLocation(program, name);
}

// id 为 0、1、2 时画球，3 画背景，4 画名字。
void draw(int id, GLuint tex, float x, float y, float z, float rx, float ry) {
    glUniform1i(loc("id"), id);
    glUniform3f(loc("center"), x, y, z);
    glUniform3f(loc("scale"), rx, ry, rx);
    glBindTexture(GL_TEXTURE_2D, tex);
    if (id < 3) {
        int count = 2 * (cols + 1);
        for (int i = 0; i < rows; i++)
            glDrawArrays(GL_TRIANGLE_STRIP, 4 + i * count, count);
    } else {
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
}

// 每个像素对应多长。窗口里至少能放下宽 8、高 4 的区域。
float unit(int w, int h) {
    return max(8.0f / w, 4.0f / h);
}

void display(int w, int h) {
    glViewport(0, 0, w, h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    float halfW = w * unit(w, h) / 2;
    float halfH = h * unit(w, h) / 2;
    glUniform2f(loc("halfView"), halfW, halfH);
    Ball &sun = ball[0];
    glUniform4f(loc("sun"), sun.x, sun.y, sun.z, sun.r);
    glUniform1i(loc("selected"), selected);

    draw(3, stars, 0, 0, -9, halfW, halfH);
    for (int i = 0; i < 3; i++) {
        Ball &b = ball[i];
        draw(i, b.tex, b.x, b.y, b.z, b.r, b.r);
    }
    if (selected >= 0) {
        Ball &b = ball[selected];
        draw(4, names, b.x, b.y - b.r - 0.26f, 9, 0.48f, 0.18f);
    }
}

void mouse(GLFWwindow *window, int button, int action, int) {
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    double mx, my;
    int w, h;
    glfwGetCursorPos(window, &mx, &my);
    glfwGetWindowSize(window, &w, &h);
    if (w <= 0 || h <= 0) return;

    // 鼠标的原点在左上角，画图的原点在中心，y 轴方向相反。
    float x = (mx - w / 2.0) * unit(w, h);
    float y = (h / 2.0 - my) * unit(w, h);
    selected = -1;
    // 正交投影下每个球显示为一个圆，比较距离的平方就够了。
    for (int i = 0; i < 3; i++) {
        Ball &b = ball[i];
        float dx = x - b.x, dy = y - b.y;
        if (dx * dx + dy * dy <= b.r * b.r) {
            selected = i;
            break;
        }
    }
    glfwSetWindowTitle(window, selected < 0 ? title : ball[selected].name);
}

int main(int, char *argv[]) {
    glfwSetErrorCallback([](int, const char *msg) { cerr << msg << endl; });
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow *window = glfwCreateWindow(1080, 570, title, nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        cerr << "GLEW 初始化失败" << endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    int result = 0;
    try {
        assets = filesystem::absolute(argv[0]).parent_path() / "assets";
        initShader();
        makeVertices();
        glActiveTexture(GL_TEXTURE0);
        glUniform1i(loc("imageMap"), 0);
        for (Ball &b : ball) b.tex = loadBMP(b.file);
        stars = loadBMP("stars.bmp");
        names = loadBMP("names.bmp");
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glfwSetMouseButtonCallback(window, mouse);

        while (!glfwWindowShouldClose(window)) {
            int w, h;
            glfwGetFramebufferSize(window, &w, &h);
            if (w > 0 && h > 0) {
                display(w, h);
                glfwSwapBuffers(window);
            }
            glfwWaitEvents();  // 静态场景，有点击或调整窗口时再重画
        }
    } catch (const exception &e) {
        cerr << e.what() << endl;
        result = 1;
    }
    for (Ball &b : ball) glDeleteTextures(1, &b.tex);
    glDeleteTextures(1, &stars);
    glDeleteTextures(1, &names);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
