#include <glad/glad.h>   // 注意：glad.h 必须在 glfw3.h 之前包含
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

constexpr float PI = 3.14159265358979323846f;

// ==================== 极简 3D 数学工具 ====================
struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
};

float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3 normalize(const Vec3& v) {
    float len = std::sqrt(dot(v, v));
    return len > 1e-6f ? Vec3{v.x / len, v.y / len, v.z / len} : Vec3{0, 0, 0};
}

struct Mat4 {
    float m[16] = {0};

    static Mat4 identity() {
        Mat4 r;
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }

    static Mat4 translate(const Vec3& t) {
        Mat4 r = identity();
        r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
        return r;
    }

    static Mat4 scale(float s) {
        Mat4 r;
        r.m[0] = r.m[5] = r.m[10] = s;
        r.m[15] = 1.0f;
        return r;
    }

    static Mat4 rotateY(float rad) {
        Mat4 r = identity();
        float c = std::cos(rad), s = std::sin(rad);
        r.m[0] = c;  r.m[8] = s;
        r.m[2] = -s; r.m[10] = c;
        return r;
    }

    static Mat4 perspective(float fovRad, float aspect, float zNear, float zFar) {
        Mat4 r;
        float f = 1.0f / std::tan(fovRad * 0.5f);
        r.m[0] = f / aspect;
        r.m[5] = f;
        r.m[10] = (zFar + zNear) / (zNear - zFar);
        r.m[11] = -1.0f;
        r.m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
        return r;
    }

    static Mat4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
        Vec3 f = normalize(target - eye);
        Vec3 s = normalize(cross(f, up));
        Vec3 u = cross(s, f);
        Mat4 r = identity();
        r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;  r.m[12] = -dot(s, eye);
        r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;  r.m[13] = -dot(u, eye);
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] = dot(f, eye);
        return r;
    }
};

Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            for (int k = 0; k < 4; ++k) {
                r.m[col * 4 + row] += a.m[k * 4 + row] * b.m[col * 4 + k];
            }
        }
    }
    return r;
}

// ==================== 着色器源码（自定义 Phong 光照 + 纹理映射） ====================
const char* sphereVertexShaderSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;
    Normal = normalize(mat3(uModel) * aNormal);
    TexCoord = aTexCoord;
    gl_Position = uProj * uView * worldPos;
}
)";

const char* sphereFragmentShaderSrc = R"(
#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D uTexture;
uniform vec3 uLightPos;
uniform vec3 uViewPos;
uniform int uIsSun;
uniform int uSelected;

out vec4 FragColor;

void main() {
    vec3 texColor = texture(uTexture, TexCoord).rgb;
    vec3 N = normalize(Normal);
    vec3 V = normalize(uViewPos - FragPos);
    vec3 color;

    if (uIsSun == 1) {
        // 太阳作为光源：自发光并保留轻微边缘明暗以增强球体立体感
        float limb = 0.72 + 0.36 * pow(max(dot(N, V), 0.0), 0.55);
        color = texColor * limb;
    } else {
        // 行星/卫星：以太阳为点光源计算 Phong 光照（环境光 + 漫反射 + 镜面高光）
        vec3 L = normalize(uLightPos - FragPos);
        vec3 R = reflect(-L, N);

        vec3 ambient  = 0.10 * texColor;
        float diff    = max(dot(N, L), 0.0);
        vec3 diffuse  = diff * 1.15 * texColor;
        float spec    = pow(max(dot(V, R), 0.0), 32.0);
        vec3 specular = 0.35 * spec * vec3(1.0, 0.96, 0.88);

        color = ambient + diffuse + specular;
    }

    // 鼠标选中时添加柔和轮廓高亮
    if (uSelected == 1) {
        float rim = pow(1.0 - max(dot(N, V), 0.0), 2.2);
        color += vec3(0.35, 0.90, 1.0) * rim * 0.95;
    }

    FragColor = vec4(color, 1.0);
}
)";

const char* gridVertexShaderSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 uView;
uniform mat4 uProj;
void main() {
    gl_Position = uProj * uView * vec4(aPos, 1.0);
}
)";

const char* gridFragmentShaderSrc = R"(
#version 330 core
out vec4 FragColor;
void main() {
    FragColor = vec4(0.0, 0.78, 0.18, 1.0);
}
)";

// ==================== 工具函数：编译着色器 / 加载 BMP / 生成球体 ====================
unsigned int createShaderProgram(const char* vsSrc, const char* fsSrc) {
    auto compile = [](GLenum type, const char* src) {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        int ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[512];
            glGetShaderInfoLog(s, 512, nullptr, log);
            std::cerr << "Shader compile error: " << log << std::endl;
        }
        return s;
    };
    unsigned int vs = compile(GL_VERTEX_SHADER, vsSrc);
    unsigned int fs = compile(GL_FRAGMENT_SHADER, fsSrc);
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

unsigned int loadBMPTexture(const std::string& relPath) {
    std::ifstream file(relPath, std::ios::binary);
    if (!file) file.open("../../" + relPath, std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open texture: " << relPath << std::endl;
        return 0;
    }

    unsigned char header[54];
    file.read(reinterpret_cast<char*>(header), 54);
    if (header[0] != 'B' || header[1] != 'M') {
        std::cerr << "Invalid BMP file: " << relPath << std::endl;
        return 0;
    }

    uint32_t dataOffset = *reinterpret_cast<uint32_t*>(&header[10]);
    int32_t width       = *reinterpret_cast<int32_t*>(&header[18]);
    int32_t height      = *reinterpret_cast<int32_t*>(&header[22]);
    uint16_t bpp        = *reinterpret_cast<uint16_t*>(&header[28]);
    if (bpp != 24 || width <= 0 || height == 0) {
        std::cerr << "Only 24-bit BMP supported: " << relPath << std::endl;
        return 0;
    }

    bool topDown = height < 0;
    int absH = std::abs(height);
    int rowStride = (width * 3 + 3) & ~3;
    std::vector<unsigned char> row(rowStride);
    std::vector<unsigned char> rgb(width * absH * 3);

    file.seekg(dataOffset, std::ios::beg);
    for (int y = 0; y < absH; ++y) {
        file.read(reinterpret_cast<char*>(row.data()), rowStride);
        int dstY = topDown ? (absH - 1 - y) : y;
        for (int x = 0; x < width; ++x) {
            int dst = (dstY * width + x) * 3;
            rgb[dst + 0] = row[x * 3 + 2];  // R
            rgb[dst + 1] = row[x * 3 + 1];  // G
            rgb[dst + 2] = row[x * 3 + 0];  // B
        }
    }

    unsigned int tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, absH, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    return tex;
}

void createSphereMesh(unsigned int& vao, unsigned int& vbo, unsigned int& ebo,
                      int& indexCount, int stacks = 48, int sectors = 64) {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= stacks; ++i) {
        float v = static_cast<float>(i) / stacks;
        float phi = PI * 0.5f - v * PI;  // [+pi/2, -pi/2]
        float y = std::sin(phi);
        float cosPhi = std::cos(phi);

        for (int j = 0; j <= sectors; ++j) {
            float u = static_cast<float>(j) / sectors;
            float theta = u * 2.0f * PI;
            float x = -cosPhi * std::cos(theta);
            float z =  cosPhi * std::sin(theta);

            // 位置 + 法线（单位球法线等于位置） + UV
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
            vertices.push_back(u);
            vertices.push_back(1.0f - v);
        }
    }

    int stride = sectors + 1;
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < sectors; ++j) {
            unsigned int a = i * stride + j;
            unsigned int b = (i + 1) * stride + j;
            indices.push_back(a);
            indices.push_back(b);
            indices.push_back(a + 1);
            indices.push_back(a + 1);
            indices.push_back(b);
            indices.push_back(b + 1);
        }
    }
    indexCount = static_cast<int>(indices.size());

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    int rowBytes = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, rowBytes, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, rowBytes, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, rowBytes, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
}

void createGridMesh(unsigned int& vao, unsigned int& vbo, int& vertexCount,
                    float y = -1.55f, int halfSize = 14) {
    std::vector<float> lines;
    for (int i = -halfSize; i <= halfSize; ++i) {
        float f = static_cast<float>(i);
        float h = static_cast<float>(halfSize);
        lines.insert(lines.end(), {f, y, -h,  f, y, h});
        lines.insert(lines.end(), {-h, y, f,  h, y, f});
    }
    vertexCount = static_cast<int>(lines.size() / 3);

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, lines.size() * sizeof(float), lines.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
}

// ==================== 场景天体与鼠标射线拾取 ====================
struct CelestialBody {
    std::string name;
    Vec3 position;
    float radius;
    float spinAngle;
    unsigned int texture;
    bool isSun;
};

struct AppState {
    int width = 960;
    int height = 640;
    Vec3 camEye{0.0f, 2.5f, 8.2f};
    Vec3 camTarget{1.0f, -0.15f, 0.0f};
    Vec3 camUp{0.0f, 1.0f, 0.0f};
    float fovRad = 45.0f * PI / 180.0f;
    bool paused = false;
    int selectedIndex = -1;
    std::vector<CelestialBody> bodies;
};

void framebuffer_size_callback(GLFWwindow* window, int w, int h) {
    glViewport(0, 0, w, h);
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app && h > 0) {
        app->width = w;
        app->height = h;
    }
}

void key_callback(GLFWwindow* window, int key, int, int action, int) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (action != GLFW_PRESS || !app) return;
    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, true);
    } else if (key == GLFW_KEY_SPACE) {
        app->paused = !app->paused;
        std::cout << (app->paused ? "[Animation] Paused" : "[Animation] Resumed") << std::endl;
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int) {
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app || app->height <= 0) return;

    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(window, &mx, &my);
    int winW = 1, winH = 1;
    glfwGetWindowSize(window, &winW, &winH);
    if (winW <= 0 || winH <= 0) return;

    // 1. 将屏幕点击位置反投影为世界空间射线
    float ndcX = static_cast<float>(2.0 * mx / winW - 1.0);
    float ndcY = static_cast<float>(1.0 - 2.0 * my / winH);
    float aspect = static_cast<float>(winW) / static_cast<float>(winH);
    float tanHalfFov = std::tan(app->fovRad * 0.5f);

    Vec3 forward = normalize(app->camTarget - app->camEye);
    Vec3 right = normalize(cross(forward, app->camUp));
    Vec3 up = cross(right, forward);
    Vec3 rayDir = normalize(forward + right * (ndcX * aspect * tanHalfFov) + up * (ndcY * tanHalfFov));

    // 2. 射线与各球体求交，取最近命中结果
    int hitIdx = -1;
    float bestT = std::numeric_limits<float>::max();
    for (int i = 0; i < static_cast<int>(app->bodies.size()); ++i) {
        Vec3 oc = app->camEye - app->bodies[i].position;
        float b = dot(oc, rayDir);
        float c = dot(oc, oc) - app->bodies[i].radius * app->bodies[i].radius;
        float disc = b * b - c;
        if (disc >= 0.0f) {
            float t = -b - std::sqrt(disc);
            if (t < 0.0f) t = -b + std::sqrt(disc);
            if (t > 0.0f && t < bestT) {
                bestT = t;
                hitIdx = i;
            }
        }
    }

    app->selectedIndex = hitIdx;
    if (hitIdx >= 0) {
        const std::string& name = app->bodies[hitIdx].name;
        std::string title = "OpenGL HW2 - Selected: " + name;
        glfwSetWindowTitle(window, title.c_str());
        std::cout << "[Pick] Selected sphere: " << name << std::endl;
    } else {
        glfwSetWindowTitle(window, "OpenGL HW2 - Solar System (Click a sphere to select)");
        std::cout << "[Pick] Selected sphere: None" << std::endl;
    }
}

int main() {
    // 1. 初始化 GLFW (OpenGL 3.3 Core Profile)
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    AppState app;
    GLFWwindow* window = glfwCreateWindow(
        app.width, app.height,
        "OpenGL HW2 - Solar System (Click a sphere to select)",
        nullptr, nullptr
    );
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetWindowUserPointer(window, &app);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    // 2. 初始化 GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // 3. 编译着色器、创建网格与球体、加载纹理图片
    unsigned int sphereProg = createShaderProgram(sphereVertexShaderSrc, sphereFragmentShaderSrc);
    unsigned int gridProg   = createShaderProgram(gridVertexShaderSrc, gridFragmentShaderSrc);

    unsigned int sphereVAO, sphereVBO, sphereEBO;
    int sphereIndices = 0;
    createSphereMesh(sphereVAO, sphereVBO, sphereEBO, sphereIndices);

    unsigned int gridVAO, gridVBO;
    int gridVerts = 0;
    createGridMesh(gridVAO, gridVBO, gridVerts);

    unsigned int sunTex   = loadBMPTexture("textures/sun.bmp");
    unsigned int earthTex = loadBMPTexture("textures/earth.bmp");
    unsigned int moonTex  = loadBMPTexture("textures/moon.bmp");

    app.bodies = {
        {"Sun (太阳)",   {0.0f, 0.0f, 0.0f}, 1.30f, 0.0f, sunTex,   true},
        {"Earth (地球)", {3.2f, 0.0f, 0.0f}, 0.55f, 0.0f, earthTex, false},
        {"Moon (月球)",  {4.2f, 0.0f, 0.0f}, 0.22f, 0.0f, moonTex,  false}
    };

    // 4. 渲染循环
    float simTime = 0.0f;
    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = static_cast<float>(now - lastTime);
        lastTime = now;
        if (!app.paused) simTime += dt;

        // 更新天体轨道与自转
        float earthOrbit = -0.35f + simTime * 0.45f;
        float moonOrbit  = -0.45f + simTime * 1.60f;
        app.bodies[0].position  = {0.0f, 0.0f, 0.0f};
        app.bodies[0].spinAngle = simTime * 0.25f;

        app.bodies[1].position  = {3.4f * std::cos(earthOrbit), 0.0f, 3.4f * std::sin(earthOrbit)};
        app.bodies[1].spinAngle = simTime * 1.10f;

        app.bodies[2].position  = {
            app.bodies[1].position.x + 1.15f * std::cos(moonOrbit),
            0.12f,
            app.bodies[1].position.z + 1.15f * std::sin(moonOrbit)
        };
        app.bodies[2].spinAngle = simTime * 0.80f;

        // 清屏并计算视图/投影矩阵
        glClearColor(0.05f, 0.06f, 0.09f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float aspect = static_cast<float>(app.width) / static_cast<float>(app.height > 0 ? app.height : 1);
        Mat4 view = Mat4::lookAt(app.camEye, app.camTarget, app.camUp);
        Mat4 proj = Mat4::perspective(app.fovRad, aspect, 0.1f, 100.0f);

        // 绘制绿色参考网格
        glUseProgram(gridProg);
        glUniformMatrix4fv(glGetUniformLocation(gridProg, "uView"), 1, GL_FALSE, view.m);
        glUniformMatrix4fv(glGetUniformLocation(gridProg, "uProj"), 1, GL_FALSE, proj.m);
        glBindVertexArray(gridVAO);
        glDrawArrays(GL_LINES, 0, gridVerts);

        // 绘制太阳、地球、月球
        glUseProgram(sphereProg);
        glUniformMatrix4fv(glGetUniformLocation(sphereProg, "uView"), 1, GL_FALSE, view.m);
        glUniformMatrix4fv(glGetUniformLocation(sphereProg, "uProj"), 1, GL_FALSE, proj.m);
        glUniform3f(glGetUniformLocation(sphereProg, "uLightPos"), 0.0f, 0.0f, 0.0f);
        glUniform3f(glGetUniformLocation(sphereProg, "uViewPos"), app.camEye.x, app.camEye.y, app.camEye.z);
        glUniform1i(glGetUniformLocation(sphereProg, "uTexture"), 0);

        glBindVertexArray(sphereVAO);
        for (int i = 0; i < static_cast<int>(app.bodies.size()); ++i) {
            const auto& body = app.bodies[i];
            Mat4 model = Mat4::translate(body.position) * Mat4::rotateY(body.spinAngle) * Mat4::scale(body.radius);
            glUniformMatrix4fv(glGetUniformLocation(sphereProg, "uModel"), 1, GL_FALSE, model.m);
            glUniform1i(glGetUniformLocation(sphereProg, "uIsSun"), body.isSun ? 1 : 0);
            glUniform1i(glGetUniformLocation(sphereProg, "uSelected"), (i == app.selectedIndex) ? 1 : 0);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, body.texture);
            glDrawElements(GL_TRIANGLES, sphereIndices, GL_UNSIGNED_INT, nullptr);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 5. 释放资源
    glDeleteVertexArrays(1, &sphereVAO);
    glDeleteBuffers(1, &sphereVBO);
    glDeleteBuffers(1, &sphereEBO);
    glDeleteVertexArrays(1, &gridVAO);
    glDeleteBuffers(1, &gridVBO);
    glDeleteTextures(1, &sunTex);
    glDeleteTextures(1, &earthTex);
    glDeleteTextures(1, &moonTex);
    glDeleteProgram(sphereProg);
    glDeleteProgram(gridProg);
    glfwTerminate();
    return 0;
}
