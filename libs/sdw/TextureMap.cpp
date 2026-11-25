#include "TextureMap.h"
#include <limits>
#include <cctype>

namespace {
    std::string readToken(std::istream &input) {
        std::string token;

        while (input >> token) {
            if (!token.empty() && token[0] == '#') {
                input.ignore(
                    std::numeric_limits<std::streamsize>::max(),
                    '\n'
                );
                continue;
            }

            return token;
        }

        throw std::runtime_error("Invalid PPM header");
    }

    size_t readPositiveInteger(std::istream &input) {
        std::string token = readToken(input);
        size_t parsed = 0;

        for (char c : token) {
            if (!std::isdigit(static_cast<unsigned char>(c)))
                throw std::runtime_error("Invalid PPM value");
        }

        unsigned long long value = std::stoull(token, &parsed);

        if (
            parsed != token.size() ||
            value == 0 ||
            value > std::numeric_limits<size_t>::max()
        )
            throw std::runtime_error("Invalid PPM value");

        return static_cast<size_t>(value);
    }
}

TextureMap::TextureMap() = default;

TextureMap::TextureMap(const std::string &filename) {
    std::ifstream inputStream(filename, std::ios::binary);

    if (!inputStream)
        throw std::runtime_error(
            "Could not open texture: " + filename
        );

    if (readToken(inputStream) != "P6")
        throw std::runtime_error(
            "Unsupported PPM format: " + filename
        );

    width = readPositiveInteger(inputStream);
    height = readPositiveInteger(inputStream);

    size_t maxValue = readPositiveInteger(inputStream);

    if (maxValue != 255)
        throw std::runtime_error(
            "Unsupported PPM colour range: " + filename
        );

    int separator = inputStream.get();

    if (
        separator == EOF ||
        !std::isspace(static_cast<unsigned char>(separator))
    )
        throw std::runtime_error(
            "Invalid PPM header: " + filename
        );

    if (separator == '\r' && inputStream.peek() == '\n')
        inputStream.get();

    if (width > pixels.max_size() / height)
        throw std::runtime_error(
            "Invalid texture dimensions: " + filename
        );

    pixels.resize(width * height);

    for (size_t i = 0; i < pixels.size(); ++i) {
        int red = inputStream.get();
        int green = inputStream.get();
        int blue = inputStream.get();

        if (red == EOF || green == EOF || blue == EOF)
            throw std::runtime_error(
                "Incomplete texture data: " + filename
            );

        pixels[i] =
            0xFF000000u |
            (static_cast<uint32_t>(red) << 16) |
            (static_cast<uint32_t>(green) << 8) |
            static_cast<uint32_t>(blue);
    }
}

std::ostream &operator<<(
    std::ostream &os,
    const TextureMap &map
) {
    os << "(" << map.width << " x " << map.height << ")";
    return os;
}