#include "OBJLoader.h"

#include <TexturePoint.h>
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

int toColourComponent(float value) {
    value = std::max(0.0f, std::min(1.0f, value));
    return static_cast<int>(std::round(value * 255.0f));
}

int parseIndexedValue(
    const std::string &token,
    int slot,
    int count
) {
    std::vector<std::string> parts;
    std::string current;

    for (char character : token) {
        if (character == '/') {
            parts.push_back(current);
            current.clear();
        }
        else {
            current.push_back(character);
        }
    }
    parts.push_back(current);

    if (slot >= static_cast<int>(parts.size()) || parts[slot].empty()) {
        return -1;
    }

    int index = std::stoi(parts[slot]);

    if (index == 0) {
        throw std::runtime_error("OBJ indices cannot be zero: " + token);
    }

    int resolved = index > 0 ? index - 1 : count + index;

    if (resolved < 0 || resolved >= count) {
        throw std::runtime_error("OBJ index out of range: " + token);
    }

    return resolved;
}

struct Material {
    Colour colour;
    int texture;
};

std::unordered_map<std::string, Material> loadMTL(
    const std::string &filename,
    std::vector<TextureMap> &textures
) {
    std::unordered_map<std::string, Material> materials;
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Unable to open MTL file: " + filename);
    }

    std::string directory = getDirectory(filename);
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

            materials[currentMaterial] = Material{
                Colour(currentMaterial, 220, 220, 220),
                -1
            };
        }
        else if (prefix == "Kd" && !currentMaterial.empty()) {
            float red, green, blue;

            if (!(stream >> red >> green >> blue)) {
                throw std::runtime_error(
                    "Invalid diffuse colour in: " + filename
                );
            }

            materials[currentMaterial].colour = Colour(
                currentMaterial,
                toColourComponent(red),
                toColourComponent(green),
                toColourComponent(blue)
            );
        }
        else if (prefix == "map_Kd") {
            std::string textureFile;
            stream >> textureFile;

            if (currentMaterial.empty()) {
                currentMaterial = "textured";
                materials[currentMaterial] = Material{
                    Colour(currentMaterial, 255, 255, 255),
                    -1
                };
            }

            textures.emplace_back(directory + textureFile);
            materials[currentMaterial].texture =
                static_cast<int>(textures.size()) - 1;
        }
    }

    std::cout << "Loaded MTL: " << filename << std::endl;
    std::cout << "Materials: " << materials.size() << std::endl;

    return materials;
}

}

LoadedObject loadObject(const std::string &filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Unable to open OBJ file: " + filename);
    }

    LoadedObject object;
    std::vector<glm::vec3> vertices;
    std::vector<TexturePoint> textureCoordinates;

    std::unordered_map<std::string, Material> materials;

    Colour defaultColour("default", 220, 220, 220);
    Colour currentColour = defaultColour;
    int activeTexture = -1;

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
                    directory + materialFile,
                    object.textures
                );

                for (const auto &material : loadedMaterials) {
                    materials[material.first] = material.second;

                    if (activeTexture < 0) {
                        activeTexture = material.second.texture;
                    }
                }
            }
        }

        else if (prefix == "usemtl") {
            std::string materialName;
            stream >> materialName;

            auto it = materials.find(materialName);

            if (it != materials.end()) {
                currentColour = it->second.colour;
                activeTexture = it->second.texture;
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

        else if (prefix == "vt") {
            float u, v;

            if (!(stream >> u >> v)) {
                throw std::runtime_error(
                    "Invalid texture coordinate at line " +
                    std::to_string(lineNumber)
                );
            }

            textureCoordinates.emplace_back(u, v);
        }

        else if (prefix == "f") {
            std::vector<int> faceIndices;
            std::vector<int> textureIndices;
            std::string token;

            while (stream >> token) {
                if (token[0] == '#') {
                    break;
                }

                faceIndices.push_back(parseIndexedValue(
                    token,
                    0,
                    static_cast<int>(vertices.size())
                ));
                textureIndices.push_back(parseIndexedValue(
                    token,
                    1,
                    static_cast<int>(textureCoordinates.size())
                ));
            }

            if (faceIndices.size() < 3) {
                throw std::runtime_error(
                    "Invalid face at line " +
                    std::to_string(lineNumber)
                );
            }

            for (size_t i = 1; i + 1 < faceIndices.size(); ++i) {
                ModelTriangle triangle(
                    vertices[faceIndices[0]],
                    vertices[faceIndices[i]],
                    vertices[faceIndices[i + 1]],
                    currentColour
                );
                const int corners[3] = {
                    textureIndices[0],
                    textureIndices[i],
                    textureIndices[i + 1]
                };
                bool textured = activeTexture >= 0;

                for (int corner = 0; corner < 3; ++corner) {
                    if (corners[corner] < 0) {
                        textured = false;
                        triangle.texturePoints[corner] = TexturePoint(-1.0f, -1.0f);
                    }
                    else {
                        triangle.texturePoints[corner] =
                            textureCoordinates[corners[corner]];
                    }
                }

                object.triangles.push_back(triangle);
                object.textureIds.push_back(textured ? activeTexture : -1);
            }
        }
    }

    std::cout << "Loaded OBJ: " << filename << std::endl;
    std::cout << "Vertices: " << vertices.size() << std::endl;
    std::cout << "Triangles: " << object.triangles.size() << std::endl;

    return object;
}

std::vector<ModelTriangle> loadOBJ(const std::string &filename) {
    return loadObject(filename).triangles;
}