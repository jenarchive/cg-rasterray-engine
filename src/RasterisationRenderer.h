#pragma once

#include "Renderer.h"
#include <CanvasPoint.h>
#include <vector>
#include <cstdint>

class RasterisationRenderer : public Renderer {
public:
    explicit RasterisationRenderer(const std::vector<ModelTriangle> &triangles);

    void draw(DrawingWindow &window) override;

private:
    const std::vector<ModelTriangle> &triangles;
    std::vector<float> depthBuffer;

    CanvasPoint projectVertex(const glm::vec3 &vertex) const;

    void drawFilledTriangle(
        DrawingWindow &window,
        const CanvasPoint &p0,
        const CanvasPoint &p1,
        const CanvasPoint &p2,
        uint32_t colour
    );
};
