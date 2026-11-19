#pragma once

#include "Renderer.h"
#include <CanvasPoint.h>
#include <array>
#include <vector>
#include <cstdint>

class RasterisationRenderer : public Renderer {
public:
    RasterisationRenderer(
        const std::vector<ModelTriangle> &triangles,
        const std::vector<std::array<glm::vec3, 3>> &vertexNormals
    );

    void draw(DrawingWindow &window) override;

private:
    const std::vector<ModelTriangle> &triangles;
    const std::vector<std::array<glm::vec3, 3>> &vertexNormals;
    std::vector<float> depthBuffer;
    std::vector<glm::vec3> boundsMin;
    std::vector<glm::vec3> boundsMax;

    CanvasPoint projectVertex(const glm::vec3 &vertex) const;

    bool surfaceIsLit(
        const glm::vec3 &point,
        const glm::vec3 &normal,
        size_t triangleIndex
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
        const Colour &colour,
        size_t triangleIndex
    );
};
