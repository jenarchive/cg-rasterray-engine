#include "WireframeRenderer.h"

#include <algorithm>
#include <cmath>

extern glm::vec3 cameraPosition;
extern glm::mat3 cameraOrientation;

WireframeRenderer::WireframeRenderer(
    const std::vector<ModelTriangle> &triangles
) : triangles(triangles) {}

CanvasPoint WireframeRenderer::projectVertex(
    const glm::vec3 &vertex
) const {
    glm::vec3 relativePosition = vertex - cameraPosition;
    glm::vec3 cameraSpace = glm::transpose(cameraOrientation) * relativePosition;

    const float focalLength = 2.0f;
    const float scale = WIDTH * 0.34f;

    float depth = -cameraSpace.z;

    if (depth <= 0.01f) {
        return CanvasPoint(-1, -1, -1);
    }

    float x = (focalLength * cameraSpace.x / depth) * scale + WIDTH / 2.0f;
    float y = -(focalLength * cameraSpace.y / depth) * scale + HEIGHT / 2.0f;

    return CanvasPoint(x, y, depth);
}

void WireframeRenderer::drawLine(
    DrawingWindow &window,
    const CanvasPoint &start,
    const CanvasPoint &end,
    uint32_t colour
) {
    float dx = end.x - start.x;
    float dy = end.y - start.y;

    int steps = static_cast<int>(
        std::max(std::abs(dx), std::abs(dy))
    );

    if (steps == 0) {
        int x = static_cast<int>(std::round(start.x));
        int y = static_cast<int>(std::round(start.y));

        if (x >= 0 && x < static_cast<int>(window.width) &&
            y >= 0 && y < static_cast<int>(window.height)) {
            window.setPixelColour(x, y, colour);
        }

        return;
    }

    for (int i = 0; i <= steps; ++i) {
        float t = static_cast<float>(i) / steps;

        int x = static_cast<int>(
            std::round(start.x + t * dx)
        );

        int y = static_cast<int>(
            std::round(start.y + t * dy)
        );

        if (x >= 0 && x < static_cast<int>(window.width) &&
            y >= 0 && y < static_cast<int>(window.height)) {
            window.setPixelColour(x, y, colour);
        }
    }
}

void WireframeRenderer::draw(DrawingWindow &window) {
    window.clearPixels();

    const uint32_t white = 0xFFFFFFFF;

    for (const ModelTriangle &triangle : triangles) {
        CanvasPoint p0 = projectVertex(triangle.vertices[0]);
        CanvasPoint p1 = projectVertex(triangle.vertices[1]);
        CanvasPoint p2 = projectVertex(triangle.vertices[2]);

        if (p0.depth <= 0 || p1.depth <= 0 || p2.depth <= 0) {
            continue;
        }

        drawLine(window, p0, p1, white);
        drawLine(window, p1, p2, white);
        drawLine(window, p2, p0, white);
    }
}