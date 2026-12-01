#pragma once

#include <cstdint>
#include <cstring>
#include <utility>

namespace lava {

// LavaX XDraw modes 0..5 on the offscreen byte-per-pixel canvas.
//
// The reference VM first snapshots the canvas and then writes every pixel.
// These in-place forms are equivalent for modes 0..5, but avoid the per-call
// full-canvas allocation and copy. The caller keeps the mode 6 (visible ->
// work) path separate.
inline void xdrawBuffer(uint8_t* work, int32_t width, int32_t height,
                        int32_t mode, uint8_t fill)
{
    if (work == nullptr || width <= 0 || height <= 0) return;
    const size_t w = static_cast<size_t>(width);
    const size_t h = static_cast<size_t>(height);
    switch (mode) {
    case 0: // dest(x,y) = source(x+1,y); the last column is fill
        for (size_t y = 0; y < h; ++y) {
            uint8_t* row = work + y * w;
            if (w > 1) std::memmove(row, row + 1, w - 1);
            row[w - 1] = fill;
        }
        break;
    case 1: // dest(x,y) = source(x-1,y); the first column is fill
        for (size_t y = 0; y < h; ++y) {
            uint8_t* row = work + y * w;
            if (w > 1) std::memmove(row + 1, row, w - 1);
            row[0] = fill;
        }
        break;
    case 2: // dest(x,y) = source(x,y+1); the last row is fill
        if (h > 1) {
            std::memmove(work, work + w, (h - 1) * w);
        }
        std::memset(work + (h - 1) * w, fill, w);
        break;
    case 3: // dest(x,y) = source(x,y-1); the first row is fill
        if (h > 1) {
            std::memmove(work + w, work, (h - 1) * w);
        }
        std::memset(work, fill, w);
        break;
    case 4: // horizontal mirror
        for (size_t y = 0; y < h; ++y) {
            uint8_t* row = work + y * w;
            for (size_t x = 0; x < w / 2; ++x) {
                std::swap(row[x], row[w - 1 - x]);
            }
        }
        break;
    case 5: // vertical mirror
        for (size_t y = 0; y < h / 2; ++y) {
            uint8_t* top = work + y * w;
            uint8_t* bottom = work + (h - 1 - y) * w;
            for (size_t x = 0; x < w; ++x) {
                std::swap(top[x], bottom[x]);
            }
        }
        break;
    default:
        break;
    }
}

} // namespace lava
