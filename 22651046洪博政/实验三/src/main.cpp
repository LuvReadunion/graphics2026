#include <glad/glad.h>   // 注意：glad.h 必须在 glfw3.h 之前包含
#include <GLFW/glfw3.h>

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <vector>

constexpr float PI = 3.14159265358979323846f;

// ==================== 3D 数学工具 ====================
struct Vec2 {
    float x = 0.0f, y = 0.0f;
};

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
};

float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

float length(const Vec3& v) { return std::sqrt(dot(v, v)); }

Vec3 normalize(const Vec3& v) {
    float len = length(v);
    return len > 1e-6f ? Vec3{v.x / len, v.y / len, v.z / len} : Vec3{0.0f, 1.0f, 0.0f};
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

    static Mat4 rotateX(float rad) {
        Mat4 r = identity();
        float c = std::cos(rad), s = std::sin(rad);
        r.m[5] = c;  r.m[9]  = -s;
        r.m[6] = s;  r.m[10] = c;
        return r;
    }

    static Mat4 rotateY(float rad) {
        Mat4 r = identity();
        float c = std::cos(rad), s = std::sin(rad);
        r.m[0] = c;  r.m[8]  = s;
        r.m[2] = -s; r.m[10] = c;
        return r;
    }

    static Mat4 rotateAxis(const Vec3& axis, float rad) {
        Vec3 u = normalize(axis);
        float c = std::cos(rad), s = std::sin(rad), t = 1.0f - c;
        Mat4 r = identity();
        r.m[0] = t * u.x * u.x + c;       r.m[4] = t * u.x * u.y - s * u.z; r.m[8]  = t * u.x * u.z + s * u.y;
        r.m[1] = t * u.x * u.y + s * u.z; r.m[5] = t * u.y * u.y + c;       r.m[9]  = t * u.y * u.z - s * u.x;
        r.m[2] = t * u.x * u.z - s * u.y; r.m[6] = t * u.y * u.z + s * u.x; r.m[10] = t * u.z * u.z + c;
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

Vec3 transformPoint(const Mat4& m, const Vec3& v) {
    return {
        m.m[0] * v.x + m.m[4] * v.y + m.m[8]  * v.z + m.m[12],
        m.m[1] * v.x + m.m[5] * v.y + m.m[9]  * v.z + m.m[13],
        m.m[2] * v.x + m.m[6] * v.y + m.m[10] * v.z + m.m[14]
    };
}

// ==================== GLSL 着色器（多光源 Blinn-Phong / Phong + 纹理与自发光） ====================
const char* modelVertexShaderSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;

out vec3 FragPos;
out vec3 WorldNormal;
out vec2 TexCoord;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;
    mat3 normalMat = transpose(inverse(mat3(uModel)));
    WorldNormal = normalize(normalMat * aNormal);
    TexCoord = aTexCoord;
    gl_Position = uProj * uView * worldPos;
}
)";

const char* modelFragmentShaderSrc = R"(
#version 330 core
in vec3 FragPos;
in vec3 WorldNormal;
in vec2 TexCoord;

struct DirLight {
    int enabled;
    vec3 direction;   // 光线照射方向（从光源指向场景）
    vec3 color;
    float intensity;
};

struct PointLight {
    int enabled;
    vec3 position;
    vec3 color;
    vec3 spotDir;     // 聚光灯模式下的主光轴方向
    float intensity;
    float constant;
    float linear;
    float quadratic;
    float innerCos;
    float outerCos;
};

#define NUM_POINT_LIGHTS 3

uniform mat4 uModel;
uniform vec3 uViewPos;
uniform DirLight uDirLight;
uniform PointLight uPointLights[NUM_POINT_LIGHTS];

uniform int uUseBlinnPhong;
uniform int uSpotMode;
uniform int uUseObjNormalMap;

uniform vec3 uKa;
uniform vec3 uKd;
uniform vec3 uKs;
uniform vec3 uKe;
uniform float uShininess;

uniform int uHasDiffuseMap;
uniform int uHasSpecularMap;
uniform int uHasGlowMap;
uniform int uHasNormalMap;

uniform sampler2D uDiffuseMap;
uniform sampler2D uSpecularMap;
uniform sampler2D uGlowMap;
uniform sampler2D uNormalMap;

out vec4 FragColor;

vec3 calcSpecular(vec3 N, vec3 L, vec3 V, float shininess) {
    float spec = 0.0;
    if (uUseBlinnPhong == 1) {
        vec3 H = normalize(L + V);
        spec = pow(max(dot(N, H), 0.0), shininess);
    } else {
        vec3 R = reflect(-L, N);
        spec = pow(max(dot(V, R), 0.0), shininess * 0.5);
    }
    return vec3(spec);
}

void main() {
    vec3 albedo = (uHasDiffuseMap == 1) ? texture(uDiffuseMap, TexCoord).rgb : uKd;
    vec3 specCol = (uHasSpecularMap == 1) ? texture(uSpecularMap, TexCoord).rgb : uKs;
    vec3 glowCol = (uHasGlowMap == 1) ? texture(uGlowMap, TexCoord).rgb : uKe;

    vec3 N = normalize(WorldNormal);
    if (uUseObjNormalMap == 1 && uHasNormalMap == 1) {
        vec3 objN = texture(uNormalMap, TexCoord).rgb * 2.0 - 1.0;
        if (length(objN) > 0.1) {
            mat3 normalMat = transpose(inverse(mat3(uModel)));
            N = normalize(normalMat * normalize(objN));
        }
    }

    vec3 V = normalize(uViewPos - FragPos);
    float shininess = max(uShininess, 16.0);

    // 基础微弱环境光，防止完全死黑
    vec3 totalLight = albedo * 0.07;

    // 1. 方向主光源（暖白光）
    if (uDirLight.enabled == 1) {
        vec3 L = normalize(-uDirLight.direction);
        float diff = max(dot(N, L), 0.0);
        vec3 ambient  = 0.12 * albedo * uDirLight.color * uDirLight.intensity;
        vec3 diffuse  = diff * albedo * uDirLight.color * uDirLight.intensity;
        vec3 specular = calcSpecular(N, L, V, shininess) * specCol * uDirLight.color * uDirLight.intensity * 0.55;
        totalLight += ambient + diffuse + specular;
    }

    // 2. 三个彩色动态点光源 / 聚光灯（红、绿、蓝）
    for (int i = 0; i < NUM_POINT_LIGHTS; ++i) {
        if (uPointLights[i].enabled == 0) continue;

        vec3 toLight = uPointLights[i].position - FragPos;
        float dist = length(toLight);
        vec3 L = toLight / max(dist, 1e-5);

        float atten = 1.0 / (uPointLights[i].constant +
                             uPointLights[i].linear * dist +
                             uPointLights[i].quadratic * dist * dist);

        float spotFactor = 1.0;
        if (uSpotMode == 1) {
            // 片段相对光源方向与聚光灯主光轴夹角余弦
            float theta = dot(-L, normalize(uPointLights[i].spotDir));
            float eps = max(uPointLights[i].innerCos - uPointLights[i].outerCos, 1e-4);
            spotFactor = clamp((theta - uPointLights[i].outerCos) / eps, 0.0, 1.0);
        }

        float diff = max(dot(N, L), 0.0);
        vec3 lightCol = uPointLights[i].color * uPointLights[i].intensity;
        vec3 ambient  = 0.04 * albedo * lightCol;
        vec3 diffuse  = diff * albedo * lightCol * spotFactor;
        vec3 specular = calcSpecular(N, L, V, shininess) * specCol * lightCol * 0.75 * spotFactor;

        totalLight += (ambient + diffuse + specular) * atten;
    }

    // 叠加自发光贴图（小怪兽眼睛、头部结晶发光）
    totalLight += glowCol * 1.15;

    // HDR 曝光色调映射（参考本科作业 Tone Mapping）
    vec3 mapped = vec3(1.0) - exp(-totalLight * 1.35);
    FragColor = vec4(mapped, 1.0);
}
)";

const char* emissiveVertexShaderSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;
void main() {
    gl_Position = uProj * uView * uModel * vec4(aPos, 1.0);
}
)";

const char* emissiveFragmentShaderSrc = R"(
#version 330 core
uniform vec3 uColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(uColor, 1.0);
}
)";

// ==================== 工具函数：路径解析 / 着色器 / 纹理加载 ====================
std::string resolveAssetPath(const std::string& relPath) {
    const std::array<std::string, 4> prefixes = {"", "../", "../../", "../../../"};
    for (const auto& prefix : prefixes) {
        std::string candidate = prefix + relPath;
        std::ifstream f(candidate, std::ios::binary);
        if (f.good()) return candidate;
    }
    return relPath;
}

unsigned int createShaderProgram(const char* vsSrc, const char* fsSrc) {
    auto compile = [](GLenum type, const char* src) {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        int ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetShaderInfoLog(s, sizeof(log), nullptr, log);
            std::cerr << "[Shader Compile Error] " << log << std::endl;
        }
        return s;
    };
    unsigned int vs = compile(GL_VERTEX_SHADER, vsSrc);
    unsigned int fs = compile(GL_FRAGMENT_SHADER, fsSrc);
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    int ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::cerr << "[Shader Link Error] " << log << std::endl;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

unsigned int loadTexture2D(const std::string& fullPath, std::map<std::string, unsigned int>& cache) {
    auto it = cache.find(fullPath);
    if (it != cache.end()) return it->second;

    stbi_set_flip_vertically_on_load(true);
    int w = 0, h = 0, ch = 0;
    unsigned char* data = stbi_load(fullPath.c_str(), &w, &h, &ch, 0);
    if (!data) {
        std::cerr << "[Texture] Failed to load: " << fullPath << std::endl;
        return 0;
    }

    GLenum format = GL_RGB;
    if (ch == 1) format = GL_RED;
    else if (ch == 3) format = GL_RGB;
    else if (ch == 4) format = GL_RGBA;

    unsigned int tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), w, h, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);
    cache[fullPath] = tex;
    return tex;
}

// ==================== 三维模型数据结构与加载器（OBJ + MTL / STL） ====================
struct Vertex {
    Vec3 pos;
    Vec3 normal;
    Vec2 uv;
};

struct Material {
    Vec3 ka{0.08f, 0.08f, 0.08f};
    Vec3 kd{0.75f, 0.75f, 0.75f};
    Vec3 ks{0.50f, 0.50f, 0.50f};
    Vec3 ke{0.00f, 0.00f, 0.00f};
    float shininess = 32.0f;
    unsigned int diffuseTex  = 0;
    unsigned int specularTex = 0;
    unsigned int glowTex     = 0;
    unsigned int normalTex   = 0;
};

struct SubMesh {
    unsigned int vao = 0;
    unsigned int vbo = 0;
    int vertexCount = 0;
    int materialIdx = 0;
};

struct Model {
    std::string name;
    std::vector<SubMesh> subMeshes;
    std::vector<Material> materials;
    Vec3 bboxMin{0, 0, 0};
    Vec3 bboxMax{0, 0, 0};
    Vec3 center{0, 0, 0};
    float radius = 1.0f;
    size_t totalTriangles = 0;
    bool useObjectSpaceNormalMap = false;

    void draw(unsigned int shaderProg) const {
        for (const auto& sm : subMeshes) {
            const Material& mat = (sm.materialIdx >= 0 && sm.materialIdx < static_cast<int>(materials.size()))
                ? materials[sm.materialIdx] : materials[0];

            glUniform3f(glGetUniformLocation(shaderProg, "uKa"), mat.ka.x, mat.ka.y, mat.ka.z);
            glUniform3f(glGetUniformLocation(shaderProg, "uKd"), mat.kd.x, mat.kd.y, mat.kd.z);
            glUniform3f(glGetUniformLocation(shaderProg, "uKs"), mat.ks.x, mat.ks.y, mat.ks.z);
            glUniform3f(glGetUniformLocation(shaderProg, "uKe"), mat.ke.x, mat.ke.y, mat.ke.z);
            glUniform1f(glGetUniformLocation(shaderProg, "uShininess"), mat.shininess);

            glUniform1i(glGetUniformLocation(shaderProg, "uHasDiffuseMap"),  mat.diffuseTex  ? 1 : 0);
            glUniform1i(glGetUniformLocation(shaderProg, "uHasSpecularMap"), mat.specularTex ? 1 : 0);
            glUniform1i(glGetUniformLocation(shaderProg, "uHasGlowMap"),     mat.glowTex     ? 1 : 0);
            glUniform1i(glGetUniformLocation(shaderProg, "uHasNormalMap"),   mat.normalTex   ? 1 : 0);

            if (mat.diffuseTex) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, mat.diffuseTex);
            }
            if (mat.specularTex) {
                glActiveTexture(GL_TEXTURE1);
                glBindTexture(GL_TEXTURE_2D, mat.specularTex);
            }
            if (mat.glowTex) {
                glActiveTexture(GL_TEXTURE2);
                glBindTexture(GL_TEXTURE_2D, mat.glowTex);
            }
            if (mat.normalTex) {
                glActiveTexture(GL_TEXTURE3);
                glBindTexture(GL_TEXTURE_2D, mat.normalTex);
            }

            glBindVertexArray(sm.vao);
            glDrawArrays(GL_TRIANGLES, 0, sm.vertexCount);
        }
    }

    void drawGeometryOnly() const {
        for (const auto& sm : subMeshes) {
            glBindVertexArray(sm.vao);
            glDrawArrays(GL_TRIANGLES, 0, sm.vertexCount);
        }
    }

    void release() {
        for (auto& sm : subMeshes) {
            if (sm.vao) glDeleteVertexArrays(1, &sm.vao);
            if (sm.vbo) glDeleteBuffers(1, &sm.vbo);
        }
        subMeshes.clear();
    }
};

SubMesh uploadSubMesh(const std::vector<Vertex>& verts, int matIdx) {
    SubMesh sm;
    sm.materialIdx = matIdx;
    sm.vertexCount = static_cast<int>(verts.size());

    glGenVertexArrays(1, &sm.vao);
    glGenBuffers(1, &sm.vbo);
    glBindVertexArray(sm.vao);
    glBindBuffer(GL_ARRAY_BUFFER, sm.vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, pos)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glEnableVertexAttribArray(2);
    return sm;
}

bool loadOBJModel(const std::string& filePath, Model& outModel, std::map<std::string, unsigned int>& texCache) {
    tinyobj::ObjReaderConfig config;
    size_t slash = filePath.find_last_of("/\\");
    std::string baseDir = (slash != std::string::npos) ? filePath.substr(0, slash + 1) : "./";
    config.mtl_search_path = baseDir;
    config.triangulate = true;

    tinyobj::ObjReader reader;
    if (!reader.ParseFromFile(filePath, config)) {
        if (!reader.Error().empty()) std::cerr << "[OBJ Error] " << reader.Error() << std::endl;
        return false;
    }
    if (!reader.Warning().empty()) {
        std::cout << "[OBJ Warning] " << reader.Warning() << std::endl;
    }

    const auto& attrib = reader.GetAttrib();
    const auto& shapes = reader.GetShapes();
    const auto& mats   = reader.GetMaterials();

    outModel.name = filePath;
    outModel.materials.clear();
    if (mats.empty()) {
        outModel.materials.push_back(Material{});
    } else {
        for (const auto& m : mats) {
            Material mat;
            mat.ka = {m.ambient[0], m.ambient[1], m.ambient[2]};
            mat.kd = {m.diffuse[0], m.diffuse[1], m.diffuse[2]};
            mat.ks = {m.specular[0], m.specular[1], m.specular[2]};
            mat.ke = {m.emission[0], m.emission[1], m.emission[2]};
            mat.shininess = (m.shininess > 1.0f) ? m.shininess : 32.0f;

            if (!m.diffuse_texname.empty())  mat.diffuseTex  = loadTexture2D(baseDir + m.diffuse_texname, texCache);
            if (!m.specular_texname.empty()) mat.specularTex = loadTexture2D(baseDir + m.specular_texname, texCache);
            if (!m.emissive_texname.empty()) mat.glowTex     = loadTexture2D(baseDir + m.emissive_texname, texCache);
            if (!m.bump_texname.empty())     mat.normalTex   = loadTexture2D(baseDir + m.bump_texname, texCache);
            outModel.materials.push_back(mat);
        }
    }

    // 按材质分桶组装三角形，确保每个 SubMesh 绑定对应贴图
    std::map<int, std::vector<Vertex>> buckets;
    Vec3 bmin{ std::numeric_limits<float>::max(),  std::numeric_limits<float>::max(),  std::numeric_limits<float>::max()};
    Vec3 bmax{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};
    size_t triCount = 0;

    for (const auto& shape : shapes) {
        size_t indexOffset = 0;
        for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); ++f) {
            size_t fv = shape.mesh.num_face_vertices[f];
            if (fv != 3) {
                indexOffset += fv;
                continue;
            }
            int matId = (f < shape.mesh.material_ids.size() && shape.mesh.material_ids[f] >= 0)
                        ? shape.mesh.material_ids[f] : 0;

            Vertex tri[3];
            bool missingNormal = false;
            for (size_t v = 0; v < 3; ++v) {
                tinyobj::index_t idx = shape.mesh.indices[indexOffset + v];
                Vec3 p{
                    attrib.vertices[3 * idx.vertex_index + 0],
                    attrib.vertices[3 * idx.vertex_index + 1],
                    attrib.vertices[3 * idx.vertex_index + 2]
                };
                tri[v].pos = p;
                bmin.x = std::min(bmin.x, p.x); bmin.y = std::min(bmin.y, p.y); bmin.z = std::min(bmin.z, p.z);
                bmax.x = std::max(bmax.x, p.x); bmax.y = std::max(bmax.y, p.y); bmax.z = std::max(bmax.z, p.z);

                if (idx.normal_index >= 0) {
                    tri[v].normal = {
                        attrib.normals[3 * idx.normal_index + 0],
                        attrib.normals[3 * idx.normal_index + 1],
                        attrib.normals[3 * idx.normal_index + 2]
                    };
                } else {
                    missingNormal = true;
                }

                if (idx.texcoord_index >= 0) {
                    tri[v].uv = {
                        attrib.texcoords[2 * idx.texcoord_index + 0],
                        attrib.texcoords[2 * idx.texcoord_index + 1]
                    };
                }
            }
            if (missingNormal) {
                Vec3 fn = normalize(cross(tri[1].pos - tri[0].pos, tri[2].pos - tri[0].pos));
                tri[0].normal = tri[1].normal = tri[2].normal = fn;
            }

            auto& dst = buckets[matId];
            dst.push_back(tri[0]);
            dst.push_back(tri[1]);
            dst.push_back(tri[2]);
            ++triCount;
            indexOffset += fv;
        }
    }

    for (const auto& kv : buckets) {
        if (!kv.second.empty()) {
            outModel.subMeshes.push_back(uploadSubMesh(kv.second, kv.first));
        }
    }
    outModel.bboxMin = bmin;
    outModel.bboxMax = bmax;
    outModel.center  = (bmin + bmax) * 0.5f;
    outModel.radius  = std::max(length(bmax - bmin) * 0.5f, 1e-4f);
    outModel.totalTriangles = triCount;
    return !outModel.subMeshes.empty();
}

// 兼容加载二进制 / ASCII STL 文件
bool loadSTLModel(const std::string& filePath, Model& outModel) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file) return false;

    file.seekg(0, std::ios::end);
    std::streamoff fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<Vertex> verts;
    Vec3 bmin{ std::numeric_limits<float>::max(),  std::numeric_limits<float>::max(),  std::numeric_limits<float>::max()};
    Vec3 bmax{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};

    bool parsedBinary = false;
    if (fileSize >= 84) {
        char header[80];
        uint32_t triNum = 0;
        file.read(header, 80);
        file.read(reinterpret_cast<char*>(&triNum), 4);
        if (static_cast<std::streamoff>(84 + static_cast<uint64_t>(triNum) * 50) == fileSize) {
            parsedBinary = true;
            verts.reserve(triNum * 3);
            for (uint32_t i = 0; i < triNum; ++i) {
                float data[12];
                uint16_t attr = 0;
                file.read(reinterpret_cast<char*>(data), 48);
                file.read(reinterpret_cast<char*>(&attr), 2);
                Vec3 n{data[0], data[1], data[2]};
                Vec3 p0{data[3], data[4], data[5]};
                Vec3 p1{data[6], data[7], data[8]};
                Vec3 p2{data[9], data[10], data[11]};
                if (length(n) < 1e-5f) n = normalize(cross(p1 - p0, p2 - p0));
                for (const Vec3& p : {p0, p1, p2}) {
                    bmin.x = std::min(bmin.x, p.x); bmin.y = std::min(bmin.y, p.y); bmin.z = std::min(bmin.z, p.z);
                    bmax.x = std::max(bmax.x, p.x); bmax.y = std::max(bmax.y, p.y); bmax.z = std::max(bmax.z, p.z);
                    verts.push_back({p, n, {0.0f, 0.0f}});
                }
            }
        }
    }
    if (!parsedBinary) {
        file.clear();
        file.seekg(0, std::ios::beg);
        std::string line, tok;
        Vec3 curNormal{0, 1, 0};
        std::vector<Vec3> triPts;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            iss >> tok;
            if (tok == "facet") {
                iss >> tok >> curNormal.x >> curNormal.y >> curNormal.z;
                triPts.clear();
            } else if (tok == "vertex") {
                Vec3 p;
                iss >> p.x >> p.y >> p.z;
                triPts.push_back(p);
                if (triPts.size() == 3) {
                    Vec3 n = (length(curNormal) > 1e-5f) ? normalize(curNormal)
                             : normalize(cross(triPts[1] - triPts[0], triPts[2] - triPts[0]));
                    for (const Vec3& pt : triPts) {
                        bmin.x = std::min(bmin.x, pt.x); bmin.y = std::min(bmin.y, pt.y); bmin.z = std::min(bmin.z, pt.z);
                        bmax.x = std::max(bmax.x, pt.x); bmax.y = std::max(bmax.y, pt.y); bmax.z = std::max(bmax.z, pt.z);
                        verts.push_back({pt, n, {0.0f, 0.0f}});
                    }
                    triPts.clear();
                }
            }
        }
    }
    if (verts.empty()) return false;

    outModel.name = filePath;
    outModel.materials = {Material{{0.08f, 0.08f, 0.10f}, {0.72f, 0.76f, 0.82f}, {0.6f, 0.6f, 0.6f}, {0, 0, 0}, 48.0f}};
    outModel.subMeshes.push_back(uploadSubMesh(verts, 0));
    outModel.bboxMin = bmin;
    outModel.bboxMax = bmax;
    outModel.center  = (bmin + bmax) * 0.5f;
    outModel.radius  = std::max(length(bmax - bmin) * 0.5f, 1e-4f);
    outModel.totalTriangles = verts.size() / 3;
    return true;
}

// 写出 24 位 BMP 截图（零额外依赖，按 F12 或 --capture 调用）
bool saveFramebufferBMP(const std::string& filename, int width, int height) {
    std::vector<unsigned char> pixels(width * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    int rowStride = (width * 3 + 3) & ~3;
    uint32_t imgSize = static_cast<uint32_t>(rowStride * height);
    uint32_t fileSize = 54 + imgSize;

    unsigned char header[54] = {0};
    header[0] = 'B'; header[1] = 'M';
    std::memcpy(&header[2], &fileSize, 4);
    uint32_t offset = 54;
    std::memcpy(&header[10], &offset, 4);
    uint32_t dibSize = 40;
    std::memcpy(&header[14], &dibSize, 4);
    int32_t w = width, h = height;
    std::memcpy(&header[18], &w, 4);
    std::memcpy(&header[22], &h, 4);
    uint16_t planes = 1, bpp = 24;
    std::memcpy(&header[26], &planes, 2);
    std::memcpy(&header[28], &bpp, 2);
    std::memcpy(&header[34], &imgSize, 4);

    std::ofstream out(filename, std::ios::binary);
    if (!out) return false;
    out.write(reinterpret_cast<char*>(header), 54);

    std::vector<unsigned char> row(rowStride, 0);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int src = (y * width + x) * 3;
            row[x * 3 + 0] = pixels[src + 2];  // B
            row[x * 3 + 1] = pixels[src + 1];  // G
            row[x * 3 + 2] = pixels[src + 0];  // R
        }
        out.write(reinterpret_cast<char*>(row.data()), rowStride);
    }
    return true;
}

// ==================== 视点模式、光照配置与交互状态 ====================
enum class ViewMode {
    ModelCentered = 0,  // 模式 1：以模型为中心的平移、旋转和缩放
    CameraRoam    = 1   // 模式 2：以视点为中心的场景漫游
};

struct PointLightState {
    bool enabled = true;
    Vec3 basePos;
    Vec3 orbitAxis;
    Vec3 pos;
    Vec3 color;
    float intensity = 1.45f;
};

struct AppState {
    int width = 1080;
    int height = 720;

    ViewMode viewMode = ViewMode::ModelCentered;

    // 模型中心变换参数（模式 1）
    Vec3 modelPos{0.0f, 0.0f, 0.0f};
    float modelYaw = 0.25f;
    float modelPitch = 0.0f;
    float modelScale = 1.0f;

    // 视点中心漫游参数（模式 2）
    Vec3 camPos{0.55f, 0.15f, 3.25f};
    float camYaw = -100.0f;    // 度，-90 指向 -Z
    float camPitch = -2.5f;    // 度
    float camFovDeg = 45.0f;
    float roamSpeed = 1.8f;

    // 多光源与着色选项
    bool dirLightEnabled = true;
    bool lightsOrbiting = true;
    bool useBlinnPhong = true;
    bool spotMode = false;
    bool useNormalMap = true;
    bool showRoom = true;
    float lightSimTime = 0.0f;

    std::array<PointLightState, 3> pointLights;

    // 鼠标拖拽状态
    bool leftDragging = false;
    bool rightDragging = false;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;

    int screenshotCounter = 0;

    Vec3 getCameraForward() const {
        float yawRad   = camYaw * PI / 180.0f;
        float pitchRad = camPitch * PI / 180.0f;
        return normalize({
            std::cos(pitchRad) * std::cos(yawRad),
            std::sin(pitchRad),
            std::cos(pitchRad) * std::sin(yawRad)
        });
    }

    void resetAll() {
        modelPos   = {0.0f, 0.0f, 0.0f};
        modelYaw   = 0.25f;
        modelPitch = 0.0f;
        modelScale = 1.0f;

        camPos     = {0.55f, 0.15f, 3.25f};
        camYaw     = -99.5f;
        camPitch   = -2.5f;
        camFovDeg  = 45.0f;
    }

    void updateWindowTitle(GLFWwindow* window) const {
        std::ostringstream oss;
        oss << "OpenGL HW3 | "
            << (viewMode == ViewMode::ModelCentered ? "[Mode: Model-Centered]" : "[Mode: Camera-Roam]")
            << " | " << (useBlinnPhong ? "Blinn-Phong" : "Phong")
            << " | " << (spotMode ? "Spotlight" : "PointLight")
            << " | Lights:["
            << (dirLightEnabled ? "D" : "-")
            << (pointLights[0].enabled ? "R" : "-")
            << (pointLights[1].enabled ? "G" : "-")
            << (pointLights[2].enabled ? "B" : "-") << "]";
        if (viewMode == ViewMode::ModelCentered) {
            oss << std::fixed << std::setprecision(2)
                << " | Scale:" << modelScale << "x";
        } else {
            oss << std::fixed << std::setprecision(2)
                << " | Eye:(" << camPos.x << "," << camPos.y << "," << camPos.z << ")";
        }
        glfwSetWindowTitle(window, oss.str().c_str());
    }
};

void framebuffer_size_callback(GLFWwindow* window, int w, int h) {
    glViewport(0, 0, w, h);
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app && h > 0) {
        app->width = w;
        app->height = h;
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app) return;
    glfwGetCursorPos(window, &app->lastMouseX, &app->lastMouseY);
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        app->leftDragging = (action == GLFW_PRESS);
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT || button == GLFW_MOUSE_BUTTON_MIDDLE) {
        app->rightDragging = (action == GLFW_PRESS);
    }
}

void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app) return;

    double dx = xpos - app->lastMouseX;
    double dy = ypos - app->lastMouseY;
    app->lastMouseX = xpos;
    app->lastMouseY = ypos;

    if (app->viewMode == ViewMode::ModelCentered) {
        if (app->leftDragging) {
            // 左键拖拽：以模型为中心旋转
            app->modelYaw   += static_cast<float>(dx) * 0.008f;
            app->modelPitch += static_cast<float>(dy) * 0.008f;
            app->modelPitch  = std::clamp(app->modelPitch, -1.45f, 1.45f);
        }
        if (app->rightDragging) {
            // 右键拖拽：沿相机右/上方向平移模型
            Vec3 fwd   = app->getCameraForward();
            Vec3 right = normalize(cross(fwd, {0.0f, 1.0f, 0.0f}));
            Vec3 up    = cross(right, fwd);
            float panFactor = 0.0035f;
            app->modelPos += right * (static_cast<float>(dx) * panFactor);
            app->modelPos -= up    * (static_cast<float>(dy) * panFactor);
        }
    } else {
        if (app->leftDragging) {
            // 漫游模式左键拖拽：以视点为中心环顾四周
            app->camYaw   += static_cast<float>(dx) * 0.18f;
            app->camPitch -= static_cast<float>(dy) * 0.18f;
            app->camPitch  = std::clamp(app->camPitch, -85.0f, 85.0f);
        }
    }
}

void scroll_callback(GLFWwindow* window, double, double yoffset) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app) return;

    if (app->viewMode == ViewMode::ModelCentered) {
        // 模型中心模式：滚轮以模型为中心缩放
        float factor = (yoffset > 0.0) ? 1.10f : (1.0f / 1.10f);
        app->modelScale = std::clamp(app->modelScale * factor, 0.25f, 3.0f);
    } else {
        // 视点漫游模式：滚轮调节 FOV 视场角
        app->camFovDeg = std::clamp(app->camFovDeg - static_cast<float>(yoffset) * 2.5f, 20.0f, 75.0f);
    }
    app->updateWindowTitle(window);
}

void key_callback(GLFWwindow* window, int key, int, int action, int) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!app || action != GLFW_PRESS) return;

    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, true);
    } else if (key == GLFW_KEY_TAB || key == GLFW_KEY_M) {
        app->viewMode = (app->viewMode == ViewMode::ModelCentered)
                        ? ViewMode::CameraRoam : ViewMode::ModelCentered;
        std::cout << "[ViewMode] Switched to: "
                  << (app->viewMode == ViewMode::ModelCentered
                      ? "Model-Centered (以模型为中心的平移旋转缩放)"
                      : "Camera-Roam (以视点为中心的场景漫游)")
                  << std::endl;
    } else if (key == GLFW_KEY_R) {
        app->resetAll();
        std::cout << "[Reset] Model transform & camera reset." << std::endl;
    } else if (key == GLFW_KEY_L) {
        app->lightsOrbiting = !app->lightsOrbiting;
        std::cout << "[Lights] Orbiting: " << (app->lightsOrbiting ? "ON" : "PAUSED") << std::endl;
    } else if (key == GLFW_KEY_B) {
        app->useBlinnPhong = !app->useBlinnPhong;
        std::cout << "[Shading] Model: " << (app->useBlinnPhong ? "Blinn-Phong" : "Phong") << std::endl;
    } else if (key == GLFW_KEY_P) {
        app->spotMode = !app->spotMode;
        std::cout << "[Lights] Mode: " << (app->spotMode ? "Spotlight (聚光灯)" : "PointLight (点光源)") << std::endl;
    } else if (key == GLFW_KEY_N) {
        app->useNormalMap = !app->useNormalMap;
        std::cout << "[NormalMap] " << (app->useNormalMap ? "ON" : "OFF") << std::endl;
    } else if (key == GLFW_KEY_C) {
        app->showRoom = !app->showRoom;
        std::cout << "[Scene] Brick Room: " << (app->showRoom ? "ON" : "OFF") << std::endl;
    } else if (key == GLFW_KEY_1) {
        app->dirLightEnabled = !app->dirLightEnabled;
        std::cout << "[Light 1 - Directional Key] " << (app->dirLightEnabled ? "ON" : "OFF") << std::endl;
    } else if (key == GLFW_KEY_2) {
        app->pointLights[0].enabled = !app->pointLights[0].enabled;
        std::cout << "[Light 2 - Red Point/Spot] " << (app->pointLights[0].enabled ? "ON" : "OFF") << std::endl;
    } else if (key == GLFW_KEY_3) {
        app->pointLights[1].enabled = !app->pointLights[1].enabled;
        std::cout << "[Light 3 - Green Point/Spot] " << (app->pointLights[1].enabled ? "ON" : "OFF") << std::endl;
    } else if (key == GLFW_KEY_4) {
        app->pointLights[2].enabled = !app->pointLights[2].enabled;
        std::cout << "[Light 4 - Blue Point/Spot] " << (app->pointLights[2].enabled ? "ON" : "OFF") << std::endl;
    } else if (key == GLFW_KEY_F12) {
        std::string fname = "screenshot_" + std::to_string(++app->screenshotCounter) + ".bmp";
        if (saveFramebufferBMP(fname, app->width, app->height)) {
            std::cout << "[Screenshot] Saved: " << fname << std::endl;
        }
    }
    app->updateWindowTitle(window);
}

void processContinuousInput(GLFWwindow* window, AppState& app, float dt) {
    if (app.viewMode == ViewMode::CameraRoam) {
        // 模式 2：以视点为中心的场景漫游（WASD + Space/Shift 或 Q/E）
        Vec3 fwd   = app.getCameraForward();
        Vec3 right = normalize(cross(fwd, {0.0f, 1.0f, 0.0f}));
        Vec3 up{0.0f, 1.0f, 0.0f};
        float step = app.roamSpeed * dt;

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) app.camPos += fwd   * step;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) app.camPos -= fwd   * step;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) app.camPos += right * step;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) app.camPos -= right * step;
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
            app.camPos += up * step;
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
            app.camPos -= up * step;
    } else {
        // 模式 1：键盘辅助平移与缩放（WASD/QE 平移模型，=/- 缩放模型）
        float moveStep = 1.2f * dt;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT)  == GLFW_PRESS) app.modelPos.x -= moveStep;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) app.modelPos.x += moveStep;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP)    == GLFW_PRESS) app.modelPos.y += moveStep;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN)  == GLFW_PRESS) app.modelPos.y -= moveStep;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) app.modelPos.z -= moveStep;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) app.modelPos.z += moveStep;
        if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS)
            app.modelScale = std::clamp(app.modelScale * (1.0f + 1.0f * dt), 0.25f, 3.0f);
        if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS)
            app.modelScale = std::clamp(app.modelScale * (1.0f - 1.0f * dt), 0.25f, 3.0f);
    }
}

void updatePointLights(AppState& app) {
    float t = app.lightSimTime;
    for (int i = 0; i < 3; ++i) {
        Mat4 rot = Mat4::rotateAxis(app.pointLights[i].orbitAxis, t * 0.85f);
        app.pointLights[i].pos = transformPoint(rot, app.pointLights[i].basePos);
    }
}

void renderFrame(const AppState& app,
                 unsigned int modelProg,
                 unsigned int emissiveProg,
                 const Model& heroModel,
                 const Model& roomModel,
                 const std::array<Model, 3>& lightCubes,
                 float heroAutoScale) {
    glClearColor(0.05f, 0.06f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float aspect = static_cast<float>(app.width) / static_cast<float>(app.height > 0 ? app.height : 1);
    Vec3 camFwd = app.getCameraForward();
    Mat4 view = Mat4::lookAt(app.camPos, app.camPos + camFwd, {0.0f, 1.0f, 0.0f});
    Mat4 proj = Mat4::perspective(app.camFovDeg * PI / 180.0f, aspect, 0.05f, 100.0f);

    // 1. 使用多光源着色器绘制场景与主模型
    glUseProgram(modelProg);
    glUniformMatrix4fv(glGetUniformLocation(modelProg, "uView"), 1, GL_FALSE, view.m);
    glUniformMatrix4fv(glGetUniformLocation(modelProg, "uProj"), 1, GL_FALSE, proj.m);
    glUniform3f(glGetUniformLocation(modelProg, "uViewPos"), app.camPos.x, app.camPos.y, app.camPos.z);

    glUniform1i(glGetUniformLocation(modelProg, "uUseBlinnPhong"), app.useBlinnPhong ? 1 : 0);
    glUniform1i(glGetUniformLocation(modelProg, "uSpotMode"), app.spotMode ? 1 : 0);

    // 方向主光源
    glUniform1i(glGetUniformLocation(modelProg, "uDirLight.enabled"), app.dirLightEnabled ? 1 : 0);
    glUniform3f(glGetUniformLocation(modelProg, "uDirLight.direction"), -0.35f, -0.55f, -0.75f);
    glUniform3f(glGetUniformLocation(modelProg, "uDirLight.color"), 1.0f, 0.96f, 0.90f);
    glUniform1f(glGetUniformLocation(modelProg, "uDirLight.intensity"), app.spotMode ? 0.18f : 0.72f);

    // 三个动态彩色点光源 / 聚光灯（聚光灯默认指向小怪兽中心）
    for (int i = 0; i < 3; ++i) {
        std::string pre = "uPointLights[" + std::to_string(i) + "].";
        const auto& pl = app.pointLights[i];
        Vec3 spotDir = normalize(app.modelPos - pl.pos);

        glUniform1i(glGetUniformLocation(modelProg, (pre + "enabled").c_str()), pl.enabled ? 1 : 0);
        glUniform3f(glGetUniformLocation(modelProg, (pre + "position").c_str()), pl.pos.x, pl.pos.y, pl.pos.z);
        glUniform3f(glGetUniformLocation(modelProg, (pre + "color").c_str()), pl.color.x, pl.color.y, pl.color.z);
        glUniform3f(glGetUniformLocation(modelProg, (pre + "spotDir").c_str()), spotDir.x, spotDir.y, spotDir.z);
        glUniform1f(glGetUniformLocation(modelProg, (pre + "intensity").c_str()), app.spotMode ? pl.intensity * 1.45f : pl.intensity);
        glUniform1f(glGetUniformLocation(modelProg, (pre + "constant").c_str()), 1.0f);
        glUniform1f(glGetUniformLocation(modelProg, (pre + "linear").c_str()), 0.32f);
        glUniform1f(glGetUniformLocation(modelProg, (pre + "quadratic").c_str()), 0.24f);
        glUniform1f(glGetUniformLocation(modelProg, (pre + "innerCos").c_str()), std::cos(24.0f * PI / 180.0f));
        glUniform1f(glGetUniformLocation(modelProg, (pre + "outerCos").c_str()), std::cos(34.0f * PI / 180.0f));
    }

    glUniform1i(glGetUniformLocation(modelProg, "uDiffuseMap"), 0);
    glUniform1i(glGetUniformLocation(modelProg, "uSpecularMap"), 1);
    glUniform1i(glGetUniformLocation(modelProg, "uGlowMap"), 2);
    glUniform1i(glGetUniformLocation(modelProg, "uNormalMap"), 3);

    // 绘制砖块场景房（开启背面剔除，室外视角自动透视近墙，室内漫游可见四壁）
    if (app.showRoom && !roomModel.subMeshes.empty()) {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        Mat4 roomMat = Mat4::identity();
        glUniformMatrix4fv(glGetUniformLocation(modelProg, "uModel"), 1, GL_FALSE, roomMat.m);
        glUniform1i(glGetUniformLocation(modelProg, "uUseObjNormalMap"), 0);
        roomModel.draw(modelProg);
        glDisable(GL_CULL_FACE);
    }

    // 绘制主三维模型（以模型自身中心执行平移、旋转与缩放）
    Mat4 heroMat = Mat4::translate(app.modelPos)
                 * Mat4::rotateY(app.modelYaw)
                 * Mat4::rotateX(app.modelPitch)
                 * Mat4::scale(app.modelScale * heroAutoScale)
                 * Mat4::translate(-heroModel.center);
    glUniformMatrix4fv(glGetUniformLocation(modelProg, "uModel"), 1, GL_FALSE, heroMat.m);
    glUniform1i(glGetUniformLocation(modelProg, "uUseObjNormalMap"),
                (app.useNormalMap && heroModel.useObjectSpaceNormalMap) ? 1 : 0);
    heroModel.draw(modelProg);

    // 2. 绘制三个彩色光源指示方块（自发光，不参与光照）
    glUseProgram(emissiveProg);
    glUniformMatrix4fv(glGetUniformLocation(emissiveProg, "uView"), 1, GL_FALSE, view.m);
    glUniformMatrix4fv(glGetUniformLocation(emissiveProg, "uProj"), 1, GL_FALSE, proj.m);
    for (int i = 0; i < 3; ++i) {
        if (!app.pointLights[i].enabled) continue;
        Mat4 lm = Mat4::translate(app.pointLights[i].pos);
        glUniformMatrix4fv(glGetUniformLocation(emissiveProg, "uModel"), 1, GL_FALSE, lm.m);
        glUniform3f(glGetUniformLocation(emissiveProg, "uColor"),
                    app.pointLights[i].color.x, app.pointLights[i].color.y, app.pointLights[i].color.z);
        lightCubes[i].drawGeometryOnly();
    }
}

void printHelp() {
    std::cout << "==========================================================\n"
              << " OpenGL HW3 - 复杂三维模型显示（多光源 + 双视点浏览模式）\n"
              << "==========================================================\n"
              << " [视点模式切换]\n"
              << "   Tab / M         : 切换 模式1(模型中心变换) <-> 模式2(视点中心漫游)\n"
              << "   R               : 重置模型位姿与相机视点\n"
              << " [模式 1：以模型为中心的平移、旋转和缩放]\n"
              << "   鼠标左键拖拽     : 绕模型中心旋转 (Yaw / Pitch)\n"
              << "   鼠标右键拖拽     : 在视图平面平移模型\n"
              << "   WASD / 方向键 / QE: 沿 X/Y/Z 轴平移模型\n"
              << "   鼠标滚轮 / +/-   : 以模型为中心缩放\n"
              << " [模式 2：以视点为中心的场景漫游]\n"
              << "   鼠标左键拖拽     : 以视点为中心环顾四周\n"
              << "   W/A/S/D         : 沿视线前后左右漫游\n"
              << "   Space/Shift/E/Q : 垂直上升 / 下降\n"
              << "   鼠标滚轮         : 调节视场角 FOV\n"
              << " [多光源与着色控制]\n"
              << "   1 / 2 / 3 / 4   : 开关 方向主光 / 红光 / 绿光 / 蓝光\n"
              << "   L               : 暂停/继续彩色光源环绕动画\n"
              << "   P               : 切换 点光源 / 聚光灯(Spotlight) 模式\n"
              << "   B               : 切换 Blinn-Phong / Phong 光照模型\n"
              << "   N               : 开关法线贴图细节\n"
              << "   C               : 显示/隐藏砖块展厅场景\n"
              << "   F12 / ESC       : 保存截图(.bmp) / 退出程序\n"
              << "==========================================================\n";
}

int main(int argc, char* argv[]) {
    bool captureDemo = false;
    std::string customModelArg;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--capture") captureDemo = true;
        else customModelArg = arg;
    }

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    AppState app;
    app.resetAll();
    // 三个动态彩色光源（参考本科 task 3 的红/绿/蓝三色环绕光源设置）
    app.pointLights[0] = {true, { 0.00f,  0.15f,  1.25f}, { 0.0f, 1.0f, 0.0f}, {}, {1.00f, 0.22f, 0.18f}, 1.45f};
    app.pointLights[1] = {true, { 0.92f,  0.10f, -0.82f}, { 1.0f, 1.0f, 1.0f}, {}, {0.20f, 1.00f, 0.28f}, 1.45f};
    app.pointLights[2] = {true, {-0.88f, -0.05f, -0.80f}, {-1.0f, 1.0f, 1.0f}, {}, {0.24f, 0.45f, 1.00f}, 1.65f};
    updatePointLights(app);

    GLFWwindow* window = glfwCreateWindow(app.width, app.height, "OpenGL HW3 - 3D Model Viewer", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetWindowUserPointer(window, &app);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_pos_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    unsigned int modelProg    = createShaderProgram(modelVertexShaderSrc, modelFragmentShaderSrc);
    unsigned int emissiveProg = createShaderProgram(emissiveVertexShaderSrc, emissiveFragmentShaderSrc);

    // 加载三维模型（支持 OBJ / STL，默认加载本科 task 3 的 diablo3_pose 小怪兽模型）
    std::map<std::string, unsigned int> texCache;
    Model heroModel, roomModel;
    std::array<Model, 3> lightCubes;

    std::string heroPath = customModelArg.empty()
        ? resolveAssetPath("models/diablo3_pose/diablo3_pose.obj")
        : customModelArg;

    auto endsWithIgnoreCase = [](const std::string& s, const std::string& suf) {
        if (s.size() < suf.size()) return false;
        for (size_t i = 0; i < suf.size(); ++i) {
            char a = static_cast<char>(std::tolower(static_cast<unsigned char>(s[s.size() - suf.size() + i])));
            char b = static_cast<char>(std::tolower(static_cast<unsigned char>(suf[i])));
            if (a != b) return false;
        }
        return true;
    };

    bool loadedHero = endsWithIgnoreCase(heroPath, ".stl")
        ? loadSTLModel(heroPath, heroModel)
        : loadOBJModel(heroPath, heroModel, texCache);

    if (!loadedHero) {
        std::cerr << "[Fatal] Failed to load model: " << heroPath << std::endl;
        glfwTerminate();
        return -1;
    }
    heroModel.useObjectSpaceNormalMap = (heroPath.find("diablo3_pose") != std::string::npos);

    // 自动归一化外部未知模型尺寸；默认 diablo3_pose 本身已在 [-1, 1] 规范空间
    float heroAutoScale = customModelArg.empty() ? 1.0f : (1.15f / heroModel.radius);

    loadOBJModel(resolveAssetPath("models/floor.obj"),       roomModel,     texCache);
    loadOBJModel(resolveAssetPath("models/light_red.obj"),   lightCubes[0], texCache);
    loadOBJModel(resolveAssetPath("models/light_green.obj"), lightCubes[1], texCache);
    loadOBJModel(resolveAssetPath("models/light_blue.obj"),  lightCubes[2], texCache);

    std::cout << "[Model] Loaded: " << heroPath
              << " | Triangles: " << heroModel.totalTriangles
              << " | Materials: " << heroModel.materials.size() << std::endl;
    printHelp();
    app.updateWindowTitle(window);

    // 自动截屏模式：依次渲染 4 组典型视角并保存为 BMP 供实验报告使用
    if (captureDemo) {
        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        app.width = fbW;
        app.height = fbH;
        glViewport(0, 0, fbW, fbH);

        auto snap = [&](const std::string& outFile) {
            updatePointLights(app);
            renderFrame(app, modelProg, emissiveProg, heroModel, roomModel, lightCubes, heroAutoScale);
            glFinish();
            saveFramebufferBMP(outFile, fbW, fbH);
            glfwSwapBuffers(window);
            glfwPollEvents();
            std::cout << "[Capture] Saved " << outFile << std::endl;
        };

        // 图 1：默认多光源 Blinn-Phong 渲染总览（暖白主光 + 红绿蓝三色点光源）
        app.resetAll();
        app.lightSimTime = 0.65f;
        app.spotMode = false;
        app.dirLightEnabled = true;
        snap("capture_overview.bmp");

        // 图 2：多光源聚光灯（Spotlight）模式（红/绿/蓝三色聚光锥交汇）
        app.spotMode = true;
        app.lightSimTime = 1.45f;
        snap("capture_spotlight.bmp");

        // 图 3：模式 1 — 以模型为中心的平移、旋转和缩放
        app.spotMode = false;
        app.lightSimTime = 0.65f;
        app.viewMode = ViewMode::ModelCentered;
        app.modelPos = {-0.38f, 0.14f, 0.25f};
        app.modelYaw = -0.82f;
        app.modelPitch = 0.22f;
        app.modelScale = 0.78f;
        snap("capture_model_transform.bmp");

        // 图 4：模式 2 — 以视点为中心的场景漫游（进入展厅近距离仰视侧观）
        app.resetAll();
        app.viewMode = ViewMode::CameraRoam;
        app.camPos = {-1.10f, -0.35f, 1.35f};
        app.camYaw = -48.0f;
        app.camPitch = 15.0f;
        app.camFovDeg = 52.0f;
        app.lightSimTime = 2.15f;
        snap("capture_camera_roam.bmp");
    } else {
        double lastTime = glfwGetTime();
        double titleTimer = 0.0;
        while (!glfwWindowShouldClose(window)) {
            double now = glfwGetTime();
            float dt = std::min(static_cast<float>(now - lastTime), 0.1f);
            lastTime = now;

            processContinuousInput(window, app, dt);
            if (app.lightsOrbiting) {
                app.lightSimTime += dt;
            }
            updatePointLights(app);

            renderFrame(app, modelProg, emissiveProg, heroModel, roomModel, lightCubes, heroAutoScale);

            titleTimer += dt;
            if (titleTimer > 0.15) {
                app.updateWindowTitle(window);
                titleTimer = 0.0;
            }

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    // 释放资源
    heroModel.release();
    roomModel.release();
    for (auto& lc : lightCubes) lc.release();
    for (auto& kv : texCache) {
        if (kv.second) glDeleteTextures(1, &kv.second);
    }
    glDeleteProgram(modelProg);
    glDeleteProgram(emissiveProg);
    glfwTerminate();
    return 0;
}
