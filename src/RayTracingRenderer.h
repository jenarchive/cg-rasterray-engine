#pragma once

#include "Renderer.h"
#include <TextureMap.h>
#include <array>
#include <unordered_map>
#include <vector>

enum class RayShadeMode {
    Flat,
    Gouraud,
    Phong
};

class RayTracingRenderer : public Renderer {
public:
    RayShadeMode shadeMode;
    bool reflections;
    bool glass;
    bool metal;
    bool environment;
    bool depthOfField;

    RayTracingRenderer(
        const std::vector<ModelTriangle> &triangles,
        const std::vector<std::array<glm::vec3, 3>> &vertexNormals,
        const std::vector<int> &textureIds,
        const std::vector<TextureMap> &textures
    );

    void draw(DrawingWindow &window) override;
    void geometryChanged();

private:
    struct Box {
        glm::vec3 minimum;
        glm::vec3 maximum;
    };

    struct Node {
        Box bounds;
        int left;
        int right;
        int start;
        int count;
    };

    struct Hit {
        bool found;
        float distance;
        size_t index;
        float weight1;
        float weight2;
    };

    struct Photon {
        glm::vec3 position;
        glm::vec3 flux;
        glm::vec3 normal;
    };

    const std::vector<ModelTriangle> &triangles;
    const std::vector<std::array<glm::vec3, 3>> &vertexNormals;
    const std::vector<int> &textureIds;
    const std::vector<TextureMap> &textures;

    std::vector<int> orderedTriangles;
    std::vector<Node> nodes;
    std::vector<std::array<float, 3>> vertexDiffuse;
    std::vector<Photon> photons;
    std::unordered_map<long long, std::vector<int>> photonCells;
    std::unordered_map<long long, std::vector<int>> indirectCells;
    float photonCellSize;
    bool photonsCached;
    bool cachedGlass;
    glm::vec3 cachedLight;
    int primaryShadowSamples;

    bool isDecorativeSphere(const ModelTriangle &triangle) const;
    glm::vec3 centroid(size_t index) const;
    int buildNode(int start, int count);
    void buildHierarchy();
    void refitNode(int index);

    bool bounded(
        const glm::vec3 &origin,
        const glm::vec3 &inverseDirection,
        const glm::vec3 &direction,
        const Box &box,
        float maximumDistance
    ) const;

    bool nearestTriangle(
        const glm::vec3 &origin,
        const glm::vec3 &direction,
        float maximumDistance,
        size_t ignored,
        bool ignoreGlass,
        Hit &hit
    ) const;

    bool blocked(
        const glm::vec3 &origin,
        const glm::vec3 &direction,
        float maximumDistance,
        size_t ignored
    ) const;

    glm::vec3 surfaceAlbedo(const Hit &hit) const;
    glm::vec3 shadingNormal(const Hit &hit, bool smooth) const;
    float visibility(
        const glm::vec3 &point,
        const glm::vec3 &normal,
        size_t triangleIndex,
        int sampleCount
    ) const;
    float diffuseTerm(
        const glm::vec3 &point,
        const glm::vec3 &normal,
        size_t triangleIndex,
        float &specular,
        int sampleCount
    ) const;

    glm::vec3 background(const glm::vec3 &direction) const;
    long long photonKey(const glm::vec3 &point) const;
    glm::vec3 gatherPhotons(const glm::vec3 &point, const glm::vec3 &normal) const;
    void depositPhotons();
    glm::vec3 cast(
        const glm::vec3 &origin,
        const glm::vec3 &direction,
        int depth,
        size_t ignored
    ) const;
};
