#pragma once
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
struct Vec {
    float x=0, y=0, z=0;
    Vec operator+(Vec b) const { return {x+b.x,y+b.y,z+b.z}; }
    Vec operator-(Vec b) const { return {x-b.x,y-b.y,z-b.z}; }
    Vec operator*(float s) const { return {x*s,y*s,z*s}; }
    float length() const { return std::sqrt(x*x+y*y+z*z); }
    Vec unit() const { float l=length(); return l>0 ? *this*(1/l) : Vec{}; }
};
Vec cross(Vec a, Vec b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
struct Material { Vec color{.72f,.73f,.75f}, emission; };
struct Vertex { Vec p, n; Material mat; };
struct Mesh { std::vector<Vertex> vertices; Vec half; };

Vec readVec(std::istream& in) {
    Vec v;
    if (!(in>>v.x>>v.y>>v.z)) throw std::runtime_error("Malformed vector");
    return v;
}
std::string rest(std::istream& s) {
    std::string name;
    std::getline(s>>std::ws,name);
    name.erase(name.find_last_not_of(" \t\r")+1);
    return name;
}
void loadMaterials(const fs::path& path, std::map<std::string, Material>& library) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot read MTL: " + path.u8string());
    Material* m=nullptr;
    std::string line, key;
    while (std::getline(in,line)) {
        std::istringstream s(line.substr(0,line.find('#')));
        if (!(s>>key)) continue;
        if (key=="newmtl") m=&library[rest(s)];
        else if (m && key=="Kd") m->color=readVec(s);
        else if (m && key=="Ke") m->emission=readVec(s);
    }
}

// OBJ indices start at one. A negative index counts from the most recent entry.
Vec lookup(const std::vector<Vec>& values, const std::string& token) {
    size_t used;
    long long i=std::stoll(token,&used), count=static_cast<long long>(values.size());
    if (used!=token.size() || !i || i>count || i < -count)
        throw std::runtime_error("Invalid OBJ index: " + token);
    return values[i>0 ? i-1 : count+i];
}
Mesh loadObj(const fs::path& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open OBJ: " + path.u8string());
    std::map<std::string,Material> library;
    Material material;
    Mesh mesh;
    std::vector<Vec> points, normals;
    std::vector<Vertex> face;
    std::string line, key, token;
    while (std::getline(in,line)) {
        std::istringstream s(line.substr(0,line.find('#')));
        if (!(s>>key)) continue;
        if (key=="mtllib") loadMaterials(path.parent_path()/fs::u8path(rest(s)),library);
        else if (key=="usemtl") material=library[rest(s)];
        else if (key=="v") points.push_back(readVec(s));
        else if (key=="vn") normals.push_back(readVec(s).unit());
        else if (key=="f") {
            face.clear();
            while (s>>token) {
                // Accept v, v/vt, v//vn and v/vt/vn. Only Kd/Ke are used, not UV maps.
                auto first=token.find('/'), last=token.rfind('/');
                Vec p=lookup(points,token.substr(0,first)), n{};
                if (first!=last && last+1<token.size()) n=lookup(normals,token.substr(last+1));
                face.push_back({p,n,material});
            }
            if (face.size()<3) throw std::runtime_error("Incomplete OBJ face");
            // Fan triangulation for convex faces. Keep hard edges when normals are absent.
            for (size_t i=2;i<face.size();++i) {
                Vertex tri[]={face[0],face[i-1],face[i]};
                Vec n=cross(tri[1].p-tri[0].p,tri[2].p-tri[0].p).unit();
                if (!n.length()) continue;
                for (Vertex v : tri) {
                    if (!v.n.length()) v.n=n;
                    mesh.vertices.push_back(v);
                }
            }
        }
    }
    if (mesh.vertices.empty()) throw std::runtime_error("No valid triangles in OBJ");
    Vec lo=mesh.vertices.front().p, hi=lo;
    for (const auto& v : mesh.vertices) {
        lo={std::min(lo.x,v.p.x),std::min(lo.y,v.p.y),std::min(lo.z,v.p.z)};
        hi={std::max(hi.x,v.p.x),std::max(hi.y,v.p.y),std::max(hi.z,v.p.z)};
    }
    Vec center=(lo+hi)*.5f, span=hi-lo;
    float scale=2/std::max({span.x,span.y,span.z});
    mesh.half=span*(.5f*scale);
    for (auto& v : mesh.vertices) v.p=(v.p-center)*scale;
    return mesh;
}
