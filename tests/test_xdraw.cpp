#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "xdraw_util.h"

namespace {

std::vector<uint8_t> referenceXdraw(const std::vector<uint8_t>& source,
                                    int32_t width, int32_t height,
                                    int32_t mode, uint8_t fill)
{
    std::vector<uint8_t> out(static_cast<size_t>(width) * height, 0);
    for (int32_t y = 0; y < height; ++y) {
        for (int32_t x = 0; x < width; ++x) {
            int32_t sx = x;
            int32_t sy = y;
            switch (mode) {
            case 0: sx = x + 1; break;
            case 1: sx = x - 1; break;
            case 2: sy = y + 1; break;
            case 3: sy = y - 1; break;
            case 4: sx = width - 1 - x; break;
            case 5: sy = height - 1 - y; break;
            default: break;
            }
            uint8_t value = fill;
            if (sx >= 0 && sx < width && sy >= 0 && sy < height) {
                value = source[static_cast<size_t>(sy) * width + sx];
            }
            out[static_cast<size_t>(y) * width + x] = value;
        }
    }
    return out;
}

bool same(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b)
{
    return a.size() == b.size() &&
           (a.empty() || std::memcmp(a.data(), b.data(), a.size()) == 0);
}

bool test_case(int32_t width, int32_t height, int32_t mode, uint8_t fill,
               unsigned seed)
{
    std::vector<uint8_t> source(static_cast<size_t>(width) * height);
    unsigned state = seed;
    for (uint8_t& value : source) {
        state = state * 1664525u + 1013904223u;
        value = static_cast<uint8_t>(state >> 24);
    }
    const std::vector<uint8_t> expected =
        referenceXdraw(source, width, height, mode, fill);
    std::vector<uint8_t> actual = source;
    lava::xdrawBuffer(actual.data(), width, height, mode, fill);
    if (same(actual, expected)) return true;
    std::fprintf(stderr, "xdraw mismatch w=%d h=%d mode=%d fill=%u seed=%u\n",
                 static_cast<int>(width), static_cast<int>(height),
                 static_cast<int>(mode), static_cast<unsigned>(fill), seed);
    return false;
}

} // namespace

int main()
{
    const int32_t sizes[][2] = {
        {1, 1}, {1, 7}, {7, 1}, {2, 3}, {5, 4}, {8, 8}, {16, 9},
        {80, 160}, {160, 80}, {320, 240},
    };
    const uint8_t fills[] = {0, 7, 0xFF};
    int cases = 0;
    for (const auto& size : sizes) {
        for (int32_t mode = 0; mode <= 5; ++mode) {
            for (uint8_t fill : fills) {
                for (unsigned seed = 1; seed <= 3; ++seed) {
                    if (!test_case(size[0], size[1], mode, fill, seed)) {
                        return 1;
                    }
                    ++cases;
                }
            }
        }
    }

    // Invalid modes stay untouched, matching the HAL's no-op behavior.
    std::vector<uint8_t> invalid(64, 0x5a);
    const std::vector<uint8_t> invalid_before = invalid;
    lava::xdrawBuffer(invalid.data(), 8, 8, -1, 0);
    lava::xdrawBuffer(invalid.data(), 8, 8, 6, 0);
    lava::xdrawBuffer(invalid.data(), 8, 8, 99, 0);
    if (!same(invalid, invalid_before)) {
        std::fprintf(stderr, "invalid xdraw mode modified the buffer\n");
        return 1;
    }

    // The zero-size and null guards are no-ops rather than crashes.
    lava::xdrawBuffer(nullptr, 8, 8, 0, 0);
    std::vector<uint8_t> zero(1, 0x33);
    lava::xdrawBuffer(zero.data(), 0, 8, 0, 0);
    lava::xdrawBuffer(zero.data(), 8, 0, 0, 0);
    if (zero[0] != 0x33) {
        std::fprintf(stderr, "zero-size xdraw modified the buffer\n");
        return 1;
    }

    std::printf("PASS xdraw_in_place: %d cases\n", cases);
    return 0;
}
