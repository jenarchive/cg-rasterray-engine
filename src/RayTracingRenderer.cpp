#include <utility>
#include <cstdlib>
#include <iostream>
#include "RayTracingRenderer.h"
#include "TextureSampling.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <thread>

extern const int WIDTH;
extern const int HEIGHT;
extern glm::vec3 cameraPosition;
extern glm::mat3 cameraOrientation;
extern glm::vec3 lightPosition;
extern bool softShadows;
extern TextureMap environmentTexture;
extern glm::vec3 orbitCentre;

namespace {

long long photonGridKey(long long x, long long y, long long z) {
    constexpr std::uint64_t mask = (1ULL << 21) - 1ULL;
    return static_cast<long long>((static_cast<std::uint64_t>(x) & mask) |
        ((static_cast<std::uint64_t>(y) & mask) << 21) |
        ((static_cast<std::uint64_t>(z) & mask) << 42));
}

struct PhotonStats {
    unsigned long long queries = 0, hits = 0, samples = 0;
    size_t maxCount = 0;
    float maxRaw = 0.0f, maxFinal = 0.0f;
};
thread_local PhotonStats stats;
thread_local int photonDebug = 0;

float peakChannel(const glm::vec3 &v) {
    return std::max(v.x, std::max(v.y, v.z));
}

struct MetalMaterial {
    glm::vec3 f0;
    float roughness;
};

const MetalMaterial *metalMaterial(const std::string &name) {
    static const MetalMaterial chrome = {glm::vec3(0.68f, 0.69f, 0.72f), 0.025f};
    static const MetalMaterial gold = {glm::vec3(1.0f, 0.71f, 0.29f), 0.12f};
    static const MetalMaterial copper = {glm::vec3(0.95f, 0.64f, 0.54f), 0.22f};
    static const MetalMaterial aluminium = {glm::vec3(0.91f, 0.92f, 0.92f), 0.35f};
    if (name == "metal_chrome") return &chrome;
    if (name == "metal_gold") return &gold;
    if (name == "metal_copper") return &copper;
    if (name == "metal_aluminium") return &aluminium;
    return nullptr;
}

uint32_t packChannels(float red, float green, float blue) {
    int r = static_cast<int>(std::round(red * 255.0f));
    int g = static_cast<int>(std::round(green * 255.0f));
    int b = static_cast<int>(std::round(blue * 255.0f));
    r = std::max(0, std::min(255, r));
    g = std::max(0, std::min(255, g));
    b = std::max(0, std::min(255, b));

    return (255u << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(b);
}

float hashUnit(int value) {
    float scrambled = std::sin(static_cast<float>(value) * 127.1f) * 43758.5453f;
    return scrambled - std::floor(scrambled);
}

glm::vec3 addPhotonLighting(const glm::vec3 &base, const glm::vec3 &contribution) {
    const glm::vec3 positive = glm::max(contribution, glm::vec3(0.0f));
    const float peak = std::max(base.x, std::max(base.y, base.z));
    const float energy = std::max(positive.x, std::max(positive.y, positive.z));
    const float luminance = glm::dot(positive, glm::vec3(0.2126f, 0.7152f, 0.0722f));
    const float headroom = std::max(0.0f, 0.95f - peak);
    if (headroom <= 0.0f || energy <= 0.0f) return base;
    const float scale = 1.0f / (1.0f + 0.45f * luminance);
    return base + positive * std::min(scale, headroom / (headroom + energy));
}

glm::vec3 addSurfacePhotonLighting(const glm::vec3 &base, const glm::vec3 &contribution) {
    const glm::vec3 positive = glm::max(contribution, glm::vec3(0.0f));
    const float energy = std::max(positive.x, std::max(positive.y, positive.z));
    if (energy <= 0.0f) return base;
    const glm::vec3 bounded = glm::min(base, glm::vec3(0.97f));
    const glm::vec3 result = bounded + (glm::vec3(0.97f) - bounded) * positive / (glm::vec3(0.22f) + positive);
    stats.maxFinal = std::max(stats.maxFinal, peakChannel(glm::max(result - base, glm::vec3(0.0f))));
    return result;
}

std::vector<int> &traversalStack() {
    thread_local std::vector<int> stack;
    return stack;
}



}

RayTracingRenderer::RayTracingRenderer(
    const std::vector<ModelTriangle> &triangles,
    const std::vector<std::array<glm::vec3, 3>> &vertexNormals,
    const std::vector<int> &textureIds,
    const std::vector<TextureMap> &textures
) : shadeMode(RayShadeMode::Flat),
    reflections(false),
    glass(false),
    metal(false),
    environment(false),
    depthOfField(false),
    triangles(triangles),
    vertexNormals(vertexNormals),
    textureIds(textureIds),
    textures(textures),
    photonCellSize(0.105f),
    photonsCached(false),
    cachedGlass(false),
    primaryShadowSamples(1) {}

bool RayTracingRenderer::isDecorativeSphere(
    const ModelTriangle &triangle
) const {
    return triangle.colour.name == "decorative_sphere";
}

glm::vec3 RayTracingRenderer::centroid(size_t index) const {
    return (
        triangles[index].vertices[0] +
        triangles[index].vertices[1] +
        triangles[index].vertices[2]
    ) / 3.0f;
}

int RayTracingRenderer::buildNode(int start, int count) {
    const int nodeIndex = static_cast<int>(nodes.size());
    nodes.push_back(Node());

    Box bounds;
    bounds.minimum = glm::vec3(std::numeric_limits<float>::max());
    bounds.maximum = glm::vec3(std::numeric_limits<float>::lowest());

    for (int offset = 0; offset < count; ++offset) {
        const ModelTriangle &triangle = triangles[orderedTriangles[start + offset]];

        for (int vertex = 0; vertex < 3; ++vertex) {
            bounds.minimum = glm::min(bounds.minimum, triangle.vertices[vertex]);
            bounds.maximum = glm::max(bounds.maximum, triangle.vertices[vertex]);
        }
    }

    const glm::vec3 padding(0.001f);
    bounds.minimum -= padding;
    bounds.maximum += padding;
    nodes[nodeIndex].bounds = bounds;
    nodes[nodeIndex].left = -1;
    nodes[nodeIndex].right = -1;
    nodes[nodeIndex].start = start;
    nodes[nodeIndex].count = count;

    if (count <= 6) {
        return nodeIndex;
    }

    glm::vec3 centroidMinimum(std::numeric_limits<float>::max());
    glm::vec3 centroidMaximum(std::numeric_limits<float>::lowest());

    for (int offset = 0; offset < count; ++offset) {
        const glm::vec3 centre = centroid(orderedTriangles[start + offset]);
        centroidMinimum = glm::min(centroidMinimum, centre);
        centroidMaximum = glm::max(centroidMaximum, centre);
    }

    const glm::vec3 extent = centroidMaximum - centroidMinimum;
    int axis = 0;

    if (extent.y > extent.x && extent.y > extent.z) {
        axis = 1;
    }
    else if (extent.z > extent.x && extent.z > extent.y) {
        axis = 2;
    }

    const int middle = start + count / 2;
    std::nth_element(
        orderedTriangles.begin() + start,
        orderedTriangles.begin() + middle,
        orderedTriangles.begin() + start + count,
        [&](int first, int second) {
            return centroid(first)[axis] < centroid(second)[axis];
        }
    );

    const int left = buildNode(start, middle - start);
    const int right = buildNode(middle, start + count - middle);
    nodes[nodeIndex].left = left;
    nodes[nodeIndex].right = right;
    nodes[nodeIndex].count = 0;
    return nodeIndex;
}

void RayTracingRenderer::buildHierarchy() {
    orderedTriangles.resize(triangles.size());

    for (size_t index = 0; index < triangles.size(); ++index) {
        orderedTriangles[index] = static_cast<int>(index);
    }

    nodes.clear();
    nodes.reserve(triangles.size() * 2);

    if (!triangles.empty()) {
        buildNode(0, static_cast<int>(triangles.size()));
    }
}

void RayTracingRenderer::refitNode(int index) {
    Node &node = nodes[index];
    if (node.left >= 0) {
        refitNode(node.left);
        refitNode(node.right);
        node.bounds.minimum = glm::min(nodes[node.left].bounds.minimum, nodes[node.right].bounds.minimum);
        node.bounds.maximum = glm::max(nodes[node.left].bounds.maximum, nodes[node.right].bounds.maximum);
        return;
    }
    glm::vec3 lo(std::numeric_limits<float>::max());
    glm::vec3 hi(std::numeric_limits<float>::lowest());
    for (int i = 0; i < node.count; ++i) {
        for (const glm::vec3 &v : triangles[orderedTriangles[node.start + i]].vertices) {
            lo = glm::min(lo, v);
            hi = glm::max(hi, v);
        }
    }
    node.bounds.minimum = lo - glm::vec3(0.001f);
    node.bounds.maximum = hi + glm::vec3(0.001f);
}

void RayTracingRenderer::geometryChanged() {
    if (!nodes.empty() && orderedTriangles.size() == triangles.size()) refitNode(0);
    photonsCached = false;
}

bool RayTracingRenderer::bounded(
    const glm::vec3 &origin,
    const glm::vec3 &inverseDirection,
    const glm::vec3 &direction,
    const Box &box,
    float maximumDistance
) const {
    float nearest = 0.0f;
    float farthest = maximumDistance;

    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(direction[axis]) < 0.000001f) {
            if (origin[axis] < box.minimum[axis] || origin[axis] > box.maximum[axis]) {
                return false;
            }
            continue;
        }

        float enter = (box.minimum[axis] - origin[axis]) * inverseDirection[axis];
        float exit = (box.maximum[axis] - origin[axis]) * inverseDirection[axis];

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

bool RayTracingRenderer::nearestTriangle(
    const glm::vec3 &origin,
    const glm::vec3 &direction,
    float maximumDistance,
    size_t ignored,
    bool ignoreGlass,
    Hit &hit
) const {
    if (nodes.empty()) {
        return false;
    }

    const glm::vec3 inverseDirection(
        1.0f / direction.x,
        1.0f / direction.y,
        1.0f / direction.z
    );
    std::vector<int> &pendingNodes = traversalStack();
    pendingNodes.clear();
    pendingNodes.push_back(0);
    hit.found = false;
    hit.distance = maximumDistance;

    while (!pendingNodes.empty()) {
        const int nodeIndex = pendingNodes.back();
        pendingNodes.pop_back();
        const Node &node = nodes[nodeIndex];

        if (!bounded(origin, inverseDirection, direction, node.bounds, hit.distance)) {
            continue;
        }

        if (node.left < 0) {
            for (int offset = 0; offset < node.count; ++offset) {
                const size_t index = static_cast<size_t>(
                    orderedTriangles[node.start + offset]
                );

                if (index == ignored) {
                    continue;
                }

                if (ignoreGlass && glass && isDecorativeSphere(triangles[index])) {
                    continue;
                }

                const ModelTriangle &triangle = triangles[index];
                const float epsilon = 0.000001f;
                const glm::vec3 edge1 = triangle.vertices[1] - triangle.vertices[0];
                const glm::vec3 edge2 = triangle.vertices[2] - triangle.vertices[0];
                const glm::vec3 p = glm::cross(direction, edge2);
                const float determinant = glm::dot(edge1, p);

                if (std::abs(determinant) < epsilon) {
                    continue;
                }

                const float inverseDeterminant = 1.0f / determinant;
                const glm::vec3 offsetToVertex = origin - triangle.vertices[0];
                const float u = glm::dot(offsetToVertex, p) * inverseDeterminant;

                if (u < 0.0f || u > 1.0f) {
                    continue;
                }

                const glm::vec3 q = glm::cross(offsetToVertex, edge1);
                const float v = glm::dot(direction, q) * inverseDeterminant;

                if (v < 0.0f || u + v > 1.0f) {
                    continue;
                }

                const float distance = glm::dot(edge2, q) * inverseDeterminant;

                if (distance > 0.001f && distance < hit.distance) {
                    hit.found = true;
                    hit.distance = distance;
                    hit.index = index;
                    hit.weight1 = u;
                    hit.weight2 = v;
                }
            }
            continue;
        }

        pendingNodes.push_back(node.left);
        pendingNodes.push_back(node.right);
    }

    return hit.found;
}

bool RayTracingRenderer::blocked(
    const glm::vec3 &origin,
    const glm::vec3 &direction,
    float maximumDistance,
    size_t ignored
) const {
    if (nodes.empty()) {
        return false;
    }

    const glm::vec3 inverseDirection(
        1.0f / direction.x,
        1.0f / direction.y,
        1.0f / direction.z
    );
    std::vector<int> &pendingNodes = traversalStack();
    pendingNodes.clear();
    pendingNodes.push_back(0);

    while (!pendingNodes.empty()) {
        const int nodeIndex = pendingNodes.back();
        pendingNodes.pop_back();
        const Node &node = nodes[nodeIndex];

        if (!bounded(origin, inverseDirection, direction, node.bounds, maximumDistance)) {
            continue;
        }

        if (node.left < 0) {
            for (int offset = 0; offset < node.count; ++offset) {
                const size_t index = static_cast<size_t>(
                    orderedTriangles[node.start + offset]
                );

                if (index == ignored ||
                    (glass && isDecorativeSphere(triangles[index]))) {
                    continue;
                }

                const ModelTriangle &triangle = triangles[index];
                const glm::vec3 edge1 = triangle.vertices[1] - triangle.vertices[0];
                const glm::vec3 edge2 = triangle.vertices[2] - triangle.vertices[0];
                const glm::vec3 p = glm::cross(direction, edge2);
                const float determinant = glm::dot(edge1, p);

                if (std::abs(determinant) < 0.000001f) {
                    continue;
                }

                const float inverseDeterminant = 1.0f / determinant;
                const glm::vec3 offsetToVertex = origin - triangle.vertices[0];
                const float u = glm::dot(offsetToVertex, p) * inverseDeterminant;

                if (u < 0.0f || u > 1.0f) {
                    continue;
                }

                const glm::vec3 q = glm::cross(offsetToVertex, edge1);
                const float v = glm::dot(direction, q) * inverseDeterminant;

                if (v < 0.0f || u + v > 1.0f) {
                    continue;
                }

                const float distance = glm::dot(edge2, q) * inverseDeterminant;

                if (distance > 0.001f && distance < maximumDistance) {
                    return true;
                }
            }
            continue;
        }

        pendingNodes.push_back(node.left);
        pendingNodes.push_back(node.right);
    }

    return false;
}

glm::vec3 RayTracingRenderer::surfaceAlbedo(const Hit &hit) const {
    const ModelTriangle &triangle = triangles[hit.index];
    const float weight0 = 1.0f - hit.weight1 - hit.weight2;
    glm::vec3 albedo(
        triangle.colour.red / 255.0f,
        triangle.colour.green / 255.0f,
        triangle.colour.blue / 255.0f
    );

    if (hit.index >= textureIds.size()) {
        return albedo;
    }

    const int textureId = textureIds[hit.index];

    if (textureId < 0 || textureId >= static_cast<int>(textures.size())) {
        return albedo;
    }

    const TexturePoint &t0 = triangle.texturePoints[0];
    const TexturePoint &t1 = triangle.texturePoints[1];
    const TexturePoint &t2 = triangle.texturePoints[2];

    if (t0.x < 0.0f || t1.x < 0.0f || t2.x < 0.0f) {
        return albedo;
    }

    const float u = weight0 * t0.x + hit.weight1 * t1.x + hit.weight2 * t2.x;
    const float v = weight0 * t0.y + hit.weight1 * t1.y + hit.weight2 * t2.y;
    return bilinearTexture(textures[textureId], u, v);
}

glm::vec3 RayTracingRenderer::shadingNormal(const Hit &hit, bool smooth) const {
    const ModelTriangle &triangle = triangles[hit.index];
    glm::vec3 normal = triangle.normal;

    if (smooth && hit.index < vertexNormals.size()) {
        const float weight0 = 1.0f - hit.weight1 - hit.weight2;
        normal =
            weight0 * vertexNormals[hit.index][0] +
            hit.weight1 * vertexNormals[hit.index][1] +
            hit.weight2 * vertexNormals[hit.index][2];
    }

    if (glm::length(normal) < 0.000001f) {
        normal = triangle.normal;
    }

    normal = glm::normalize(normal);

    const glm::vec3 geometric = glm::length(triangle.normal) < 0.000001f
        ? normal
        : glm::normalize(triangle.normal);

    if (glm::dot(normal, geometric) < 0.0f) {
        normal = -normal;
    }

    return normal;
}

float RayTracingRenderer::visibility(
    const glm::vec3 &point,
    const glm::vec3 &normal,
    size_t triangleIndex,
    int sampleCount
) const {
    sampleCount = std::max(1, std::min(sampleCount, 16));
    int litSamples = 0;

    for (int sample = 0; sample < sampleCount; ++sample) {
        const int side = 4;
        const float u = (static_cast<float>(sample % side) + 0.5f) / side - 0.5f;
        const float v = (static_cast<float>(sample / side) + 0.5f) / side - 0.5f;
        const glm::vec3 lamp = sampleCount == 1 ? lightPosition :
            lightPosition + glm::vec3(u * 0.9f, 0.0f, v * 0.9f);
        const glm::vec3 toLight = lamp - point;
        const float distance = glm::length(toLight);

        if (distance < 0.0001f || glm::dot(normal, toLight) <= 0.0f) {
            continue;
        }

        if (!blocked(point + normal * 0.002f, toLight / distance, distance, triangleIndex)) {
            litSamples++;
        }
    }

    return static_cast<float>(litSamples) / static_cast<float>(sampleCount);
}

float RayTracingRenderer::diffuseTerm(
    const glm::vec3 &point,
    const glm::vec3 &normal,
    size_t triangleIndex,
    float &specular,
    int sampleCount
) const {
    const float ambient = 0.25f;
    const glm::vec3 toLight = lightPosition - point;
    const float lightDistance = glm::length(toLight);
    specular = 0.0f;

    if (lightDistance < 0.0001f) {
        return ambient;
    }

    const glm::vec3 lightDirection = toLight / lightDistance;
    const float incidence = std::max(0.0f, glm::dot(normal, lightDirection));
    const float exposed = visibility(point, normal, triangleIndex, sampleCount);
    float diffuse = ambient;

    if (exposed > 0.0f && incidence > 0.0f) {
        diffuse = std::min(
            1.0f,
            ambient + incidence * exposed * (7.0f / (lightDistance * lightDistance))
        );

        const glm::vec3 toCamera = cameraPosition - point;

        if (shadeMode == RayShadeMode::Phong &&
            triangles[triangleIndex].colour.name != "floor" &&
            glm::length(toCamera) > 0.0001f) {
            const glm::vec3 reflection = glm::reflect(-lightDirection, normal);
            const float alignment = std::max(
                0.0f,
                glm::dot(glm::normalize(toCamera), reflection)
            );
            specular = std::pow(alignment, 64.0f) * 0.32f * exposed;
        }
    }

    const glm::vec3 lamps[] = {glm::vec3(-3.0f,2.0f,3.0f), glm::vec3(2.0f,3.0f,-2.5f)};
    const float powers[] = {4.0f, 5.0f};
    for (int i=0;i<2;++i) {
        const glm::vec3 delta=lamps[i]-point;
        const float d=glm::length(delta);
        if (d<0.001f) continue;
        const glm::vec3 ray=delta/d;
        const float n=std::max(0.0f,glm::dot(normal,ray));
        if (n>0.0f && !blocked(point+normal*0.002f,ray,d-0.002f,triangleIndex))
            diffuse += n*powers[i]/(d*d);
    }
    return std::min(1.0f,diffuse);
}

glm::vec3 RayTracingRenderer::background(const glm::vec3 &direction) const {
    if (!environment) {
        return glm::vec3(0.0f);
    }

    const float pi = 3.14159265f;
    const float u = std::atan2(direction.z, direction.x) / (2.0f * pi) + 0.5f;
    const float v = std::asin(std::max(-1.0f, std::min(1.0f, direction.y))) / pi + 0.5f;
    return bilinearTexture(environmentTexture, u, v, true);
}

long long RayTracingRenderer::photonKey(const glm::vec3 &point) const {
    const long long x = static_cast<long long>(std::floor(point.x / photonCellSize));
    const long long y = static_cast<long long>(std::floor(point.y / photonCellSize));
    const long long z = static_cast<long long>(std::floor(point.z / photonCellSize));
    return photonGridKey(x, y, z);
}

glm::vec3 RayTracingRenderer::gatherPhotons(const glm::vec3 &point, const glm::vec3 &normal) const {
    if (photons.empty()) {
        return glm::vec3(0.0f);
    }

    const int baseX = static_cast<int>(std::floor(point.x / photonCellSize));
    const int baseY = static_cast<int>(std::floor(point.y / photonCellSize));
    const int baseZ = static_cast<int>(std::floor(point.z / photonCellSize));
    auto estimate = [&](const std::unordered_map<long long, std::vector<int>> &cells,
                        float radius, bool caustic) {
        const int span = static_cast<int>(std::ceil(radius / photonCellSize));
        glm::vec3 flux(0.0f);
        size_t count = 0;
        for (int z = baseZ-span; z <= baseZ+span; ++z)
            for (int y = baseY-span; y <= baseY+span; ++y)
                for (int x = baseX-span; x <= baseX+span; ++x) {
                    const long long key = photonGridKey(x, y, z);
                    const auto cell = cells.find(key);
                    if (cell == cells.end()) continue;
                    for (int i : cell->second) {
                        const Photon &photon = photons[i];
                        const glm::vec3 offset = photon.position-point;
                        const float d2 = glm::dot(offset,offset);
                        if (d2 < radius*radius && glm::dot(normal,photon.normal)>0.85f &&
                            std::abs(glm::dot(offset,normal))<0.025f)
                            {
                            const float w = 1.0f - d2/(radius*radius);
                            flux += photon.flux*w*w;
                            ++count;
                        }
                    }
                }
        const glm::vec3 raw = flux*3.0f/(3.14159265f*radius*radius);
        if (caustic) {
            ++stats.queries;
            stats.hits += count > 0;
            stats.samples += count;
            stats.maxCount = std::max(stats.maxCount, count);
            stats.maxRaw = std::max(stats.maxRaw, peakChannel(raw));
            if (photonDebug == 1) return glm::vec3(std::log1p(static_cast<float>(count))/std::log(1001.0f));
        }
        return raw;
    };
    const glm::vec3 caustic = estimate(photonCells, 0.085f, true);
    if (photonDebug) return caustic;
    return caustic*2.5f + estimate(indirectCells, 0.28f, false)*0.45f;
}

void RayTracingRenderer::depositPhotons() {
    photons.clear();
    photonCells.clear();
    indirectCells.clear();

    const int causticCount = glass ? 96000 : 0;
    const int indirectCount = 12000;
    const int emitted = causticCount + indirectCount;
    glm::vec3 lo(std::numeric_limits<float>::max()), hi(std::numeric_limits<float>::lowest());
    bool foundSphere = false;
    for (const ModelTriangle &triangle : triangles) {
        if (!isDecorativeSphere(triangle)) continue;
        foundSphere = true;
        for (const glm::vec3 &v : triangle.vertices) {
            lo = glm::min(lo, v);
            hi = glm::max(hi, v);
        }
    }
    if (!foundSphere) return;
    const glm::vec3 sphereCentre = (lo + hi) * 0.5f;
    const float pi = 3.14159265f;
    float sphereRadius = 0.0f;
    for (const ModelTriangle &triangle : triangles) {
        if (!isDecorativeSphere(triangle)) continue;
        for (const glm::vec3 &v : triangle.vertices)
            sphereRadius = std::max(sphereRadius, glm::length(v - sphereCentre));
    }
    const float goldenAngle = 2.39996323f;

    auto storePhoton = [&](const glm::vec3 &position, const glm::vec3 &flux, const glm::vec3 &normal, bool caustic) {
        (caustic ? photonCells : indirectCells)[photonKey(position)].push_back(static_cast<int>(photons.size()));
        photons.push_back(Photon{position, flux, normal});
    };

    glm::vec3 floorLo(std::numeric_limits<float>::max()), floorHi(std::numeric_limits<float>::lowest()), floorFlux(0.0f);
    int enteredCount = 0, exitedCount = 0, depositedCount = 0, floorCount = 0;
    for (int photon = 0; photon < emitted; ++photon) {
        glm::vec3 direction;
        const bool caustic = photon < causticCount;
        const int index = caustic ? photon : photon - causticCount;
        const int count = caustic ? causticCount : indirectCount;
        const float u = (static_cast<float>(index) + 0.5f) / static_cast<float>(count);
        const float angle = static_cast<float>(index) * goldenAngle;
        glm::vec3 origin = lightPosition;
        float solidAngle = 2.0f * pi;

        if (caustic) {
            const float sourceAngle = 2.0f * pi * hashUnit(index * 2 + 17);
            const float sourceRadius = 0.065f * std::sqrt(hashUnit(index * 2 + 19));
            origin += glm::vec3(sourceRadius * std::cos(sourceAngle), 0.0f,
                sourceRadius * std::sin(sourceAngle));
            const glm::vec3 toSphere = sphereCentre - origin;
            const float distance = glm::length(toSphere);
            const glm::vec3 axis = toSphere / distance;
            const glm::vec3 helper = std::abs(axis.y) > 0.9f
                ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
            const glm::vec3 tangent = glm::normalize(glm::cross(axis, helper));
            const glm::vec3 bitangent = glm::cross(axis, tangent);
            const float ratio = std::min(1.0f, sphereRadius / distance);
            const float cosLimit = std::sqrt(std::max(0.0f, 1.0f - ratio * ratio));
            solidAngle = 2.0f * pi * (1.0f - cosLimit);
            const float cosine = 1.0f - u * (1.0f - cosLimit);
            const float sine = std::sqrt(std::max(0.0f, 1.0f - cosine * cosine));
            direction = glm::normalize(axis * cosine + sine *
                (tangent * std::cos(angle) + bitangent * std::sin(angle)));
        } else {
            const float ring = std::sqrt(std::max(0.0f, 1.0f - u * u));
            direction = glm::vec3(ring * std::cos(angle), -u, ring * std::sin(angle));
        }

        bool transmitted = false;
        bool exitedGlass = false;
        int diffuseBounces = 0;
        glm::vec3 flux(5.5f * solidAngle / static_cast<float>(count));
        size_t ignored = static_cast<size_t>(-1);

        for (int bounce = 0; bounce < 6; ++bounce) {
            Hit hit;

            if (!nearestTriangle(origin, direction, 1000.0f, ignored, false, hit)) {
                break;
            }

            const float weight0 = 1.0f - hit.weight1 - hit.weight2;
            const ModelTriangle &triangle = triangles[hit.index];
            const glm::vec3 point =
                triangle.vertices[0] * weight0 +
                triangle.vertices[1] * hit.weight1 +
                triangle.vertices[2] * hit.weight2;
            glm::vec3 normal = shadingNormal(hit, false);

            if (glm::dot(normal, direction) > 0.0f) {
                normal = -normal;
            }

            if (glass && isDecorativeSphere(triangle)) {
                const bool entering = glm::dot(triangle.normal, direction) < 0.0f;
                const float eta = entering ? 1.0f / 1.5f : 1.5f;
                glm::vec3 smooth = shadingNormal(hit, true);
                if (!entering) smooth = -smooth;
                if (glm::dot(smooth, direction) >= 0.0f) smooth = normal;
                glm::vec3 bent = glm::refract(direction, smooth, eta);
                if (glm::length(bent) >= 0.001f && glm::dot(bent, normal) >= 0.0f) {
                    smooth = normal;
                    bent = glm::refract(direction, smooth, eta);
                }
                if (glm::length(bent) < 0.001f) {
                    bent = glm::reflect(direction, smooth);
                    if (glm::dot(bent, normal) <= 0.0f) bent = glm::reflect(direction, normal);
                } else {
                    const float cosine = std::max(0.0f, std::min(1.0f, glm::dot(-direction, smooth)));
                    const float fresnel = 0.04f + 0.96f * std::pow(1.0f - cosine, 5.0f);
                    flux *= (1.0f - fresnel);
                    if (entering) {
                        if (caustic && !transmitted) ++enteredCount;
                        transmitted = true;
                    } else if (transmitted) {
                        if (caustic && !exitedGlass) ++exitedCount;
                        exitedGlass = true;
                    }
                }
                direction = glm::normalize(bent);
                origin = point + normal * (glm::dot(direction, normal) > 0.0f ? 0.002f : -0.002f);
                ignored = hit.index;
                continue;
            }

            if (caustic) {
                if (exitedGlass) {
                    storePhoton(point, flux, normal, true);
                    ++depositedCount;
                    if (triangle.colour.name == "floor") {
                        ++floorCount;
                        floorLo = glm::min(floorLo, point);
                        floorHi = glm::max(floorHi, point);
                        floorFlux += flux;
                    }
                }
                break;
            }

            if (diffuseBounces > 0) {
                storePhoton(point, flux, normal, false);
                break;
            }
            if (transmitted) break;
            ++diffuseBounces;

            const float angle = hashUnit(photon * 8 + bounce) * 2.0f * pi;
            const float lift = std::sqrt(hashUnit(photon * 8 + bounce + 4));
            const glm::vec3 helper = std::abs(normal.y) > 0.9f
                ? glm::vec3(1.0f, 0.0f, 0.0f)
                : glm::vec3(0.0f, 1.0f, 0.0f);
            const glm::vec3 tangent = glm::normalize(glm::cross(normal, helper));
            const glm::vec3 bitangent = glm::cross(normal, tangent);
            direction = glm::normalize(
                tangent * std::cos(angle) * lift +
                bitangent * std::sin(angle) * lift +
                normal * std::sqrt(std::max(0.0f, 1.0f - lift * lift))
            );
            flux *= surfaceAlbedo(hit);
            origin = point + direction * 0.002f;
            ignored = hit.index;
        }
    }
    std::cout << "Caustics: emitted=" << causticCount
              << " entered=" << enteredCount << " exited=" << exitedCount
              << " deposited=" << depositedCount << " floor=" << floorCount << std::endl;
    if (floorCount) std::cout << "Floor bounds: (" << floorLo.x << ", " << floorLo.y << ", " << floorLo.z
        << ") to (" << floorHi.x << ", " << floorHi.y << ", " << floorHi.z
        << ") total flux=" << floorFlux.x << " average flux=" << floorFlux.x/floorCount << std::endl;
}

glm::vec3 RayTracingRenderer::cast(
    const glm::vec3 &origin,
    const glm::vec3 &direction,
    int depth,
    size_t ignored
) const {
    if (depth > (glass ? 7 : 3)) {
        return photonDebug ? glm::vec3(0.0f) : background(direction);
    }

    Hit hit;

    if (!nearestTriangle(origin, direction, 1000.0f, ignored, false, hit)) {
        return photonDebug ? glm::vec3(0.0f) : background(direction);
    }

    const ModelTriangle &triangle = triangles[hit.index];
    const float weight0 = 1.0f - hit.weight1 - hit.weight2;
    const glm::vec3 point =
        triangle.vertices[0] * weight0 +
        triangle.vertices[1] * hit.weight1 +
        triangle.vertices[2] * hit.weight2;
    glm::vec3 geometric = glm::length(triangle.normal) < 0.000001f
        ? shadingNormal(hit, false)
        : glm::normalize(triangle.normal);

    if (glm::dot(geometric, direction) > 0.0f) {
        geometric = -geometric;
    }

    const bool sphere = isDecorativeSphere(triangle);
    const glm::vec3 albedo = surfaceAlbedo(hit);

    if (photonDebug) {
        if (triangle.colour.name != "floor") return glm::vec3(0.0f);
        const glm::vec3 raw = gatherPhotons(point, geometric);
        if (photonDebug == 1) return glm::min(raw, glm::vec3(1.0f));
        return raw / (glm::vec3(0.05f) + raw);
    }

    if (glass && sphere) {
        const bool entering = glm::dot(triangle.normal, direction) < 0.0f;
        const float eta = entering ? 1.0f / 1.5f : 1.5f;
        glm::vec3 normal = shadingNormal(hit, true);
        if (!entering) normal = -normal;
        if (glm::dot(normal, direction) >= 0.0f) normal = geometric;
        glm::vec3 bent = glm::refract(direction, normal, eta);
        if (glm::length(bent) >= 0.001f && glm::dot(bent, geometric) >= 0.0f) {
            normal = geometric;
            bent = glm::refract(direction, normal, eta);
        }
        glm::vec3 reflectedDirection = glm::normalize(glm::reflect(direction, normal));
        if (glm::dot(reflectedDirection, geometric) <= 0.0f) {
            reflectedDirection = glm::normalize(glm::reflect(direction, geometric));
        }
        const float cosine = std::max(0.0f, std::min(1.0f, glm::dot(-direction, normal)));
        const float fresnel = 0.04f + 0.96f * std::pow(1.0f - cosine, 5.0f);
        if (glm::length(bent) < 0.001f) {
            return cast(point + geometric * 0.002f, reflectedDirection, depth + 1, hit.index);
        }
        const glm::vec3 transmitted = cast(point - geometric * 0.002f,
            glm::normalize(bent), depth + 1, hit.index);
        if (depth >= 5 && fresnel < 0.10f) return transmitted;
        const glm::vec3 reflected = cast(point + geometric * 0.002f,
            reflectedDirection, depth + 1, hit.index);
        glm::vec3 highlight(0.0f);
        if (entering) {
            const int lampSamples = 8;
            for (int sample = 0; sample < lampSamples; ++sample) {
                const float angle = static_cast<float>(sample) * 2.39996323f;
                const float radius = 0.25f * std::sqrt(
                    (static_cast<float>(sample) + 0.5f) / lampSamples);
                const glm::vec3 lamp = lightPosition + glm::vec3(
                    radius * std::cos(angle), 0.0f, radius * std::sin(angle));
                const glm::vec3 toLight = lamp - point;
                const float distance = glm::length(toLight);
                if (distance <= 0.0001f) continue;
                const glm::vec3 lightDirection = toLight / distance;
                if (glm::dot(normal, lightDirection) <= 0.0f ||
                    glm::dot(geometric, lightDirection) <= 0.0f) continue;
                const float alignment = std::max(0.0f,
                    glm::dot(reflectedDirection, lightDirection));
                const float lobe = 0.75f * std::pow(alignment, 110.0f) +
                    0.20f * std::pow(alignment, 18.0f);
                if (lobe < 0.0001f || blocked(point + geometric * 0.002f,
                    lightDirection, distance - 0.002f, hit.index)) continue;
                highlight += glm::vec3(1.0f, 0.98f, 0.95f) * lobe *
                    std::min(1.0f, 5.5f / (distance * distance));
            }
            highlight /= static_cast<float>(lampSamples);
        }
        const glm::vec3 base = reflected * fresnel + transmitted * (1.0f - fresnel);
        return addPhotonLighting(base, highlight);
    }

    const MetalMaterial *material = metal ? metalMaterial(triangle.colour.name) : nullptr;
    if (material) {
        glm::vec3 normal = shadingNormal(hit, true);
        if (glm::dot(normal, direction) > 0.0f) {
            normal = -normal;
        }
        if (glm::dot(normal, geometric) <= 0.0f) {
            normal = geometric;
        }

        glm::vec3 reflectedDirection = glm::normalize(glm::reflect(direction, normal));
        if (glm::dot(reflectedDirection, geometric) <= 0.0f) {
            reflectedDirection = glm::normalize(glm::reflect(direction, geometric));
        }

        const glm::vec3 helper = std::abs(reflectedDirection.y) > 0.9f
            ? glm::vec3(1.0f, 0.0f, 0.0f)
            : glm::vec3(0.0f, 1.0f, 0.0f);
        const glm::vec3 tangent = glm::normalize(glm::cross(reflectedDirection, helper));
        const glm::vec3 bitangent = glm::cross(reflectedDirection, tangent);
        const int sampleCount = depth == 0 && material->roughness > 0.05f ? 12 : 1;
        glm::vec3 reflected(0.0f);
        int validSamples = 0;

        for (int sample = 0; sample < sampleCount; ++sample) {
            glm::vec3 ray = reflectedDirection;
            if (sample > 0) {
                const float angle = sample * 2.39996323f;
                const float spread = material->roughness * 1.15f *
                    std::sqrt(static_cast<float>(sample) / static_cast<float>(sampleCount - 1));
                ray = glm::normalize(reflectedDirection + spread *
                    (tangent * std::cos(angle) + bitangent * std::sin(angle)));
            }
            if (glm::dot(ray, geometric) <= 0.0f) {
                continue;
            }
            reflected += depth >= 3 ? background(ray) :
                cast(point + geometric * 0.002f, ray, depth + 1, hit.index);
            ++validSamples;
        }
        reflected /= static_cast<float>(std::max(1, validSamples));

        const float cosine = std::max(0.0f, std::min(1.0f, glm::dot(-direction, normal)));
        const glm::vec3 fresnel = material->f0 +
            (glm::vec3(1.0f) - material->f0) * std::pow(1.0f - cosine, 5.0f);
        const glm::vec3 toLight = lightPosition - point;
        const float distance = glm::length(toLight);
        float specular = 0.0f;
        if (distance > 0.0001f) {
            const glm::vec3 lightDirection = toLight / distance;
            const float incidence = std::max(0.0f, glm::dot(normal, lightDirection));
            if (incidence > 0.0f) {
                const float alignment = std::max(0.0f, glm::dot(-direction,
                    glm::reflect(-lightDirection, normal)));
                const float exponent = 2.0f / (material->roughness * material->roughness + 0.01f);
                const float exposed = visibility(point, normal, hit.index,
                    depth == 0 ? primaryShadowSamples : 1);
                specular = std::pow(alignment, exponent) * incidence * exposed *
                    std::min(1.0f, 8.0f / (distance * distance));
            }
        }

        if (!environment) {
            const float studioFill = 0.23f + 0.30f * std::max(0.0f, reflectedDirection.y);
            reflected = glm::max(reflected, glm::vec3(studioFill));
        }
        return reflected * fresnel + material->f0 * specular;
    }

    if (reflections && depth < 4 && triangle.colour.name == "floor") {
        const glm::vec3 reflected = cast(
            point + geometric * 0.002f,
            glm::normalize(glm::reflect(direction, geometric)),
            depth + 1,
            hit.index
        );
        float diffuse = 0.25f;
        float specular = 0.0f;
        const glm::vec3 normal = shadingNormal(hit, false);
        diffuse = diffuseTerm(
            point,
            normal,
            hit.index,
            specular,
            depth == 0 ? primaryShadowSamples : 1
        );
        const glm::vec3 base = reflected * 0.72f + albedo * diffuse * 0.28f;
        return glass ? addSurfacePhotonLighting(base, albedo * gatherPhotons(point, geometric) * 0.42f) : base;
    }

    glm::vec3 normal = geometric;
    float diffuse = 0.25f;
    float specular = 0.0f;

    if (shadeMode == RayShadeMode::Gouraud && hit.index < vertexDiffuse.size()) {
        diffuse =
            weight0 * vertexDiffuse[hit.index][0] +
            hit.weight1 * vertexDiffuse[hit.index][1] +
            hit.weight2 * vertexDiffuse[hit.index][2];
    }
    else {
        normal = shadingNormal(hit, shadeMode == RayShadeMode::Phong);

        if (glm::dot(normal, direction) > 0.0f) {
            normal = -normal;
        }

        diffuse = diffuseTerm(
            point,
            normal,
            hit.index,
            specular,
            depth == 0 ? primaryShadowSamples : 1
        );
    }

    const glm::vec3 base = albedo * diffuse + glm::vec3(specular);
    return glass ? addSurfacePhotonLighting(base, albedo * gatherPhotons(point, geometric) * 1.5f) : base;
}

void RayTracingRenderer::draw(DrawingWindow &window) {
    if (orderedTriangles.size() != triangles.size()) {
        buildHierarchy();
    }

    primaryShadowSamples = softShadows ? 16 : 1;

    if (shadeMode == RayShadeMode::Gouraud) {
        vertexDiffuse.assign(triangles.size(), std::array<float, 3>{{0.25f, 0.25f, 0.25f}});

        for (size_t index = 0; index < triangles.size(); ++index) {
            for (int vertex = 0; vertex < 3; ++vertex) {
                glm::vec3 normal = triangles[index].normal;

                if (index < vertexNormals.size()) {
                    normal = vertexNormals[index][vertex];
                }

                if (glm::length(normal) > 0.000001f) {
                    normal = glm::normalize(normal);
                }

                float specular = 0.0f;
                vertexDiffuse[index][vertex] = diffuseTerm(
                    triangles[index].vertices[vertex],
                    normal,
                    index,
                    specular,
                    primaryShadowSamples
                );
            }
        }
    }

    if (glass && (!photonsCached || cachedGlass != glass || glm::length(cachedLight - lightPosition) > 0.0001f)) {
        depositPhotons();
        photonsCached = true;
        cachedGlass = true;
        cachedLight = lightPosition;
    }
    window.clearPixels();

    const float focalLength = 2.0f;
    const float scale = WIDTH * 0.34f;
    const int samples = depthOfField ? 32 : 4;
    const float aperture = depthOfField ? 0.25f : 0.0f;
    const glm::vec3 right = cameraOrientation[0];
    const glm::vec3 up = cameraOrientation[1];
    const float focusDistance = std::max(
        0.5f,
        glm::dot(orbitCentre - cameraPosition, -cameraOrientation[2])
    );
    const int height = static_cast<int>(window.height);
    const int width = static_cast<int>(window.width);
    const int threadCount = std::max(
        1,
        std::min(8, static_cast<int>(std::thread::hardware_concurrency()))
    );
    const char *debug = std::getenv("RASTERRAY_CAUSTICS_DEBUG");
    const int debugMode = !glass || !debug ? 0 : std::string(debug) == "density" ? 1 : std::string(debug) == "radiance" ? 2 : 0;
    std::vector<PhotonStats> threadStats(threadCount);
    std::vector<std::thread> workers;
    workers.reserve(static_cast<size_t>(threadCount));

    for (int thread = 0; thread < threadCount; ++thread) {
        const int yStart = height * thread / threadCount;
        const int yEnd = height * (thread + 1) / threadCount;
        workers.emplace_back([&, yStart, yEnd, thread]() {
            stats = PhotonStats{};
            photonDebug = debugMode;
            for (int y = yStart; y < yEnd; ++y) {
                for (int x = 0; x < width; ++x) {
                    glm::vec3 colour(0.0f);
                    for (int sample = 0; sample < samples; ++sample) {
                        const int subpixel = sample % 4;
                        const float ox = (subpixel % 2 == 0) ? 0.25f : 0.75f;
                        const float oy = (subpixel / 2 == 0) ? 0.25f : 0.75f;
                        const float cameraX = (static_cast<float>(x) + ox - WIDTH / 2.0f) / (focalLength * scale);
                        const float cameraY = -(static_cast<float>(y) + oy - HEIGHT / 2.0f) / (focalLength * scale);
                        const glm::vec3 cameraDirection = glm::normalize(glm::vec3(cameraX, cameraY, -1.0f));
                        glm::vec3 origin = cameraPosition;
                        glm::vec3 direction = glm::normalize(
                            cameraOrientation * cameraDirection
                        );

                        if (aperture > 0.0f && samples > 1) {
                            const float angle =
                                (static_cast<float>(sample) + 0.5f) * 2.399963f;
                            const float radius = std::sqrt(
                                (static_cast<float>(sample) + 0.5f) /
                                static_cast<float>(samples)
                            ) * aperture;
                            const glm::vec3 lens =
                                right * std::cos(angle) * radius +
                                up * std::sin(angle) * radius;
                            const glm::vec3 focus =
                                cameraPosition + direction * (focusDistance /
                                    std::max(0.0001f, glm::dot(direction, -cameraOrientation[2])));
                            origin += lens;
                            direction = glm::normalize(focus - origin);
                        }

                        colour += cast(
                            origin,
                            direction,
                            0,
                            static_cast<size_t>(-1)
                        );
                    }

                    colour /= static_cast<float>(samples);
                    window.setPixelColour(
                        static_cast<size_t>(x),
                        static_cast<size_t>(y),
                        packChannels(colour.x, colour.y, colour.z)
                    );
                }
            }
            threadStats[thread] = stats;
        });
    }

    for (std::thread &worker : workers) {
        worker.join();
    }
    if (glass) {
        PhotonStats total;
        for (const PhotonStats &v : threadStats) {
            total.queries += v.queries; total.hits += v.hits; total.samples += v.samples;
            total.maxCount = std::max(total.maxCount, v.maxCount);
            total.maxRaw = std::max(total.maxRaw, v.maxRaw);
            total.maxFinal = std::max(total.maxFinal, v.maxFinal);
        }
        std::cout << "Gather: queries=" << total.queries << " nonzero=" << total.hits
            << " max_count=" << total.maxCount << " mean_count="
            << (total.queries ? static_cast<double>(total.samples)/total.queries : 0.0)
            << " max_raw=" << total.maxRaw << " max_final_delta=" << total.maxFinal << std::endl;
    }
}
