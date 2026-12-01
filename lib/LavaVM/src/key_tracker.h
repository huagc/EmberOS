#pragma once

#include <cstdint>
#include <vector>

namespace lava {

class KeyTracker {
public:
    // Returns keys that are newly pressed since the previous update.
    std::vector<int32_t> update(const std::vector<int32_t>& current);

private:
    std::vector<int32_t> previous_;
};

} // namespace lava
