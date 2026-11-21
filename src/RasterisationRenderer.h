#pragma once

#include "Renderer.h"
#include <CanvasPoint.h>
#include <TextureMap.h>
#include <TexturePoint.h>
#include <array>
#include <vector>
#include <cstdint>

class RasterisationRenderer : public Renderer {
public:
    RasterisationRenderer(
        const std::vector<ModelTriangle> &triangles,
        const std::vector<std::array<glm::vec3, 3>> &vertexNormals,
        const std::vector<int> &textureIds,
        const std::vector<TextureMap> &textures
    );

    void draw(DrawingWindow &window) override;

private:
    const std::vector<ModelTriangle> &triangles;
    const std::vector<std::array<glm::vec3, 3>> &vertexNormals;
    const std::vector<int> &textureIds;
    const std::vector<TextureMap> &textures;
    std::vector<float> depthBuffer;
    std::vector<glm::vec3> boundsMin;
    std::vector<glm::vec3> boundsMax;

    CanvasPoint projectVertex(const glm::vec3 &vertex) const;

    bool surfaceIsLit(
        const glm::vec3 &point,
        const glm::vec3 &normal,
        size_t triangleIndex,
        const glm::vec3 &lamp
    ) const;

    uint32_t litColour(
        const glm::vec3 &point,
        const glm::vec3 &normal,
        const Colour &colour,
        size_t triangleIndex
    ) const;

    void drawFilledTriangle(
        DrawingWindow &window,
        const CanvasPoint &p0,
        const CanvasPoint &p1,
        const CanvasPoint &p2,
        const glm::vec3 &v0,
        const glm::vec3 &v1,
        const glm::vec3 &v2,
        const glm::vec3 &n0,
        const glm::vec3 &n1,
        const glm::vec3 &n2,
        const TexturePoint &t0,
        const TexturePoint &t1,
        const TexturePoint &t2,
        int textureId,
        const Colour &colour,
        size_t triangleIndex
    );
};
