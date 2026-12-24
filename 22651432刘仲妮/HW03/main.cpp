#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include "model.h"
#include "camera.h"

using namespace std;
using glm::vec3;
using glm::vec2;

const string dir = DATA_DIR;
const string examples[] = {"harbor.obj", "boat.3ds", "shell.stl"};
int example = 0;
string modelName;
GLuint vao, vbo, program;
int vertexCount = 0;
bool lights[3] = {true, true, true};
bool wireframe = false;

Camera orbit, walk;
bool roaming = false;
const float fov = glm::radians(36.0f);
vec2 pan(0), startPan(0);
float distanceToModel = 3.5f, startDistance = 3.5f;
double lastX, lastY;

GLuint loadShader(GLenum type, const string& file)
{
    ifstream input(file);
    if (!input) throw runtime_error("打不开着色器 " + file);
    stringstream buffer;
    buffer << input.rdbuf();
    string source = buffer.str();
    const char* code = source.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);

    int ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        throw runtime_error(file + "\n" + log);
    }
    return shader;
}

void initGL()
{
    GLuint vs = loadShader(GL_VERTEX_SHADER, dir + "/shaders/model.vert");
    GLuint fs = loadShader(GL_FRAGMENT_SHADER, dir + "/shaders/model.frag");
    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    int ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        throw runtime_error(log);
    }
    glUseProgram(program);

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    size_t offset[] = {offsetof(Vertex, pos), offsetof(Vertex, normal),
                       offsetof(Vertex, color), offsetof(Vertex, emission)};
    for (int i = 0; i < 4; i++) {
        glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offset[i]);
        glEnableVertexAttribArray(i);
    }
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.80f, 0.87f, 0.91f, 1);
}

void updateTitle(GLFWwindow* window)
{
    string title = modelName + "   |   " + to_string(vertexCount / 3) + " 个三角形";
    title += roaming ? "   |   漫游 WASD / QE" : "   |   模型观察";
    title += "   |   Tab 切换   R 复位   M 换模型   |   光源";
    for (int i = 0; i < 3; i++)
        title += "  " + to_string(i + 1) + (lights[i] ? "开" : "关");
    glfwSetWindowTitle(window, title.c_str());
}

// 初始取景时，给模型上下左右留一点空隙。越靠近相机的顶点看起来越大。
void fitModel(const vector<Vertex>& vertices, float aspect)
{
    Camera cam;
    glm::mat4 view = cam.view();
    vec2 slope = 0.84f * tan(fov / 2) * vec2(aspect, 1);
    vec2 low(1e6f), high(-1e6f);
    for (const Vertex& v : vertices) {
        glm::vec4 p = view * glm::vec4(v.pos, 1);
        low = glm::min(low, vec2(p) - p.z * slope);
        high = glm::max(high, vec2(p) + p.z * slope);
    }
    startPan = (low + high) * 0.5f;
    vec2 d = (high - low) / (2.0f * slope);
    startDistance = max(2.9f, max(d.x, d.y));
}

vec3 orbitPosition()
{
    vec3 up = glm::cross(orbit.right(), orbit.front());
    return pan.x * orbit.right() + pan.y * up - distanceToModel * orbit.front();
}

void resetCamera()
{
    orbit = Camera();
    pan = startPan;
    distanceToModel = startDistance;
    roaming = false;
}

void openModel(GLFWwindow* window, const string& path)
{
    vector<Vertex> vertices;
    if (!readModel(path, vertices)) {
        glfwSetWindowTitle(window, "读取失败，请拖入有效的 OBJ、3DS 或 STL 文件");
        return;
    }
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    vertexCount = (int)vertices.size();
    modelName = filesystem::u8path(path).filename().u8string();
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    fitModel(vertices, width > 0 && height > 0 ? float(width) / height : 1.0f);
    resetCamera();
    updateTitle(window);
    cout << modelName << "  三角形数 " << vertexCount / 3 << endl;
}

void onKey(GLFWwindow* w, int key, int, int action, int)
{
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, true);
    if (key == GLFW_KEY_R) resetCamera();
    if (key == GLFW_KEY_TAB) {
        // 从当前观察位置开始漫游，切回时保留原来的观察角度。
        if (!roaming) {
            walk = orbit;
            walk.pos = orbitPosition();
        }
        roaming = !roaming;
    }
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_3) {
        int i = key - GLFW_KEY_1;
        lights[i] = !lights[i];
    }
    if (key == GLFW_KEY_F) wireframe = !wireframe;
    if (key == GLFW_KEY_M) {
        example = (example + 1) % 3;
        openModel(w, dir + "/models/" + examples[example]);
        return;
    }
    updateTitle(w);
}

void onMouse(GLFWwindow* w, double x, double y)
{
    float dx = float(x - lastX), dy = float(y - lastY);
    lastX = x;
    lastY = y;
    Camera& cam = roaming ? walk : orbit;
    bool left = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    bool right = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    bool shift = glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) || glfwGetKey(w, GLFW_KEY_RIGHT_SHIFT);
    if (!roaming && (right || (left && shift))) {
        int width, height;
        glfwGetWindowSize(w, &width, &height);
        // 鼠标移动一个像素对应的世界坐标长度，随观察距离变化。
        float step = 2 * distanceToModel * tan(fov / 2) / max(height, 1);
        pan += vec2(-dx, dy) * step;
    } else if (left) {
        cam.turn(dx, dy);
    }
}

void onScroll(GLFWwindow*, double, double y)
{
    if (!roaming)
        distanceToModel = glm::clamp(distanceToModel * pow(0.90f, float(y)), 0.05f, 20.0f);
}

void moveCamera(GLFWwindow* w, float dt)
{
    float step = dt * (glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) ? 1.8f : 0.60f);
    if (glfwGetKey(w, GLFW_KEY_W)) walk.pos += step * walk.front();
    if (glfwGetKey(w, GLFW_KEY_S)) walk.pos -= step * walk.front();
    if (glfwGetKey(w, GLFW_KEY_A)) walk.pos -= step * walk.right();
    if (glfwGetKey(w, GLFW_KEY_D)) walk.pos += step * walk.right();
    if (glfwGetKey(w, GLFW_KEY_Q)) walk.pos.y -= step;
    if (glfwGetKey(w, GLFW_KEY_E)) walk.pos.y += step;
}

void draw(int width, int height)
{
    if (width <= 0 || height <= 0) return;
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);

    // 观察模式下固定目标点，漫游模式下独立移动相机。
    orbit.pos = orbitPosition();
    const Camera& cam = roaming ? walk : orbit;
    float aspect = float(width) / height;
    glm::mat4 projection = glm::perspective(fov, aspect, 0.005f, 100.0f);
    glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, glm::value_ptr(cam.view()));
    glUniform3fv(glGetUniformLocation(program, "eye"), 1, glm::value_ptr(cam.pos));
    glUniform3i(glGetUniformLocation(program, "lights"), lights[0], lights[1], lights[2]);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
}

int main(int argc, char** argv)
{
    glfwSetErrorCallback([](int, const char* msg) { cerr << msg << endl; });
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow* w = glfwCreateWindow(1080, 800, "三维模型查看器", nullptr, nullptr);
    if (!w) {
        cerr << "无法创建 OpenGL 3.3 窗口" << endl;
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(w);
    glfwSwapInterval(1);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        cerr << "GLEW 初始化失败" << endl;
        glfwTerminate();
        return 1;
    }

    try {
        initGL();
        openModel(w, argc > 1 ? argv[1] : dir + "/models/" + examples[0]);
    } catch (const exception& e) {
        cerr << e.what() << endl;
        glfwTerminate();
        return 1;
    }

    glfwGetCursorPos(w, &lastX, &lastY);
    glfwSetKeyCallback(w, onKey);
    glfwSetMouseButtonCallback(w, [](GLFWwindow* window, int, int action, int) {
        if (action == GLFW_PRESS) glfwGetCursorPos(window, &lastX, &lastY);
    });
    glfwSetCursorPosCallback(w, onMouse);
    glfwSetScrollCallback(w, onScroll);
    glfwSetDropCallback(w, [](GLFWwindow* window, int count, const char** paths) {
        if (count > 0) openModel(window, paths[0]);
    });

    double lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(w)) {
        glfwPollEvents();
        double now = glfwGetTime();
        if (roaming) moveCamera(w, min(float(now - lastTime), 0.05f));
        lastTime = now;

        int width, height;
        glfwGetFramebufferSize(w, &width, &height);
        draw(width, height);
        glfwSwapBuffers(w);
    }

    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glfwDestroyWindow(w);
    glfwTerminate();
    return 0;
}
