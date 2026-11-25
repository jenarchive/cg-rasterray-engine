#pragma once

#include <iostream>
#include <fstream>
#include <stdexcept>
#include <vector>
#include <cstdint>
#include "Utils.h"

class TextureMap {
public:
    size_t width = 0;
    size_t height = 0;
    std::vector<uint32_t> pixels;

    TextureMap();
    TextureMap(const std::string &filename);

    friend std::ostream &operator<<(
        std::ostream &os,
        const TextureMap &point
    );
};