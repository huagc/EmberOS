#pragma once

#include <cstdint>
#include <cstring>

namespace lava {

// Expand one opaque 1bpp source row block into the byte-per-pixel canvas.
// This is the common Shenzhou map path: graph mode 1, overwrite, no mirror,
// fully on-screen. The nibble table turns each source byte into eight
// destination bytes without a per-pixel bit test.
inline void writeBlock1bppOpaque(uint8_t* dest, int32_t dest_stride,
                                 const uint8_t* src, int32_t src_stride,
                                 int32_t width, int32_t height)
{
    static constexpr uint8_t kExpand[16][4] = {
        {0, 0, 0, 0}, {0, 0, 0, 1}, {0, 0, 1, 0}, {0, 0, 1, 1},
        {0, 1, 0, 0}, {0, 1, 0, 1}, {0, 1, 1, 0}, {0, 1, 1, 1},
        {1, 0, 0, 0}, {1, 0, 0, 1}, {1, 0, 1, 0}, {1, 0, 1, 1},
        {1, 1, 0, 0}, {1, 1, 0, 1}, {1, 1, 1, 0}, {1, 1, 1, 1},
    };
    if (dest == nullptr || src == nullptr || width <= 0 || height <= 0) {
        return;
    }
    for (int32_t row = 0; row < height; ++row) {
        const uint8_t* source = src + static_cast<size_t>(row) * src_stride;
        uint8_t* out = dest + static_cast<size_t>(row) * dest_stride;
        int32_t remaining = width;
        while (remaining >= 8) {
            const uint8_t byte = *source++;
            std::memcpy(out, kExpand[byte >> 4], 4);
            std::memcpy(out + 4, kExpand[byte & 0x0f], 4);
            out += 8;
            remaining -= 8;
        }
        if (remaining > 0) {
            const uint8_t byte = *source;
            for (int32_t bit = 0; bit < remaining; ++bit) {
                out[bit] = static_cast<uint8_t>((byte >> (7 - bit)) & 1u);
            }
        }
    }
}

} // namespace lava
