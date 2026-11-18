#include "Renderer.h"
#include "RedNoiseRenderer.h"
#include "ColourSpectrumRenderer.h"
#include "WireframeRenderer.h"
#include "OBJLoader.h"

#include <fstream>
#include <vector>
#include <iostream>
#include <exception>

extern const int WIDTH = 320;
extern const int HEIGHT = 240;

std::vector<ModelTriangle> triangles;
std::vector<Colour> palette;

glm::vec3 cameraPosition(0.0f, 0.0f, 4.0f);
glm::mat3 cameraOrientation(1.0f);
glm::vec3 lightPosition(0.0f, 0.8f, 0.0f);

DrawingWindow window = DrawingWindow(WIDTH, HEIGHT);

RedNoiseRenderer redNoise = RedNoiseRenderer();
ColourSpectrumRenderer colourSpectrum = ColourSpectrumRenderer();
WireframeRenderer wireframe = WireframeRenderer(triangles);

Renderer* currentRenderer = &wireframe;

bool savingFrames = false;
int frameCounter = 0;

void handleEvent(SDL_Event event, DrawingWindow &window) {
    if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDLK_LEFT) {
            std::cout << "LEFT" << std::endl;
        }
        else if (event.key.keysym.sym == SDLK_RIGHT) {
            std::cout << "RIGHT" << std::endl;
        }
        else if (event.key.keysym.sym == SDLK_UP) {
            std::cout << "UP" << std::endl;
        }
        else if (event.key.keysym.sym == SDLK_DOWN) {
            std::cout << "DOWN" << std::endl;
        }
        else if (event.key.keysym.sym == SDLK_u) {
            std::cout << "U" << std::endl;
        }
        else if (event.key.keysym.sym == SDLK_f) {
            std::cout << "F" << std::endl;
        }
        else if (event.key.keysym.sym == SDLK_1) {
            currentRenderer = &wireframe;
        }
        else if (event.key.keysym.sym == SDLK_TAB) {
            savingFrames = !savingFrames;
        }
        else if (event.key.keysym.sym == SDLK_RETURN) {
            window.toggleFullscreen();
        }
        else if (event.key.keysym.sym == SDLK_ESCAPE) {
            window.exitCleanly();
        }
    }
    else if (event.type == SDL_QUIT) {
        window.exitCleanly();
    }
}

int main(int argc, char *argv[]) {
    try {
        triangles = loadOBJ("bunny/bunny.obj");
    }
    catch (const std::exception &error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }

    SDL_Event event;

    while (true) {
        if (window.pollForInputEvents(event)) {
            handleEvent(event, window);
        }

        currentRenderer->draw(window);
        window.renderFrame();

        if (savingFrames) {
            std::string paddedCounter = std::to_string(frameCounter);

            while (paddedCounter.length() < 6) {
                paddedCounter = "0" + paddedCounter;
            }

            window.savePPM("saved-frames", paddedCounter + ".ppm");
            window.saveBMP("saved-frames", paddedCounter + ".bmp");

            frameCounter++;
        }
    }

    return 0;
}