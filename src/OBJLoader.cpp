#include "OBJLoader.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>

namespace {

int parseVertexIndex(const std::string &token, int vertexCount) {
    const size_t slash = token.find('/');
    const std::string indexText = token.substr(0, slash);

    if (indexText.empty()) {
        throw std::runtime_error("Missing vertex index: " + token);
    }

    const int index = std::stoi(indexText);

    if (index == 0) {
        throw std::runtime_error("OBJ vertex indices cannot be zero");
    }

    const int resolved = index > 0
        ? index - 1
        : vertexCount + index;

    if (resolved < 0 || resolved >= vertexCount) {
        throw std::runtime_error("OBJ vertex index out of range: " + token);
    }

    return resolved;
}

} // namespace

std::vector<ModelTriangle> loadOBJ(const std::string &filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Unable to open OBJ file: " + filename);
    }

    std::vector<glm::vec3> vertices;
    std::vector<ModelTriangle> triangles;

    const Colour defaultColour("default", 220, 220, 220);

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(file, line)) {
        ++lineNumber;

        std::istringstream stream(line);
        std::string prefix;

        if (!(stream >> prefix)) {
            continue;
        }

        if (prefix == "#") {
            continue;
        }

        if (prefix == "v") {
            float x, y, z;

            if (!(stream >> x >> y >> z)) {
                throw std::runtime_error(
                    "Invalid vertex at line " + std::to_string(lineNumber)
                );
            }

            vertices.emplace_back(x, y, z);
        }

        else if (prefix == "f") {
            std::vector<int> faceIndices;
            std::string token;

            while (stream >> token) {
                if (token[0] == '#') {
                    break;
                }

                faceIndices.push_back(
                    parseVertexIndex(token, static_cast<int>(vertices.size()))
                );
            }

            if (faceIndices.size() < 3) {
                throw std::runtime_error(
                    "Invalid face at line " + std::to_string(lineNumber)
                );
            }

            for (size_t i = 1; i + 1 < faceIndices.size(); ++i) {
                const glm::vec3 &v0 = vertices[faceIndices[0]];
                const glm::vec3 &v1 = vertices[faceIndices[i]];
                const glm::vec3 &v2 = vertices[faceIndices[i + 1]];

                triangles.emplace_back(v0, v1, v2, defaultColour);
            }
        }
    }

    std::cout << "Loaded OBJ: " << filename << std::endl;
    std::cout << "Vertices: " << vertices.size() << std::endl;
    std::cout << "Triangles: " << triangles.size() << std::endl;

    return triangles;
}
