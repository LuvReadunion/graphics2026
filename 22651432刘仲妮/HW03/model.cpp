#include "model.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <algorithm>
#include <iostream>
#include <cmath>

using namespace std;
using glm::vec3;

bool readModel(const string& file, vector<Vertex>& vertices)
{
    Assimp::Importer importer;
    // 把各部分的局部变换提前应用到顶点上，防止零件位置不对。
    const aiScene* scene = importer.ReadFile(file, aiProcess_Triangulate |
        aiProcess_FindInvalidData | aiProcess_GenNormals | aiProcess_PreTransformVertices);

    if (!scene || !scene->HasMeshes()) {
        cerr << "读模型失败 " << file << "  " << importer.GetErrorString() << endl;
        return false;
    }

    vertices.clear();
    for (unsigned i = 0; i < scene->mNumMeshes; i++) {
        aiMesh* mesh = scene->mMeshes[i];
        if (!mesh->HasNormals()) continue;
        aiMaterial* mat = scene->mMaterials[mesh->mMaterialIndex];
        aiColor3D kd(0.74f, 0.78f, 0.82f), ke(0, 0, 0);
        mat->Get(AI_MATKEY_COLOR_DIFFUSE, kd);
        mat->Get(AI_MATKEY_COLOR_EMISSIVE, ke);

        for (unsigned j = 0; j < mesh->mNumFaces; j++) {
            const aiFace& face = mesh->mFaces[j];
            if (face.mNumIndices != 3) continue;

            // 每三个顶点组成一个三角形，后面直接用 glDrawArrays 画。
            for (int k = 0; k < 3; k++) {
                unsigned id = face.mIndices[k];
                const auto& p = mesh->mVertices[id];
                const auto& n = mesh->mNormals[id];
                vec3 color(kd.r, kd.g, kd.b);
                if (mesh->HasVertexColors(0)) {
                    const auto& c = mesh->mColors[0][id];
                    color *= vec3(c.r, c.g, c.b);
                }
                vertices.push_back({vec3(p.x, p.y, p.z), vec3(n.x, n.y, n.z),
                                    color, vec3(ke.r, ke.g, ke.b)});
            }
        }
    }
    if (vertices.empty()) {
        cerr << "模型里没有三角形" << endl;
        return false;
    }

    // 用包围盒的中心当旋转中心，再把最远的顶点缩放到距离 1 的地方。
    vec3 low = vertices[0].pos, high = low;
    for (const Vertex& v : vertices) {
        low = glm::min(low, v.pos);
        high = glm::max(high, v.pos);
    }
    vec3 center = (low + high) * 0.5f;
    float radius = 0;
    for (const Vertex& v : vertices)
        radius = max(radius, glm::length(v.pos - center));

    if (radius <= 0 || !isfinite(radius)) {
        cerr << "模型尺寸无效" << endl;
        return false;
    }
    for (Vertex& v : vertices)
        v.pos = (v.pos - center) / radius;
    return true;
}
