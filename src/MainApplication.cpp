#include "Renderer.h"
#include "RedNoiseRenderer.h"
#include "ColourSpectrumRenderer.h"
#include "WireframeRenderer.h"
#include "RasterisationRenderer.h"
#include "OBJLoader.h"

#include <fstream>
#include <vector>
#include <iostream>
#include <exception>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

extern const int WIDTH = 320;
extern const int HEIGHT = 240;

std::vector<ModelTriangle> triangles;
std::vector<Colour> palette;

glm::vec3 cameraPosition(0.0f, 0.0f, 4.0f);
glm::mat3 cameraOrientation(1.0f);
glm::vec3 lightPosition(1.7f, 2.5f, 2.5f);

DrawingWindow window = DrawingWindow(WIDTH, HEIGHT);

RedNoiseRenderer redNoise = RedNoiseRenderer();
ColourSpectrumRenderer colourSpectrum = ColourSpectrumRenderer();

WireframeRenderer wireframe = WireframeRenderer(triangles);

RasterisationRenderer rasterisation =
    RasterisationRenderer(triangles);

Renderer* currentRenderer = &rasterisation;

bool savingFrames = false;
bool lookAtEnabled = false;

int frameCounter = 0;

const float cameraMoveSpeed = 0.1f;
const float cameraRotationSpeed = 0.05f;

void updateLookAt() {
    glm::vec3 target(0.0f, 0.0f, 0.0f);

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

void moveCamera(const glm::vec3 &direction) {
    cameraPosition += direction * cameraMoveSpeed;

    if (lookAtEnabled) {
        updateLookAt();
    }
}

void rotateCamera(float angle, const glm::vec3 &axis, bool local) {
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

void handleEvent(SDL_Event event, DrawingWindow &window) {
    if (event.type == SDL_KEYDOWN) {
        SDL_Keycode key = event.key.keysym.sym;

        if (key == SDLK_LEFT) {
            moveCamera(
                cameraOrientation * glm::vec3(-1.0f, 0.0f, 0.0f)
            );
        }
        else if (key == SDLK_RIGHT) {
            moveCamera(
                cameraOrientation * glm::vec3(1.0f, 0.0f, 0.0f)
            );
        }
        else if (key == SDLK_UP) {
            moveCamera(
                cameraOrientation * glm::vec3(0.0f, 1.0f, 0.0f)
            );
        }
        else if (key == SDLK_DOWN) {
            moveCamera(
                cameraOrientation * glm::vec3(0.0f, -1.0f, 0.0f)
            );
        }
        else if (key == SDLK_EQUALS ||
                 key == SDLK_KP_PLUS) {
            moveCamera(
                cameraOrientation * glm::vec3(0.0f, 0.0f, -1.0f)
            );
        }
        else if (key == SDLK_MINUS ||
                 key == SDLK_KP_MINUS) {
            moveCamera(
                cameraOrientation * glm::vec3(0.0f, 0.0f, 1.0f)
            );
        }
        else if (event.key.keysym.scancode == SDL_SCANCODE_A) {
            lookAtEnabled = false;
            rotateCamera(
                cameraRotationSpeed,
                glm::vec3(0.0f, 1.0f, 0.0f),
                false
            );
        }
        else if (event.key.keysym.scancode == SDL_SCANCODE_D) {
            lookAtEnabled = false;
            rotateCamera(
                -cameraRotationSpeed,
                glm::vec3(0.0f, 1.0f, 0.0f),
                false
            );
        }
        else if (event.key.keysym.scancode == SDL_SCANCODE_W) {
            lookAtEnabled = false;
            rotateCamera(
                cameraRotationSpeed,
                glm::vec3(1.0f, 0.0f, 0.0f),
                true
            );
        }
        else if (event.key.keysym.scancode == SDL_SCANCODE_S) {
            lookAtEnabled = false;
            rotateCamera(
                -cameraRotationSpeed,
                glm::vec3(1.0f, 0.0f, 0.0f),
                true
            );
        }
        else if (key == SDLK_COMMA) {
            orbitCamera(cameraRotationSpeed);
        }
        else if (key == SDLK_PERIOD) {
            orbitCamera(-cameraRotationSpeed);
        }
        else if (key == SDLK_l) {
            lookAtEnabled = !lookAtEnabled;

            if (lookAtEnabled) {
                updateLookAt();
            }
        }
        else if (key == SDLK_1) {
            currentRenderer = &wireframe;
        }
        else if (key == SDLK_2) {
            currentRenderer = &rasterisation;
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

void addFloor() {
    const float floorY = -1.2f;
    const Colour floorColour("floor", 170, 170, 170);
    const glm::vec3 a(-1.4f, floorY, -0.5f);
    const glm::vec3 b(-1.4f, floorY, 2.7f);
    const glm::vec3 c(2.8f, floorY, -0.5f);
    const glm::vec3 d(2.8f, floorY, 2.7f);

    triangles.emplace_back(a, b, d, floorColour);
    triangles.emplace_back(a, d, c, floorColour);
}

void addSphere() {
    const float scale = 0.35f;
    const glm::vec3 sphereCentre(0.0f, 1.5f, 1.0f);
    const glm::vec3 placed(-0.55f, -0.85f, 1.05f);
    const std::vector<ModelTriangle> sphere = loadOBJ("sphere/sphere.obj");

    for (ModelTriangle triangle : sphere) {
        for (int vertex = 0; vertex < 3; ++vertex) {
            triangle.vertices[vertex] =
                (triangle.vertices[vertex] - sphereCentre) * scale + placed;
        }
        triangles.push_back(triangle);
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

int main(int argc, char *argv[]) {
    try {
        triangles = loadOBJ("bunny/bunny.obj");
        addSphere();
        addFloor();
        computeFaceNormals();
    }
    catch (const std::exception &error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }

    SDL_Event event;
    SDL_StopTextInput();

    while (true) {
        SDL_StopTextInput();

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