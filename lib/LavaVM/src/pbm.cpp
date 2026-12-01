#include "pbm.h"

#include <string>

namespace lava {

bool packPbm1(const std::vector<uint8_t>& pixels,
              uint16_t width, uint16_t height,
              std::vector<uint8_t>& output) {
    output.clear();
    if (width == 0 || height == 0 || width % 8 != 0 ||
        pixels.size() != static_cast<size_t>(width) * height) {
        return false;
    }

    const std::string header = "P4\n" + std::to_string(width) + " " +
                               std::to_string(height) + "\n";
    output.insert(output.end(), header.begin(), header.end());
    output.reserve(output.size() + pixels.size() / 8);

    for (uint16_t y = 0; y < height; ++y) {
        for (uint16_t x = 0; x < width; x += 8) {
            uint8_t packed = 0;
            for (uint8_t bit = 0; bit < 8; ++bit) {
                if (pixels[static_cast<size_t>(y) * width + x + bit] != 0) {
                    packed |= static_cast<uint8_t>(0x80 >> bit);
                }
            }
            output.push_back(packed);
        }
    }
    return true;
}

namespace {

bool parseDimension(const std::vector<uint8_t>& data, size_t& position, uint16_t& value) {
    if (position >= data.size() || data[position] < '0' || data[position] > '9') return false;
    uint32_t parsed = 0;
    while (position < data.size() && data[position] >= '0' && data[position] <= '9') {
        parsed = parsed * 10 + static_cast<uint8_t>(data[position] - '0');
        if (parsed > 65535) return false;
        ++position;
    }
    if (parsed == 0) return false;
    value = static_cast<uint16_t>(parsed);
    return true;
}

} // namespace

bool unpackPbm1(const std::vector<uint8_t>& pbm,
                std::vector<uint8_t>& pixels,
                uint16_t& width, uint16_t& height) {
    pixels.clear();
    width = height = 0;
    if (pbm.size() < 4 || pbm[0] != 'P' || pbm[1] != '4' || pbm[2] != '\n') return false;

    size_t position = 3;
    uint16_t parsed_width, parsed_height;
    if (!parseDimension(pbm, position, parsed_width)) return false;
    if (position >= pbm.size() || pbm[position++] != ' ') return false;
    if (!parseDimension(pbm, position, parsed_height)) return false;
    if (position >= pbm.size() || pbm[position++] != '\n') return false;
    if (parsed_width % 8 != 0) return false;

    const size_t payload_size = static_cast<size_t>(parsed_width / 8) * parsed_height;
    if (pbm.size() - position != payload_size) return false;

    pixels.resize(static_cast<size_t>(parsed_width) * parsed_height, 0);
    for (uint16_t y = 0; y < parsed_height; ++y) {
        for (uint16_t x = 0; x < parsed_width; x += 8) {
            const uint8_t packed = pbm[position++];
            for (uint8_t bit = 0; bit < 8; ++bit) {
                pixels[static_cast<size_t>(y) * parsed_width + x + bit] =
                    (packed & (0x80 >> bit)) ? 1 : 0;
            }
        }
    }
    width = parsed_width;
    height = parsed_height;
    return true;
}

} // namespace lava
