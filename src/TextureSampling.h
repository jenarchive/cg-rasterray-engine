#pragma once

#include <TextureMap.h>
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>

inline glm::vec3 textureRGB(uint32_t pixel) {
    return glm::vec3((pixel >> 16) & 255u, (pixel >> 8) & 255u, pixel & 255u) / 255.0f;
}

inline glm::vec3 bilinearTexture(const TextureMap &texture, float u, float v, bool wrapU = false) {
    if (texture.width == 0 || texture.height == 0 || texture.pixels.empty()) return glm::vec3(0.0f);
    u = wrapU ? u - std::floor(u) : std::max(0.0f, std::min(1.0f, u));
    v = std::max(0.0f, std::min(1.0f, v));
    const float x = u * static_cast<float>(wrapU ? texture.width : texture.width - 1);
    const float y = (1.0f - v) * static_cast<float>(texture.height - 1);
    const size_t x0 = static_cast<size_t>(std::floor(x)) % texture.width;
    const size_t x1 = wrapU ? (x0 + 1) % texture.width : std::min(x0 + 1, texture.width - 1);
    const size_t y0 = static_cast<size_t>(std::floor(y));
    const size_t y1 = std::min(y0 + 1, texture.height - 1);
    const float tx = x - std::floor(x), ty = y - std::floor(y);
    return glm::mix(glm::mix(textureRGB(texture.pixels[y0 * texture.width + x0]),
                             textureRGB(texture.pixels[y0 * texture.width + x1]), tx),
                    glm::mix(textureRGB(texture.pixels[y1 * texture.width + x0]),
                             textureRGB(texture.pixels[y1 * texture.width + x1]), tx), ty);
}
