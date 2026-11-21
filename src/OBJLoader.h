#pragma once

#include <string>
#include <vector>
#include <ModelTriangle.h>
#include <TextureMap.h>

struct LoadedObject {
    std::vector<ModelTriangle> triangles;
    std::vector<int> textureIds;
    std::vector<TextureMap> textures;
};

LoadedObject loadObject(const std::string &filename);
std::vector<ModelTriangle> loadOBJ(const std::string &filename);
