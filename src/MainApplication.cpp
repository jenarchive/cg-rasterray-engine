#include "Renderer.h"
#include "RedNoiseRenderer.h"
#include "ColourSpectrumRenderer.h"
#include "WireframeRenderer.h"
#include "RasterisationRenderer.h"
#include "RayTracingRenderer.h"
#include "OBJLoader.h"
#include <TextureMap.h>

#include <algorithm>
#include <array>
#include <utility>
#include <fstream>
#include <map>
#include <tuple>
#include <vector>
#include <iostream>
#include <exception>
#include <cmath>
#include <string>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include <glm/gtc/matrix_transform.hpp>

extern const int WIDTH = 640;
extern const int HEIGHT = 480;

std::vector<ModelTriangle> triangles;
std::vector<std::array<glm::vec3, 3>> vertexNormals;
std::vector<int> triangleTextureIds;
std::vector<TextureMap> sceneTextures;
TextureMap environmentTexture;
std::vector<Colour> palette;

glm::vec3 cameraPosition(0.0f, 0.0f, 4.0f);
glm::mat3 cameraOrientation(1.0f);
glm::vec3 lightPosition(1.7f, 2.5f, 2.5f);
bool softShadows = true;

DrawingWindow window = DrawingWindow(WIDTH, HEIGHT);

RedNoiseRenderer redNoise = RedNoiseRenderer();
ColourSpectrumRenderer colourSpectrum = ColourSpectrumRenderer();

WireframeRenderer wireframe = WireframeRenderer(triangles);

RasterisationRenderer rasterisation = RasterisationRenderer(
    triangles,
    vertexNormals,
    triangleTextureIds,
    sceneTextures
);

RayTracingRenderer rayTracer = RayTracingRenderer(
    triangles,
    vertexNormals,
    triangleTextureIds,
    sceneTextures
);

Renderer* currentRenderer = &rasterisation;

bool savingFrames = false;
bool lookAtEnabled = false;
bool animationEnabled = true;

glm::vec3 orbitCentre(0.0f, 0.05f, 0.45f);
float animationTime = 0.0f;

int frameCounter = 0;

const float cameraMoveSpeed = 3.2f;
const float cameraRotationSpeed = 2.0f;

void lookAtPoint(const glm::vec3 &target) {
    glm::vec3 direction = target - cameraPosition;

    if (glm::length(direction) < 0.0001f) {
        return;
    }

    glm::vec3 forward = glm::normalize(direction);

    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);

    if (std::abs(glm::dot(forward, worldUp)) > 0.999f) {
        worldUp = glm::vec3(0.0f, 0.0f, 1.0f);
    }

    glm::vec3 right = glm::normalize(
        glm::cross(forward, worldUp)
    );

    glm::vec3 up = glm::normalize(
        glm::cross(right, forward)
    );

    cameraOrientation = glm::mat3(
        right,
        up,
        -forward
    );
}

void updateLookAt() {
    lookAtPoint(glm::vec3(0.0f, 0.0f, 0.0f));
}

void stopAnimation() {
    animationEnabled = false;
}

void moveCamera(const glm::vec3 &direction) {
    stopAnimation();
    cameraPosition += direction * cameraMoveSpeed;

    if (lookAtEnabled) {
        updateLookAt();
    }
}

void rotateCamera(float angle, const glm::vec3 &axis, bool local) {
    stopAnimation();
    glm::mat3 previousOrientation = cameraOrientation;
    glm::mat4 rotation = glm::rotate(
        glm::mat4(1.0f),
        angle,
        axis
    );

    if (local) {
        cameraOrientation =
            cameraOrientation * glm::mat3(rotation);
    }
    else {
        cameraOrientation =
            glm::mat3(rotation) * cameraOrientation;
    }

    if (local) {
        glm::vec3 forward = -cameraOrientation[2];
        if (std::abs(forward.y) > 0.85f) {
            cameraOrientation = previousOrientation;
        }
    }
}

void orbitCamera(float angle) {
    stopAnimation();
    glm::mat4 rotation = glm::rotate(
        glm::mat4(1.0f),
        angle,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    cameraPosition = glm::vec3(
        rotation * glm::vec4(cameraPosition, 1.0f)
    );

    if (lookAtEnabled) {
        updateLookAt();
    }
    else {
        cameraOrientation =
            glm::mat3(rotation) * cameraOrientation;
    }
}

bool applyHeldCamera(float seconds) {
    const Uint8 *keys = SDL_GetKeyboardState(nullptr);
    const float distance = seconds;
    const float angle = cameraRotationSpeed * seconds;
    bool active = false;

    if (keys[SDL_SCANCODE_LEFT]) {
        moveCamera(cameraOrientation * glm::vec3(-distance, 0.0f, 0.0f));
        active = true;
    }
    if (keys[SDL_SCANCODE_RIGHT]) {
        moveCamera(cameraOrientation * glm::vec3(distance, 0.0f, 0.0f));
        active = true;
    }
    if (keys[SDL_SCANCODE_UP]) {
        moveCamera(cameraOrientation * glm::vec3(0.0f, distance, 0.0f));
        active = true;
    }
    if (keys[SDL_SCANCODE_DOWN]) {
        moveCamera(cameraOrientation * glm::vec3(0.0f, -distance, 0.0f));
        active = true;
    }
    if (keys[SDL_SCANCODE_EQUALS] || keys[SDL_SCANCODE_KP_PLUS]) {
        moveCamera(cameraOrientation * glm::vec3(0.0f, 0.0f, -distance));
        active = true;
    }
    if (keys[SDL_SCANCODE_MINUS] || keys[SDL_SCANCODE_KP_MINUS]) {
        moveCamera(cameraOrientation * glm::vec3(0.0f, 0.0f, distance));
        active = true;
    }
    if (keys[SDL_SCANCODE_A]) {
        lookAtEnabled = false;
        rotateCamera(angle, glm::vec3(0.0f, 1.0f, 0.0f), false);
        active = true;
    }
    if (keys[SDL_SCANCODE_D]) {
        lookAtEnabled = false;
        rotateCamera(-angle, glm::vec3(0.0f, 1.0f, 0.0f), false);
        active = true;
    }
    if (keys[SDL_SCANCODE_W]) {
        lookAtEnabled = false;
        rotateCamera(angle, glm::vec3(1.0f, 0.0f, 0.0f), true);
        active = true;
    }
    if (keys[SDL_SCANCODE_S] &&
        (keys[SDL_SCANCODE_LSHIFT] ||
         keys[SDL_SCANCODE_RSHIFT])) {
        lookAtEnabled = false;
        rotateCamera(-angle, glm::vec3(1.0f, 0.0f, 0.0f), true);
        active = true;
    }
    if (keys[SDL_SCANCODE_COMMA]) {
        orbitCamera(angle);
        active = true;
    }
    if (keys[SDL_SCANCODE_PERIOD]) {
        orbitCamera(-angle);
        active = true;
    }

    return active;
}

void selectRayTracingMode(RayShadeMode mode) {
    rayTracer.shadeMode = mode;
    currentRenderer = &rayTracer;

    const char *name = mode == RayShadeMode::Flat ? "Flat Shading" :
        mode == RayShadeMode::Gouraud ? "Gouraud Shading" : "Phong Shading";
    std::cout << "Rendering Mode: " << name << std::endl;
}

void reportRayTracingFeature() {
    if (currentRenderer != &rayTracer) {
        std::cout << "Setting saved. Select ray tracing mode (3, 4 or 5) to view this effect." << std::endl;
    }
}

void handleEvent(SDL_Event event, DrawingWindow &window) {
    if (event.type == SDL_KEYDOWN) {
        const SDL_Keycode key = event.key.keysym.sym;
        const SDL_Scancode scancode = event.key.keysym.scancode;
        const bool shifted = (event.key.keysym.mod & KMOD_SHIFT) != 0;

        if (event.key.repeat != 0) {
            return;
        }

        if (key == SDLK_l) {
            stopAnimation();
            lookAtEnabled = !lookAtEnabled;

            if (lookAtEnabled) {
                updateLookAt();
            }
        }
        else if (scancode == SDL_SCANCODE_1 || key == SDLK_KP_1) {
            currentRenderer = &wireframe;
            std::cout << "Rendering Mode: Wireframe" << std::endl;
        }
        else if (scancode == SDL_SCANCODE_2 || key == SDLK_KP_2) {
            currentRenderer = &rasterisation;
            std::cout << "Rendering Mode: Rasterisation" << std::endl;
        }
        else if (scancode == SDL_SCANCODE_3 || key == SDLK_KP_3) {
            selectRayTracingMode(RayShadeMode::Flat);
        }
        else if (scancode == SDL_SCANCODE_4 || key == SDLK_KP_4) {
            selectRayTracingMode(RayShadeMode::Gouraud);
        }
        else if (scancode == SDL_SCANCODE_5 || key == SDLK_KP_5) {
            selectRayTracingMode(RayShadeMode::Phong);
        }
        else if (scancode == SDL_SCANCODE_S && !shifted) {
            softShadows = !softShadows;
            std::cout << "Shadows: " << (softShadows ? "Soft" : "Hard") << std::endl;
        }
        else if (scancode == SDL_SCANCODE_M) {
            rayTracer.metal = !rayTracer.metal;
            reportRayTracingFeature();
            std::cout << "Metal: " << (rayTracer.metal ? "ON" : "OFF") << std::endl;
        }
        else if (scancode == SDL_SCANCODE_F) {
            rayTracer.depthOfField = !rayTracer.depthOfField;
            reportRayTracingFeature();
            std::cout << "Depth of Field: " << (rayTracer.depthOfField ? "ON" : "OFF") << std::endl;
        }
        else if (scancode == SDL_SCANCODE_R) {
            rayTracer.reflections = !rayTracer.reflections;
            reportRayTracingFeature();
            std::cout << "Reflection: " << (rayTracer.reflections ? "ON" : "OFF") << std::endl;
        }
        else if (scancode == SDL_SCANCODE_G) {
            rayTracer.glass = !rayTracer.glass;
            reportRayTracingFeature();
            std::cout << "Glass: " << (rayTracer.glass ? "ON" : "OFF") << std::endl;
        }
        else if (scancode == SDL_SCANCODE_E) {
            rayTracer.environment = !rayTracer.environment;
            reportRayTracingFeature();
            std::cout << "Environment: " << (rayTracer.environment ? "ON" : "OFF") << std::endl;
        }
        else if (key == SDLK_SPACE) {
            animationEnabled = !animationEnabled;
            if (animationEnabled) {
                lookAtEnabled = false;
            }
            std::cout << "Animation: " << (animationEnabled ? "Resumed" : "Paused") << std::endl;
        }
        else if (key == SDLK_TAB) {
            savingFrames = !savingFrames;
        }
        else if (key == SDLK_RETURN) {
            window.toggleFullscreen();
        }
        else if (key == SDLK_ESCAPE) {
            window.exitCleanly();
        }
    }
    else if (event.type == SDL_QUIT) {
        window.exitCleanly();
    }
}

struct AnimatedGroup {
    size_t first, end;
    glm::vec3 centre;
};
std::vector<AnimatedGroup> animatedGroups;
std::vector<ModelTriangle> restTriangles;
std::vector<std::array<glm::vec3, 3>> restNormals;

void registerGroup(size_t first) {
    if (first == triangles.size()) return;
    glm::vec3 lo = triangles[first].vertices[0], hi = lo;
    for (size_t i = first; i < triangles.size(); ++i) {
        for (const glm::vec3 &v : triangles[i].vertices) {
            lo = glm::min(lo, v);
            hi = glm::max(hi, v);
        }
    }
    animatedGroups.push_back(AnimatedGroup{first, triangles.size(), (lo + hi) * 0.5f});
}

void addFloor() {
    const float floorY = -1.2f;
    const Colour floorColour("floor", 101, 109, 124);
    const glm::vec3 a(-180.0f, floorY, -18.0f);
    const glm::vec3 b(-180.0f, floorY, 18.0f);
    const glm::vec3 c(180.0f, floorY, -18.0f);
    const glm::vec3 d(180.0f, floorY, 18.0f);

    triangles.emplace_back(a, b, d, floorColour);
    triangles.emplace_back(a, d, c, floorColour);
    triangleTextureIds.push_back(-1);
    triangleTextureIds.push_back(-1);
}

void appendObject(LoadedObject object) {
    const int textureBase = static_cast<int>(sceneTextures.size());

    for (const TextureMap &texture : object.textures) {
        sceneTextures.push_back(texture);
    }

    for (ModelTriangle &triangle : object.triangles) {
        triangles.push_back(triangle);
    }

    for (int textureId : object.textureIds) {
        triangleTextureIds.push_back(
            textureId < 0 ? -1 : textureId + textureBase
        );
    }
}

void addLogo() {
    LoadedObject logo = loadObject("hackspace/logo.obj");

    if (logo.triangles.empty()) {
        return;
    }

    glm::vec3 minimum = logo.triangles[0].vertices[0];
    glm::vec3 maximum = minimum;

    for (const ModelTriangle &triangle : logo.triangles) {
        for (int vertex = 0; vertex < 3; ++vertex) {
            minimum = glm::min(minimum, triangle.vertices[vertex]);
            maximum = glm::max(maximum, triangle.vertices[vertex]);
        }
    }

    const float scale = 0.0038f;
    const glm::vec3 centre = (minimum + maximum) * 0.5f;
    const glm::mat3 turn = glm::mat3(glm::rotate(
        glm::mat4(1.0f),
        0.0f,
        glm::vec3(0.0f, 1.0f, 0.0f)
    ));
    const glm::vec3 placed(
        0.0f,
        2.65f,
        -0.95f
    );

    for (ModelTriangle &triangle : logo.triangles) {
        for (int vertex = 0; vertex < 3; ++vertex) {
            triangle.vertices[vertex] =
                turn * ((triangle.vertices[vertex] - centre) * scale) + placed;
        }

        const glm::vec3 normal = glm::cross(
            triangle.vertices[1] - triangle.vertices[0],
            triangle.vertices[2] - triangle.vertices[0]
        );

        if (normal.z < 0.0f) {
            std::swap(triangle.vertices[1], triangle.vertices[2]);
            std::swap(triangle.texturePoints[1], triangle.texturePoints[2]);
        }
    }

    appendObject(std::move(logo));
}

void addSphere() {
    const float scale = 0.35f;
    const glm::vec3 sphereCentre(0.0f, 1.5f, 1.0f);
    const glm::vec3 placed(-0.15f, -0.85f, 1.85f);
    LoadedObject sphere = loadObject("sphere/sphere.obj");

    for (ModelTriangle &triangle : sphere.triangles) {
        triangle.colour.name = "decorative_sphere";
        for (int vertex = 0; vertex < 3; ++vertex) {
            triangle.vertices[vertex] =
                (triangle.vertices[vertex] - sphereCentre) * scale + placed;
        }
    }

    appendObject(std::move(sphere));
}

void addMetalSpheres() {
    const LoadedObject source = loadObject("sphere/sphere.obj");
    if (source.triangles.empty()) {
        return;
    }

    glm::vec3 minimum = source.triangles.front().vertices[0];
    glm::vec3 maximum = minimum;
    for (const ModelTriangle &triangle : source.triangles) {
        for (const glm::vec3 &vertex : triangle.vertices) {
            minimum = glm::min(minimum, vertex);
            maximum = glm::max(maximum, vertex);
        }
    }

    const glm::vec3 centre = (minimum + maximum) * 0.5f;
    const float diameter = maximum.y - minimum.y;
    if (diameter < 0.000001f) {
        return;
    }

    const float radius = 0.31f;
    const float scale = 2.0f * radius / diameter;
    const Colour materials[4] = {
        Colour("metal_chrome", 190, 195, 200),
        Colour("metal_gold", 220, 170, 65),
        Colour("metal_copper", 200, 105, 70),
        Colour("metal_aluminium", 165, 175, 185)
    };

    for (int index = 0; index < 4; ++index) {
        LoadedObject sphere = source;
        const float xs[] = {-1.65f, -1.12f, 1.12f, 1.65f};
        const float zs[] = {0.35f, 1.40f, 1.40f, 0.35f};
        const glm::vec3 placed(xs[index], -1.2f + radius, zs[index]);
        sphere.textures.clear();
        sphere.textureIds.assign(sphere.triangles.size(), -1);

        for (ModelTriangle &triangle : sphere.triangles) {
            triangle.colour = materials[index];
            for (glm::vec3 &vertex : triangle.vertices) {
                vertex = (vertex - centre) * scale + placed;
            }
        }

        const size_t first = triangles.size();
        appendObject(std::move(sphere));
        registerGroup(first);
    }
}

void addPedestal() {
    const int segments = 64;
    const float radius = 1.02f;
    const float bottom = -1.2f;
    const float top = -0.98f;
    const Colour side("pedestal", 80, 88, 102);
    const Colour cap("pedestal", 105, 113, 127);
    for (int i = 0; i < segments; ++i) {
        const float a = 6.2831853f * i / segments;
        const float b = 6.2831853f * (i + 1) / segments;
        const glm::vec3 p(radius * std::cos(a), bottom, radius * std::sin(a));
        const glm::vec3 q(radius * std::cos(b), bottom, radius * std::sin(b));
        const glm::vec3 u(p.x, top, p.z), v(q.x, top, q.z);
        triangles.emplace_back(p, u, v, side);
        triangles.emplace_back(p, v, q, side);
        triangles.emplace_back(glm::vec3(0, top, 0), v, u, cap);
        triangleTextureIds.insert(triangleTextureIds.end(), 3, -1);
    }
}

void computeFaceNormals() {
    for (ModelTriangle &triangle : triangles) {
        const glm::vec3 edge1 = triangle.vertices[1] - triangle.vertices[0];
        const glm::vec3 edge2 = triangle.vertices[2] - triangle.vertices[0];
        const glm::vec3 normal = glm::cross(edge1, edge2);
        const float length = glm::length(normal);

        triangle.normal = length < 0.000001f
            ? glm::vec3(0.0f, 1.0f, 0.0f)
            : normal / length;
    }
}

std::tuple<int, int, int> positionKey(const glm::vec3 &vertex) {
    return std::make_tuple(
        static_cast<int>(std::round(vertex.x * 1000.0f)),
        static_cast<int>(std::round(vertex.y * 1000.0f)),
        static_cast<int>(std::round(vertex.z * 1000.0f))
    );
}

void computeVertexNormals() {
    computeFaceNormals();

    std::map<std::tuple<int, int, int>, glm::vec3> summedNormals;

    for (const ModelTriangle &triangle : triangles) {
        if ((triangle.colour.name == "floor" || triangle.colour.name == "pedestal")) {
            continue;
        }

        for (int vertex = 0; vertex < 3; ++vertex) {
            const auto key = positionKey(triangle.vertices[vertex]);
            auto entry = summedNormals.emplace(key, glm::vec3(0.0f));
            entry.first->second += triangle.normal;
        }
    }

    vertexNormals.resize(triangles.size());

    for (size_t index = 0; index < triangles.size(); ++index) {
        for (int vertex = 0; vertex < 3; ++vertex) {
            if ((triangles[index].colour.name == "floor" || triangles[index].colour.name == "pedestal")) {
                vertexNormals[index][vertex] = triangles[index].normal;
                continue;
            }

            const glm::vec3 sum = summedNormals[
                positionKey(triangles[index].vertices[vertex])
            ];
            const float length = glm::length(sum);
            vertexNormals[index][vertex] = length < 0.000001f
                ? triangles[index].normal
                : sum / length;
        }
    }
}

void placeDemonstrationCamera() {
    const float spin = 0.32f * animationTime;
    const float radius = 4.8f + 0.18f * std::sin(animationTime * 0.45f);
    const float height = 0.65f + 0.32f * std::sin(animationTime * 0.33f);

    cameraPosition = orbitCentre + glm::vec3(
        std::sin(spin) * radius,
        height,
        std::cos(spin) * radius
    );
    lookAtPoint(orbitCentre);
}


float smoothStep(float value) {
    const float t = std::max(0.0f, std::min(1.0f, value));
    return t * t * (3.0f - 2.0f * t);
}

struct VideoShot {
    float end;
    Renderer *renderer;
    RayShadeMode shade;
    bool soft, mirror, glass, metal, environment, dof;
    glm::vec3 target;
    float radius, height, angle;
};

void animateObjects(float time) {
    if (animatedGroups.size() != 7) return;
    const float pi = 3.14159265f;
    for (size_t g = 0; g < animatedGroups.size(); ++g) {
        const AnimatedGroup &group = animatedGroups[g];
        float angle = 0.0f;
        glm::vec3 shift(0.0f);
        if (g == 0) {
            angle = 2.0f * pi * smoothStep(time / 7.0f);
        } else if (g == 1) {
            const float phase = smoothStep((time - 22.0f) / 3.0f);
            shift.x = -0.42f * std::sin(pi * phase);
            shift.z = 0.15f * std::sin(pi * phase);
            const float lift = smoothStep((time - 21.0f) / 1.0f) * (1.0f - smoothStep((time - 25.0f) / 1.0f));
            shift.y = 0.25f * lift;
        } else if (g >= 2 && g <= 5) {
            const float phase = smoothStep((time - 15.0f - 0.30f * (g - 2)) / 1.7f);
            shift.y = (0.14f + 0.055f * (g - 2)) * std::sin(pi * phase);
        } else {
            const float phase = smoothStep((time - 27.0f) / 2.0f);
            shift.y = -0.85f * (1.0f - phase);
            shift.x = 2.35f * (1.0f - phase);
            angle = -0.22f * (1.0f - phase);
        }
        const glm::mat3 rotation(glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 1, 0)));
        for (size_t i = group.first; i < group.end; ++i) {
            for (int v = 0; v < 3; ++v) {
                triangles[i].vertices[v] = group.centre + rotation * (restTriangles[i].vertices[v] - group.centre) + shift;
                vertexNormals[i][v] = rotation * restNormals[i][v];
            }
            triangles[i].normal = rotation * restTriangles[i].normal;
        }
    }
    rayTracer.geometryChanged();
}

void placeVideoFrame(float time) {
    animateObjects(time);
    const glm::vec3 overview(0.0f, 0.38f, 0.45f);
    const glm::vec3 bunnyTarget(0.0f, -0.12f, 0.15f);
    const glm::vec3 finaleTarget(0.0f, 0.95f, 0.45f);
    const glm::vec3 metals(0.0f, -0.55f, 0.85f);
    const glm::vec3 glassTarget(0.10f, -0.40f, 1.75f);
    const VideoShot shots[] = {
        {2, &rasterisation, RayShadeMode::Phong, true,false,false,false,false,false, overview,5.10f,0.85f,-0.20f},
        {4, &wireframe, RayShadeMode::Flat, false,false,false,false,false,false, overview,5.10f,0.85f,-0.10f},
        {7, &rasterisation, RayShadeMode::Phong, true,false,false,false,false,false, bunnyTarget,3.85f,0.65f,0.05f},
        {9, &rayTracer, RayShadeMode::Flat, false,false,false,false,false,false, bunnyTarget,3.85f,0.65f,0.05f},
        {11, &rayTracer, RayShadeMode::Gouraud, false,false,false,false,false,false, bunnyTarget,3.85f,0.65f,0.05f},
        {13, &rayTracer, RayShadeMode::Phong, false,false,false,false,false,false, bunnyTarget,3.85f,0.65f,0.05f},
        {15, &rayTracer, RayShadeMode::Phong, true,false,false,false,false,false, bunnyTarget,3.85f,0.65f,0.05f},
        {18, &rayTracer, RayShadeMode::Phong, true,false,false,true,false,false, metals,3.55f,0.65f,-0.08f},
        {20, &rayTracer, RayShadeMode::Phong, true,false,false,true,true,false, metals,3.55f,0.65f,-0.08f},
        {22, &rayTracer, RayShadeMode::Phong, true,true,false,true,true,false, overview,5.10f,1.30f,0.05f},
        {25, &rayTracer, RayShadeMode::Phong, true,false,true,false,true,false, glassTarget,3.20f,2.15f,0.18f},
        {27, &rayTracer, RayShadeMode::Phong, true,false,false,true,true,true, overview,5.45f,0.85f,-0.08f},
        {30, &rayTracer, RayShadeMode::Phong, true,true,true,true,true,false, finaleTarget,7.40f,0.75f,0.0f}
    };
    const size_t count = sizeof(shots) / sizeof(shots[0]);
    size_t index = 0;
    while (index + 1 < count && time >= shots[index].end) ++index;
    const VideoShot &shot = shots[index];
    const VideoShot &previous = shots[index == 0 ? 0 : index - 1];
    const float start = index == 0 ? 0.0f : previous.end;
    const float blend = index == 10 ? 1.0f : smoothStep((time - start) / (index == 11 ? 0.65f : 0.8f));
    const glm::vec3 target = glm::mix(previous.target, shot.target, blend);
    float radius = previous.radius + (shot.radius - previous.radius) * blend;
    const float height = previous.height + (shot.height - previous.height) * blend;
    float angle = previous.angle + (shot.angle - previous.angle) * blend;
    if (index == 0) {
        const float intro = smoothStep(time / 2.0f);
        radius += 0.45f * (1.0f - intro);
        angle -= 0.12f * (1.0f - intro);
    }
    if (index == count - 1) {
        const float finale = smoothStep((time - start) / (shot.end - start));
        angle += 0.02f * smoothStep(finale / 0.75f);
        radius += 0.18f * smoothStep(finale / 0.75f);
    }
    cameraPosition = target + glm::vec3(std::sin(angle)*radius, height, std::cos(angle)*radius);
    lookAtPoint(target);
    orbitCentre = target;
    if (shot.dof) {
        orbitCentre = glm::mix(glm::vec3(-0.15f, -0.85f, 1.85f), glm::vec3(0.0f, -0.2f, 0.0f),
            smoothStep((time-start)/(shot.end-start)));
    }
    lightPosition = glm::vec3(1.35f, 2.0f, 2.5f);
    if (index == 10) {
        lightPosition = glm::vec3(-1.75f, 1.05f, 1.15f);
    }
    if (index == count - 1) {
        const float phase = smoothStep((time - start) / (shot.end - start));
        lightPosition.x += 0.65f * std::sin(phase * 3.14159265f);
        lightPosition.z -= 0.35f * phase;
    }
    currentRenderer = shot.renderer;
    rayTracer.shadeMode = shot.shade;
    softShadows = shot.soft;
    rayTracer.reflections = shot.mirror;
    rayTracer.glass = shot.glass;
    rayTracer.metal = shot.metal;
    rayTracer.environment = shot.environment;
    rayTracer.depthOfField = shot.dof;
}

int renderVideo(bool preview, int first, int last) {
    const std::string folder = preview ? "output/preview" : "output/frames";
    const int fps = preview ? 1 : 30;
    SDL_StopTextInput();
    for (int frame = first; frame < last; ++frame) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT ||
                (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) ||
                (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE)) {
                return 1;
            }
        }
        placeVideoFrame((static_cast<float>(frame) + 0.5f) / fps);
        currentRenderer->draw(window);
        window.renderFrame();
        std::ostringstream name;
        name << std::setfill('0') << std::setw(6) << frame << ".ppm";
        window.savePPM(folder, name.str());
        std::ifstream check(folder + "/" + name.str(), std::ios::binary | std::ios::ate);
        if (!check || check.tellg() < static_cast<std::streamoff>(WIDTH * HEIGHT * 3)) {
            std::cerr << "Frame write failed: " << folder << "/" << name.str() << std::endl;
            return 1;
        }
        std::cout << "Saved " << frame + 1 << " / " << 30 * fps << std::endl;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    const std::string option = argc > 1 ? argv[1] : "";
    const bool preview = option == "--preview-video";
    const bool offline = preview || option == "--render-video";
    int first = 0;
    int last = preview ? 30 : 900;
    if (argc > 1) {
        try {
            if (!offline || (argc != 2 && argc != 4)) throw std::invalid_argument("arguments");
            if (argc == 4) {
                first = std::stoi(argv[2]);
                last = std::stoi(argv[3]);
            }
            if (first < 0 || last <= first || last > (preview ? 30 : 900)) throw std::invalid_argument("range");
        } catch (const std::exception &) {
            std::cerr << "Usage: MainApplication [--preview-video|--render-video [first end-exclusive]]" << std::endl;
            return 1;
        }
    }

    try {
        environmentTexture = TextureMap("assets/studio.ppm");
        size_t first = triangles.size();
        LoadedObject bunny = loadObject("bunny/bunny.obj");
        for (ModelTriangle &triangle : bunny.triangles) {
            triangle.colour = Colour("bunny", 232, 228, 217);
            for (glm::vec3 &v : triangle.vertices) {
                v = (v - glm::vec3(1.0452765f, -1.09f, 1.0388675f)) * 0.82f + glm::vec3(0, -0.98f, 0);
            }
        }
        appendObject(std::move(bunny));
        registerGroup(first);
        first = triangles.size();
        addSphere();
        registerGroup(first);
        addMetalSpheres();
        first = triangles.size();
        addLogo();
        registerGroup(first);
        addFloor();
        addPedestal();
        computeVertexNormals();
        restTriangles = triangles;
        restNormals = vertexNormals;
        placeDemonstrationCamera();
    }
    catch (const std::exception &error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }

    if (offline) return renderVideo(preview, first, last);

    std::cout << "Rendering Mode: Rasterisation" << std::endl;
    std::cout << "Animation: Resumed" << std::endl;

    SDL_Event event;
    SDL_StopTextInput();
    uint32_t previousTick = SDL_GetTicks();

    while (true) {
        SDL_StopTextInput();

        const uint32_t now = SDL_GetTicks();
        const float elapsed = static_cast<float>(now - previousTick) / 1000.0f;
        const float seconds = std::min(0.05f, elapsed);
        const float cameraSeconds = std::min(0.1f, elapsed);
        previousTick = now;

        for (int eventCount = 0;
             eventCount < 64 && SDL_PollEvent(&event);
             ++eventCount) {
            if (event.type == SDL_TEXTINPUT ||
                event.type == SDL_TEXTEDITING) {
                continue;
            }
            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_CLOSE) {
                window.exitCleanly();
            }
            handleEvent(event, window);
        }

        if (!applyHeldCamera(cameraSeconds) && animationEnabled) {
            animationTime += seconds;
            placeDemonstrationCamera();
        }

        currentRenderer->draw(window);
        window.renderFrame();

        if (savingFrames) {
            std::string paddedCounter = std::to_string(frameCounter);

            while (paddedCounter.length() < 6) {
                paddedCounter = "0" + paddedCounter;
            }

            window.savePPM(
                "saved-frames",
                paddedCounter + ".ppm"
            );

            frameCounter++;
        }
    }

    return 0;
}