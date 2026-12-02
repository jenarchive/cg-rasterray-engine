#include "RasterisationRenderer.h"
#include "TextureSampling.h"

#include <Utils.h>
#include <algorithm>
#include <cmath>
#include <limits>

extern glm::vec3 cameraPosition;
extern glm::mat3 cameraOrientation;
extern glm::vec3 lightPosition;
extern bool softShadows;

namespace {

uint32_t packChannels(int red, int green, int blue) {
    red = std::max(0, std::min(255, red));
    green = std::max(0, std::min(255, green));
    blue = std::max(0, std::min(255, blue));

    return (255u << 24) |
           (static_cast<uint32_t>(red) << 16) |
           (static_cast<uint32_t>(green) << 8) |
           static_cast<uint32_t>(blue);
}

bool rayMeetsBounds(
    const glm::vec3 &origin,
    const glm::vec3 &direction,
    const glm::vec3 &minimum,
    const glm::vec3 &maximum,
    float maximumDistance
) {
    float nearest = 0.0f;
    float farthest = maximumDistance;

    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(direction[axis]) < 0.000001f) {
            if (origin[axis] < minimum[axis] || origin[axis] > maximum[axis]) {
                return false;
            }
            continue;
        }

        float enter = (minimum[axis] - origin[axis]) / direction[axis];
        float exit = (maximum[axis] - origin[axis]) / direction[axis];

        if (enter > exit) {
            std::swap(enter, exit);
        }

        nearest = std::max(nearest, enter);
        farthest = std::min(farthest, exit);

        if (nearest > farthest) {
            return false;
        }
    }

    return true;
}

bool rayMeetsTriangle(
    const glm::vec3 &origin,
    const glm::vec3 &direction,
    const ModelTriangle &triangle,
    float maximumDistance
) {
    const float epsilon = 0.000001f;
    const glm::vec3 edge1 = triangle.vertices[1] - triangle.vertices[0];
    const glm::vec3 edge2 = triangle.vertices[2] - triangle.vertices[0];
    const glm::vec3 p = glm::cross(direction, edge2);
    const float determinant = glm::dot(edge1, p);

    if (std::abs(determinant) < epsilon) {
        return false;
    }

    const float inverseDeterminant = 1.0f / determinant;
    const glm::vec3 offset = origin - triangle.vertices[0];
    const float u = glm::dot(offset, p) * inverseDeterminant;

    if (u < 0.0f || u > 1.0f) {
        return false;
    }

    const glm::vec3 q = glm::cross(offset, edge1);
    const float v = glm::dot(direction, q) * inverseDeterminant;

    if (v < 0.0f || u + v > 1.0f) {
        return false;
    }

    const float distance = glm::dot(edge2, q) * inverseDeterminant;
    return distance > 0.001f && distance < maximumDistance;
}

bool isProjected(const CanvasPoint &point) {
    return std::isfinite(point.x) &&
           std::isfinite(point.y) &&
           point.depth > 0.01f;
}

}

RasterisationRenderer::RasterisationRenderer(
    const std::vector<ModelTriangle> &triangles,
    const std::vector<std::array<glm::vec3, 3>> &vertexNormals,
    const std::vector<int> &textureIds,
    const std::vector<TextureMap> &textures
) : triangles(triangles),
    vertexNormals(vertexNormals),
    textureIds(textureIds),
    textures(textures) {}

CanvasPoint RasterisationRenderer::projectVertex(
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

bool RasterisationRenderer::surfaceIsLit(
    const glm::vec3 &point,
    const glm::vec3 &normal,
    size_t triangleIndex,
    const glm::vec3 &lamp
) const {
    const glm::vec3 toLight = lamp - point;
    const float distance = glm::length(toLight);

    if (distance < 0.0001f) {
        return true;
    }

    const glm::vec3 direction = toLight / distance;
    const glm::vec3 origin = point + normal * 0.002f;

    for (size_t index = 0; index < triangles.size(); ++index) {
        if (index == triangleIndex) {
            continue;
        }

        if (!rayMeetsBounds(
                origin,
                direction,
                boundsMin[index],
                boundsMax[index],
                distance)) {
            continue;
        }

        if (rayMeetsTriangle(origin, direction, triangles[index], distance)) {
            return false;
        }
    }

    return true;
}

uint32_t RasterisationRenderer::litColour(
    const glm::vec3 &point,
    const glm::vec3 &normal,
    const Colour &colour,
    size_t triangleIndex
) const {
    const float ambient = 0.25f;
    const glm::vec3 samples[5] = {
        lightPosition,
        lightPosition + glm::vec3(0.35f, 0.0f, 0.0f),
        lightPosition + glm::vec3(-0.35f, 0.0f, 0.0f),
        lightPosition + glm::vec3(0.0f, 0.0f, 0.35f),
        lightPosition + glm::vec3(0.0f, 0.0f, -0.35f)
    };
    const glm::vec3 toLight = lightPosition - point;
    const float lightDistance = glm::length(toLight);
    float diffuse = ambient;
    float specular = 0.0f;

    if (lightDistance > 0.0001f) {
        const glm::vec3 lightDirection = toLight / lightDistance;
        const float incidence = std::max(0.0f, glm::dot(normal, lightDirection));
        const int sampleCount = softShadows ? 5 : 1;
        int litSamples = 0;

        for (int sample = 0; sample < sampleCount; ++sample) {
            const glm::vec3 toSample = samples[sample] - point;

            if (glm::dot(normal, toSample) > 0.0f &&
                surfaceIsLit(point, normal, triangleIndex, samples[sample])) {
                litSamples++;
            }
        }

        const float visibility = static_cast<float>(litSamples) /
            static_cast<float>(sampleCount);

        if (visibility > 0.0f && incidence > 0.0f) {
            diffuse = std::min(
                1.0f,
                ambient + incidence * visibility *
                    (7.0f / (lightDistance * lightDistance))
            );

            const glm::vec3 toCamera = cameraPosition - point;

            if (colour.name != "floor" && glm::length(toCamera) > 0.0001f) {
                const glm::vec3 reflection = glm::reflect(-lightDirection, normal);
                const float alignment = std::max(
                    0.0f,
                    glm::dot(glm::normalize(toCamera), reflection)
                );
                specular = std::pow(alignment, 64.0f) * 0.32f * visibility;
            }
        }
    }

    const glm::vec3 lamps[] = {glm::vec3(-3.0f,2.0f,3.0f), glm::vec3(2.0f,3.0f,-2.5f)};
    const float powers[] = {4.0f,5.0f};
    for (int i=0;i<2;++i) {
        const glm::vec3 delta=lamps[i]-point;
        const float d=glm::length(delta);
        if (d<0.001f) continue;
        const float n=std::max(0.0f,glm::dot(normal,delta/d));
        if (n>0.0f && surfaceIsLit(point,normal,triangleIndex,lamps[i]))
            diffuse += n*powers[i]/(d*d);
    }
    diffuse=std::min(1.0f,diffuse);

    return packChannels(
        static_cast<int>(std::round(colour.red * diffuse + 255.0f * specular)),
        static_cast<int>(std::round(colour.green * diffuse + 255.0f * specular)),
        static_cast<int>(std::round(colour.blue * diffuse + 255.0f * specular))
    );
}

void RasterisationRenderer::drawFilledTriangle(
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
                glm::vec3 worldPoint = (
                    weight0 * v0 / p0.depth +
                    weight1 * v1 / p1.depth +
                    weight2 * v2 / p2.depth
                ) / inverseDepth;
                glm::vec3 normal = (
                    weight0 * n0 / p0.depth +
                    weight1 * n1 / p1.depth +
                    weight2 * n2 / p2.depth
                ) / inverseDepth;
                const float normalLength = glm::length(normal);

                if (normalLength > 0.0001f) {
                    normal /= normalLength;
                }

                Colour albedo = colour;

                if (textureId >= 0 &&
                    textureId < static_cast<int>(textures.size())) {
                    const float u = (
                        weight0 * t0.x / p0.depth +
                        weight1 * t1.x / p1.depth +
                        weight2 * t2.x / p2.depth
                    ) / inverseDepth;
                    const float v = (
                        weight0 * t0.y / p0.depth +
                        weight1 * t1.y / p1.depth +
                        weight2 * t2.y / p2.depth
                    ) / inverseDepth;
                    const TextureMap &texture = textures[textureId];
                    const glm::vec3 texel = bilinearTexture(texture, u, v);
                    albedo.red = static_cast<int>(std::round(texel.x * 255.0f));
                    albedo.green = static_cast<int>(std::round(texel.y * 255.0f));
                    albedo.blue = static_cast<int>(std::round(texel.z * 255.0f));
                }

                window.setPixelColour(
                    static_cast<size_t>(x),
                    static_cast<size_t>(y),
                    litColour(worldPoint, normal, albedo, triangleIndex)
                );
            }
        }
    }
}

void RasterisationRenderer::draw(DrawingWindow &window) {
    {
        boundsMin.resize(triangles.size());
        boundsMax.resize(triangles.size());

        for (size_t index = 0; index < triangles.size(); ++index) {
            const ModelTriangle &triangle = triangles[index];
            boundsMin[index] = glm::min(
                triangle.vertices[0],
                glm::min(triangle.vertices[1], triangle.vertices[2])
            ) - glm::vec3(0.001f);
            boundsMax[index] = glm::max(
                triangle.vertices[0],
                glm::max(triangle.vertices[1], triangle.vertices[2])
            ) + glm::vec3(0.001f);
        }
    }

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

        const size_t triangleIndex =
            static_cast<size_t>(&triangle - triangles.data());
        const std::array<glm::vec3, 3> normals =
            triangleIndex < vertexNormals.size()
                ? vertexNormals[triangleIndex]
                : std::array<glm::vec3, 3>{
                    triangle.normal,
                    triangle.normal,
                    triangle.normal
                };

        drawFilledTriangle(
            window,
            p0,
            p1,
            p2,
            triangle.vertices[0],
            triangle.vertices[1],
            triangle.vertices[2],
            normals[0],
            normals[1],
            normals[2],
            triangle.texturePoints[0],
            triangle.texturePoints[1],
            triangle.texturePoints[2],
            triangleIndex < textureIds.size()
                ? textureIds[triangleIndex]
                : -1,
            triangle.colour,
            triangleIndex
        );
    }
    const size_t width = window.width, height = window.height;
    std::vector<uint32_t> image(width * height);
    for (size_t y = 0; y < height; ++y)
        for (size_t x = 0; x < width; ++x)
            image[y * width + x] = window.getPixelColour(x, y);
    for (size_t y = 1; y + 1 < height; ++y) {
        for (size_t x = 1; x + 1 < width; ++x) {
            const size_t i = y * width + x;
            const size_t neighbours[4] = {i - 1, i + 1, i - width, i + width};
            glm::vec3 colour = textureRGB(image[i]) * 4.0f;
            float weight = 4.0f;
            for (size_t j : neighbours) {
                const float a = depthBuffer[i], b = depthBuffer[j];
                if (std::isfinite(a) != std::isfinite(b) ||
                    (std::isfinite(a) && std::isfinite(b) && std::abs(a - b) > 0.18f)) {
                    colour += textureRGB(image[j]);
                    weight += 1.0f;
                }
            }
            if (weight > 4.0f) {
                colour *= 255.0f / weight;
                window.setPixelColour(x, y, packChannels(static_cast<int>(std::round(colour.x)),
                    static_cast<int>(std::round(colour.y)), static_cast<int>(std::round(colour.z))));
            }
        }
    }

}
