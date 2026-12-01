#pragma once

#include <cstdint>
#include <vector>

namespace lava {

bool packPbm1(const std::vector<uint8_t>& pixels,
              uint16_t width, uint16_t height,
              std::vector<uint8_t>& output);

bool unpackPbm1(const std::vector<uint8_t>& pbm,
                std::vector<uint8_t>& pixels,
                uint16_t& width, uint16_t& height);

} // namespace lava
