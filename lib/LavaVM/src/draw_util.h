#pragma once

#include <cstdint>

namespace lava {

// 1bpp palette readback: white is a nonzero RGB565 value (0xFFFF), black is 0.
// Convert a readback pixel into the opposite palette index: white -> black (1),
// black -> white (0).
inline uint32_t invertedPaletteColor(uint32_t readback) {
    return readback != 0 ? 1u : 0u;
}

} // namespace lava
