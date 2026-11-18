#include "OBJLoader.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include <algorithm>
#include <cmath>

namespace {

std::string getDirectory(const std::string &filename) {
    size_t position = filename.find_last_of("/\\");

    if (position == std::string::npos) {
        return "";
    }

    return filename.substr(0, position + 1);
}

int parseVertexIndex(const std::string &token, int vertexCount) {
    size_t slash = token.find('/');
    std::string indexText = token.substr(0, slash);

    if (indexText.empty()) {
        throw std::runtime_error("Missing vertex index: " + token);
    }

    int index = std::stoi(indexText);

    if (index == 0) {
        throw std::runtime_error("OBJ vertex indices cannot be zero");
    }

    int resolved = index > 0
        ? index - 1
        : vertexCount + index;

    if (resolved < 0 || resolved >= vertexCount) {
        throw std::runtime_error("OBJ vertex index out of range: " + token);
    }

    return resolved;
}

int toColourComponent(float value) {
    value = std::max(0.0f, std::min(1.0f, value));
    return static_cast<int>(std::round(value * 255.0f));
}

std::unordered_map<std::string, Colour> loadMTL(
    const std::string &filename
) {
    std::unordered_map<std::string, Colour> materials;

    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Unable to open MTL file: " + filename);
    }

    std::string line;
    std::string currentMaterial;

    while (std::getline(file, line)) {
        std::istringstream stream(line);
        std::string prefix;

        if (!(stream >> prefix)) {
            continue;
        }

        if (prefix == "newmtl") {
            stream >> currentMaterial;

            if (currentMaterial.empty()) {
                throw std::runtime_error("Invalid material name");
            }

            materials[currentMaterial] = Colour(
                currentMaterial, 220, 220, 220
            );
        }

        else if (prefix == "Kd" && !currentMaterial.empty()) {
            float r, g, b;

            if (!(stream >> r >> g >> b)) {
                throw std::runtime_error(
                    "Invalid diffuse colour in: " + filename
                );
            }

            materials[currentMaterial] = Colour(
                currentMaterial,
                toColourComponent(r),
                toColourComponent(g),
                toColourComponent(b)
            );
        }
    }

    std::cout << "Loaded MTL: " << filename << std::endl;
    std::cout << "Materials: " << materials.size() << std::endl;

    return materials;
}

}

std::vector<ModelTriangle> loadOBJ(const std::string &filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Unable to open OBJ file: " + filename);
    }

    std::vector<glm::vec3> vertices;
    std::vector<ModelTriangle> triangles;

    std::unordered_map<std::string, Colour> materials;

    Colour defaultColour("default", 220, 220, 220);
    Colour currentColour = defaultColour;

    std::string directory = getDirectory(filename);
    std::string line;

    size_t lineNumber = 0;

    while (std::getline(file, line)) {
        ++lineNumber;

        std::istringstream stream(line);
        std::string prefix;

        if (!(stream >> prefix)) {
            continue;
        }

        if (prefix[0] == '#') {
            continue;
        }

        if (prefix == "mtllib") {
            std::string materialFile;

            while (stream >> materialFile) {
                if (materialFile[0] == '#') {
                    break;
                }

                auto loadedMaterials = loadMTL(
                    directory + materialFile
                );

                materials.insert(
                    loadedMaterials.begin(),
                    loadedMaterials.end()
                );
            }
        }

        else if (prefix == "usemtl") {
            std::string materialName;
            stream >> materialName;

            auto it = materials.find(materialName);

            if (it != materials.end()) {
                currentColour = it->second;
            }
            else {
                std::cerr
                    << "Warning: Unknown material: "
                    << materialName
                    << std::endl;

                currentColour = defaultColour;
            }
        }

        else if (prefix == "v") {
            float x, y, z;

            if (!(stream >> x >> y >> z)) {
                throw std::runtime_error(
                    "Invalid vertex at line " +
                    std::to_string(lineNumber)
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
                    parseVertexIndex(
                        token,
                        static_cast<int>(vertices.size())
                    )
                );
            }

            if (faceIndices.size() < 3) {
                throw std::runtime_error(
                    "Invalid face at line " +
                    std::to_string(lineNumber)
                );
            }

            for (size_t i = 1; i + 1 < faceIndices.size(); ++i) {
                const glm::vec3 &v0 = vertices[faceIndices[0]];
                const glm::vec3 &v1 = vertices[faceIndices[i]];
                const glm::vec3 &v2 = vertices[faceIndices[i + 1]];

                triangles.emplace_back(
                    v0,
                    v1,
                    v2,
                    currentColour
                );
            }
        }
    }

    std::cout << "Loaded OBJ: " << filename << std::endl;
    std::cout << "Vertices: " << vertices.size() << std::endl;
    std::cout << "Triangles: " << triangles.size() << std::endl;

    return triangles;
}