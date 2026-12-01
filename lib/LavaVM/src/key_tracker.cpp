#include "key_tracker.h"

#include <algorithm>

namespace lava {

std::vector<int32_t> KeyTracker::update(const std::vector<int32_t>& current) {
    std::vector<int32_t> pressed;
    for (const int32_t key : current) {
        if (std::find(pressed.begin(), pressed.end(), key) != pressed.end()) continue;
        if (std::find(previous_.begin(), previous_.end(), key) == previous_.end()) {
            pressed.push_back(key);
        }
    }
    previous_ = current;
    return pressed;
}

} // namespace lava
