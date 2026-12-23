#include <GL/glew.h>
#include "camera.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#include <stb_image.h>
#include <filesystem>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
};

struct Model {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    bool useStone = false;
};

Model loadModel(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate |
        aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices |
        aiProcess_PreTransformVertices | aiProcess_SortByPType);
    if (!scene || !scene->HasMeshes())
        throw std::runtime_error("Cannot read " + path + ": " + importer.GetErrorString());

    Model model;
    std::error_code pathError;
    model.useStone = std::filesystem::equivalent(
        path, RESOURCE_DIR "/MortarAndPestle001.obj", pathError);
    for (unsigned m = 0; m < scene->mNumMeshes; ++m) {
        const aiMesh& mesh = *scene->mMeshes[m];
        if (!(mesh.mPrimitiveTypes & aiPrimitiveType_TRIANGLE)) continue;
        if (!mesh.HasNormals()) throw std::runtime_error("Missing vertex normals");
        const auto* uv = mesh.mTextureCoords[0];
        if (!uv) model.useStone = false;
        // 研钵和研杵各有自己的局部索引，合并时要加上顶点偏移。
        unsigned base = static_cast<unsigned>(model.vertices.size());
        for (unsigned i = 0; i < mesh.mNumVertices; ++i) {
            const auto& p = mesh.mVertices[i];
            const auto& n = mesh.mNormals[i];
            glm::vec2 texCoord = uv ? glm::vec2(uv[i].x, uv[i].y) : glm::vec2(0.0f);
            model.vertices.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, texCoord});
        }
        for (unsigned i = 0; i < mesh.mNumFaces; ++i) {
            const aiFace& face = mesh.mFaces[i];
            if (face.mNumIndices != 3) continue;
            for (unsigned j = 0; j < 3; ++j)
                model.indices.push_back(base + face.mIndices[j]);
        }
    }
    if (model.indices.empty()) throw std::runtime_error("No triangles in " + path);

    // 统一平移和缩放所有部件，保持它们之间的相对位置。
    glm::vec3 low = model.vertices.front().position, high = low;
    for (const Vertex& v : model.vertices) {
        low = glm::min(low, v.position);
        high = glm::max(high, v.position);
    }
    glm::vec3 center = (low + high) * 0.5f;
    float radius = 0;
    for (const Vertex& v : model.vertices)
        radius = std::max(radius, glm::length(v.position - center));
    if (radius <= 0) throw std::runtime_error("Invalid model size");
    for (Vertex& v : model.vertices) v.position = (v.position - center) / radius;
    std::cout << "Triangles: " << model.indices.size() / 3 << '\n';
    return model;
}

GLuint compileShader(GLenum type, const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open " + path);
    std::string source{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    const char* data = source.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &data, nullptr);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        throw std::runtime_error(path + "\n" + log);
    }
    return shader;
}

GLuint makeProgram() {
    GLuint vert = compileShader(GL_VERTEX_SHADER, RESOURCE_DIR "/model.vert");
    GLuint frag = compileShader(GL_FRAGMENT_SHADER, RESOURCE_DIR "/model.frag");
    GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);
    glDeleteShader(vert);
    glDeleteShader(frag);
    GLint ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        throw std::runtime_error(log);
    }
    return program;
}

void loadStoneMaps(GLuint program, GLuint textures[4]) {
    const char* suffixes[] = {"COL", "NRM", "GLOSS", "REFL"};
    const char* uniforms[] = {"colorMap", "normalMap", "glossMap", "reflectMap"};
    // JPEG 从左上角开始存储，OBJ 的 UV 原点在左下角。
    stbi_set_flip_vertically_on_load(true);
    glGenTextures(4, textures);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int i = 0; i < 4; ++i) {
        std::string path = std::string(RESOURCE_DIR "/MortarAndPestle001_") + suffixes[i] + "_2K.jpg";
        int width, height, channels;
        unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb);
        if (!data) throw std::runtime_error("Cannot load texture: " + path);
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        // 只有颜色图需要 sRGB 解码，其余三张图提供线性参数。
        glTexImage2D(GL_TEXTURE_2D, 0, i == 0 ? GL_SRGB8 : GL_RGB8,
                     width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glUniform1i(glGetUniformLocation(program, uniforms[i]), i);
    }
}

void render(GLFWwindow* window, const Model& model) {
    GLuint program = makeProgram();
    glUseProgram(program);
    GLint matrixLocation = glGetUniformLocation(program, "viewProjection");
    GLint eyeLocation = glGetUniformLocation(program, "eye");
    GLuint textures[4]{};
    if (model.useStone) loadStoneMaps(program, textures);
    glUniform1i(glGetUniformLocation(program, "useStone"), model.useStone);

    GLuint vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, model.vertices.size() * sizeof(Vertex),
                 model.vertices.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, model.indices.size() * sizeof(unsigned),
                 model.indices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glEnableVertexAttribArray(2);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.085f, 0.10f, 0.13f, 1.0f);

    Camera camera;
    camera.attach(window);
    double last = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        double now = glfwGetTime();
        camera.move(window, float(std::min(now - last, 0.1)));
        last = now;
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            glfwWaitEvents();
            continue;
        }
        glViewport(0, 0, width, height);
        glm::vec3 eye = camera.eye();
        glm::mat4 view = glm::lookAt(eye, camera.target, glm::vec3(0, 1, 0));
        glm::mat4 projection = glm::perspective(glm::radians(45.0f),
                                               float(width) / height, 0.01f, 150.0f);
        glm::mat4 vp = projection * view;
        glUniformMatrix4fv(matrixLocation, 1, GL_FALSE, glm::value_ptr(vp));
        glUniform3fv(eyeLocation, 1, glm::value_ptr(eye));
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(model.indices.size()),
                       GL_UNSIGNED_INT, nullptr);
        glfwSwapBuffers(window);
    }
    glDeleteVertexArrays(1, &vao);
    glDeleteTextures(4, textures);
    glDeleteBuffers(1, &ebo);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
}

int main(int argc, char** argv) {
    glfwSetErrorCallback([](int, const char* message) { std::cerr << message << '\n'; });
    if (!glfwInit()) return 1;
    int result = 0;
    try {
        Model model = loadModel(argc > 1 ? argv[1] : RESOURCE_DIR "/MortarAndPestle001.obj");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_SAMPLES, 4);
        GLFWwindow* window = glfwCreateWindow(1100, 800, "Exp3 | Orbit | Tab: Fly", nullptr, nullptr);
        if (!window) throw std::runtime_error("OpenGL 3.3 window creation failed");
        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);
        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK) throw std::runtime_error("GLEW initialization failed");
        render(window, model);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        result = 1;
    }
    glfwTerminate();
    return result;
}
