#pragma once

#include "Renderer.h"
#include <CanvasPoint.h>
#include <vector>
#include <cstdint>

class WireframeRenderer : public Renderer {
public:
    explicit WireframeRenderer(const std::vector<ModelTriangle> &triangles);

    void draw(DrawingWindow &window) override;

private:
    const std::vector<ModelTriangle> &triangles;

    CanvasPoint projectVertex(const glm::vec3 &vertex) const;

    void drawLine(
        DrawingWindow &window,
        const CanvasPoint &start,
        const CanvasPoint &end,
        uint32_t colour
    );
};