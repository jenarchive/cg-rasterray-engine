#include "RasterisationRenderer.h"

#include <Utils.h>
#include <algorithm>
#include <cmath>
#include <limits>

extern glm::vec3 cameraPosition;
extern glm::mat3 cameraOrientation;

namespace {

uint32_t packColour(const Colour &colour) {
    int red = std::max(0, std::min(255, colour.red));
    int green = std::max(0, std::min(255, colour.green));
    int blue = std::max(0, std::min(255, colour.blue));

    return (255u << 24) |
           (static_cast<uint32_t>(red) << 16) |
           (static_cast<uint32_t>(green) << 8) |
           static_cast<uint32_t>(blue);
}

bool isProjected(const CanvasPoint &point) {
    return std::isfinite(point.x) &&
           std::isfinite(point.y) &&
           point.depth > 0.01f;
}

}

RasterisationRenderer::RasterisationRenderer(
    const std::vector<ModelTriangle> &triangles
) : triangles(triangles) {}

CanvasPoint RasterisationRenderer::projectVertex(
    const glm::vec3 &vertex
) const {
    glm::vec3 relativePosition = vertex - cameraPosition;
    glm::vec3 cameraSpace = glm::transpose(cameraOrientation) * relativePosition;

    const float focalLength = 2.0f;
    const float scale = 100.0f;

    float depth = -cameraSpace.z;

    if (depth <= 0.01f) {
        return CanvasPoint(-1, -1, -1);
    }

    float x = (focalLength * cameraSpace.x / depth) * scale + WIDTH / 2.0f;
    float y = -(focalLength * cameraSpace.y / depth) * scale + HEIGHT / 2.0f;

    return CanvasPoint(x, y, depth);
}

void RasterisationRenderer::drawFilledTriangle(
    DrawingWindow &window,
    const CanvasPoint &p0,
    const CanvasPoint &p1,
    const CanvasPoint &p2,
    uint32_t colour
) {
    float signedArea =
        (p1.x - p0.x) * (p2.y - p0.y) -
        (p2.x - p0.x) * (p1.y - p0.y);

    if (std::abs(signedArea) < 0.01f) {
        return;
    }

    int minX = static_cast<int>(std::floor(std::min(p0.x, std::min(p1.x, p2.x))));
    int maxX = static_cast<int>(std::ceil(std::max(p0.x, std::max(p1.x, p2.x))));
    int minY = static_cast<int>(std::floor(std::min(p0.y, std::min(p1.y, p2.y))));
    int maxY = static_cast<int>(std::ceil(std::max(p0.y, std::max(p1.y, p2.y))));

    minX = std::max(0, minX);
    minY = std::max(0, minY);
    maxX = std::min(static_cast<int>(window.width) - 1, maxX);
    maxY = std::min(static_cast<int>(window.height) - 1, maxY);

    const float edgeTolerance = -0.0001f;

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            glm::vec2 sample(
                static_cast<float>(x) + 0.5f,
                static_cast<float>(y) + 0.5f
            );

            glm::vec3 barycentric = convertToBarycentricCoordinates(
                glm::vec2(p0.x, p0.y),
                glm::vec2(p1.x, p1.y),
                glm::vec2(p2.x, p2.y),
                sample
            );

            float weight1 = barycentric.x;
            float weight2 = barycentric.y;
            float weight0 = barycentric.z;

            if (weight0 < edgeTolerance ||
                weight1 < edgeTolerance ||
                weight2 < edgeTolerance) {
                continue;
            }

            float inverseDepth =
                weight0 / p0.depth +
                weight1 / p1.depth +
                weight2 / p2.depth;

            if (!(inverseDepth > 0.0f) || !std::isfinite(inverseDepth)) {
                continue;
            }

            float depth = 1.0f / inverseDepth;
            size_t index =
                static_cast<size_t>(y) * window.width +
                static_cast<size_t>(x);

            if (depth < depthBuffer[index]) {
                depthBuffer[index] = depth;
                window.setPixelColour(
                    static_cast<size_t>(x),
                    static_cast<size_t>(y),
                    colour
                );
            }
        }
    }
}

void RasterisationRenderer::draw(DrawingWindow &window) {
    window.clearPixels();
    depthBuffer.assign(
        window.width * window.height,
        std::numeric_limits<float>::infinity()
    );

    for (const ModelTriangle &triangle : triangles) {
        CanvasPoint p0 = projectVertex(triangle.vertices[0]);
        CanvasPoint p1 = projectVertex(triangle.vertices[1]);
        CanvasPoint p2 = projectVertex(triangle.vertices[2]);

        if (!isProjected(p0) || !isProjected(p1) || !isProjected(p2)) {
            continue;
        }

        drawFilledTriangle(
            window,
            p0,
            p1,
            p2,
            packColour(triangle.colour)
        );
    }
}
