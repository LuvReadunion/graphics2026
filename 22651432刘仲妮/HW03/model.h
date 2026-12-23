#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec3 color;
    glm::vec3 emission;
};

bool readModel(const std::string& file, std::vector<Vertex>& vertices);
