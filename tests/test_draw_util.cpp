#include "draw_util.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void testWhiteBecomesBlack() {
    expect(lava::invertedPaletteColor(0xFFFF) == 1, "white readback did not invert to black");
}

void testBlackBecomesWhite() {
    expect(lava::invertedPaletteColor(0) == 0, "black readback did not invert to white");
}
} // namespace

int main() {
    const std::vector<std::pair<const char*, void(*)()>> tests = {
        {"white_to_black", testWhiteBecomesBlack},
        {"black_to_white", testBlackBecomesWhite},
    };
    int passed = 0;
    try {
        for (const auto& [name, test] : tests) {
            test();
            ++passed;
            std::cout << "PASS " << name << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
    std::cout << passed << " draw util tests passed\n";
    return 0;
}
