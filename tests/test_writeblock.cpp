#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "writeblock_util.h"

namespace {

bool test_case(int32_t width, int32_t height, int32_t dest_offset,
               int32_t dest_padding, int32_t source_padding, unsigned seed)
{
    const int32_t source_stride = (width + 7) / 8 + source_padding;
    std::vector<uint8_t> source(static_cast<size_t>(source_stride) * height);
    unsigned state = seed;
    for (uint8_t& value : source) {
        state = state * 1664525u + 1013904223u;
        value = static_cast<uint8_t>(state >> 24);
    }

    const int32_t dest_stride = width + dest_offset + dest_padding;
    constexpr uint8_t kSentinel = 0xa5;
    std::vector<uint8_t> dest(
        static_cast<size_t>(dest_stride) * height + dest_offset + 8, kSentinel);
    std::vector<uint8_t> expected = dest;

    for (int32_t y = 0; y < height; ++y) {
        for (int32_t x = 0; x < width; ++x) {
            const uint8_t byte =
                source[static_cast<size_t>(y) * source_stride + x / 8];
            expected[static_cast<size_t>(y) * dest_stride + dest_offset + x] =
                static_cast<uint8_t>((byte >> (7 - (x & 7))) & 1u);
        }
    }

    lava::writeBlock1bppOpaque(dest.data() + dest_offset, dest_stride,
                               source.data(), source_stride, width, height);
    if (std::memcmp(dest.data(), expected.data(), dest.size()) != 0) {
        std::fprintf(stderr,
                     "writeblock mismatch w=%d h=%d dx=%d dp=%d sp=%d seed=%u\n",
                     static_cast<int>(width), static_cast<int>(height),
                     static_cast<int>(dest_offset),
                     static_cast<int>(dest_padding),
                     static_cast<int>(source_padding), seed);
        return false;
    }
    return true;
}

} // namespace

int main()
{
    const int32_t widths[] = {1, 2, 7, 8, 9, 15, 16, 17, 31, 32, 33,
                              64, 159, 160, 161, 320};
    const int32_t heights[] = {1, 2, 3, 7, 8, 80, 240};
    const int32_t offsets[] = {0, 1, 3, 7};
    const int32_t paddings[] = {0, 1, 3};
    int cases = 0;
    for (int32_t width : widths) {
        for (int32_t height : heights) {
            for (int32_t offset : offsets) {
                for (int32_t padding : paddings) {
                    for (unsigned seed = 1; seed <= 2; ++seed) {
                        if (!test_case(width, height, offset, padding, padding,
                                       seed)) {
                            return 1;
                        }
                        ++cases;
                    }
                }
            }
        }
    }

    // Null/size guards must not touch the buffer.
    std::vector<uint8_t> guard(16, 0x5a);
    const std::vector<uint8_t> before = guard;
    lava::writeBlock1bppOpaque(nullptr, 8, guard.data(), 2, 8, 2);
    lava::writeBlock1bppOpaque(guard.data(), 8, nullptr, 2, 8, 2);
    lava::writeBlock1bppOpaque(guard.data(), 8, guard.data(), 2, 0, 2);
    lava::writeBlock1bppOpaque(guard.data(), 8, guard.data(), 2, 8, 0);
    if (guard != before) {
        std::fprintf(stderr, "writeblock guard modified the buffer\n");
        return 1;
    }

    std::printf("PASS writeblock_1bpp: %d cases\n", cases);
    return 0;
}
