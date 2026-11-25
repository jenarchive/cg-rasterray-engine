#include <array>
#include <algorithm>
#include <cstdlib>
#include "DrawingWindow.h"

DrawingWindow::DrawingWindow() {}

DrawingWindow::DrawingWindow(int w, int h)
    : width(w), height(h), pixelBuffer(w * h) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0)
        printMessageAndQuit("Could not initialise SDL: ", SDL_GetError());

    uint32_t flags = SDL_WINDOW_OPENGL;
    int ANYWHERE = SDL_WINDOWPOS_UNDEFINED;

    window = SDL_CreateWindow(
        "COMS30020",
        ANYWHERE,
        ANYWHERE,
        width,
        height,
        flags
    );

    if (!window)
        printMessageAndQuit("Could not set video mode: ", SDL_GetError());

    flags = SDL_RENDERER_SOFTWARE;

    renderer = SDL_CreateRenderer(window, -1, flags);

    if (!renderer)
        printMessageAndQuit("Could not create renderer: ", SDL_GetError());

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
    SDL_RenderSetLogicalSize(renderer, width, height);

    int PIXELFORMAT = SDL_PIXELFORMAT_ARGB8888;

    texture = SDL_CreateTexture(
        renderer,
        PIXELFORMAT,
        SDL_TEXTUREACCESS_STATIC,
        width,
        height
    );

    if (!texture)
        printMessageAndQuit("Could not allocate texture: ", SDL_GetError());

    SDL_StopTextInput();
}

void DrawingWindow::renderFrame() {
    SDL_UpdateTexture(
        texture,
        nullptr,
        pixelBuffer.data(),
        width * sizeof(uint32_t)
    );

    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
}

void DrawingWindow::saveBMP(
    const std::string &foldername,
    const std::string &filename
) const {
    auto surface = SDL_CreateRGBSurfaceFrom(
        (void *)pixelBuffer.data(),
        width,
        height,
        32,
        width * sizeof(uint32_t),
        0x00FF0000,
        0x0000FF00,
        0x000000FF,
        0xFF000000
    );

    if (!surface) {
        std::cerr << SDL_GetError() << std::endl;
        return;
    }

    std::string entirePath = foldername + separator + filename;

    if (SDL_SaveBMP(surface, entirePath.c_str()) != 0)
        std::cerr << SDL_GetError() << std::endl;

    SDL_FreeSurface(surface);
}

void DrawingWindow::savePPM(
    const std::string &foldername,
    const std::string &filename
) const {
    std::ofstream outputStream(
        foldername + separator + filename,
        std::ios::out | std::ios::binary
    );

    if (!outputStream) {
        std::cerr << "Could not save frame: "
                  << filename << std::endl;
        return;
    }

    outputStream << "P6\n";
    outputStream << width << " " << height << "\n";
    outputStream << "255\n";

    for (size_t i = 0; i < width * height; i++) {
        std::array<char, 3> rgb {{
            static_cast<char>((pixelBuffer[i] >> 16) & 0xFF),
            static_cast<char>((pixelBuffer[i] >> 8) & 0xFF),
            static_cast<char>(pixelBuffer[i] & 0xFF)
        }};

        outputStream.write(rgb.data(), 3);
    }

    outputStream.close();
}

void DrawingWindow::exitCleanly() {
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    printMessageAndQuit("Exiting", nullptr);
}

bool DrawingWindow::pollForInputEvents(SDL_Event &event) {
    if (!SDL_PollEvent(&event))
        return false;

    if (event.type == SDL_QUIT)
        exitCleanly();

    if (
        event.type == SDL_KEYDOWN &&
        event.key.keysym.sym == SDLK_ESCAPE
    )
        exitCleanly();

    if (
        event.type == SDL_WINDOWEVENT &&
        event.window.event == SDL_WINDOWEVENT_CLOSE
    )
        exitCleanly();

    return true;
}

void DrawingWindow::toggleFullscreen() {
    uint32_t flags = isFullscreen
        ? 0
        : SDL_WINDOW_FULLSCREEN_DESKTOP;

    if (SDL_SetWindowFullscreen(window, flags) == 0)
        isFullscreen = !isFullscreen;
    else
        std::cerr << SDL_GetError() << std::endl;
}

void DrawingWindow::setPixelColour(
    size_t x,
    size_t y,
    uint32_t colour
) {
    if (x < width && y < height)
        pixelBuffer[y * width + x] = colour;
}

uint32_t DrawingWindow::getPixelColour(
    size_t x,
    size_t y
) {
    if (x >= width || y >= height)
        return 0;

    return pixelBuffer[y * width + x];
}

void DrawingWindow::clearPixels() {
    std::fill(
        pixelBuffer.begin(),
        pixelBuffer.end(),
        0
    );
}

void printMessageAndQuit(
    const std::string &message,
    const char *error
) {
    if (error == nullptr) {
        std::cout << message << std::endl;
        exit(0);
    } else {
        std::cerr << message << " " << error << std::endl;
        exit(1);
    }
}