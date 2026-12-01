#include "pbm.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void testPackPattern() {
    std::vector<uint8_t> pixels(32, 0);
    for (int x = 0; x < 16; ++x) pixels[x] = (x % 2 == 0) ? 1 : 0;
    pixels[16] = 1;
    pixels[31] = 1;

    std::vector<uint8_t> output;
    expect(lava::packPbm1(pixels, 16, 2, output), "valid pattern rejected");
    const std::string header("P4\n16 2\n");
    expect(output.size() == header.size() + 4, "wrong PBM size");
    expect(std::string(output.begin(), output.begin() + header.size()) == header,
           "wrong PBM header");
    const std::vector<uint8_t> expected = {0xaa, 0xaa, 0x80, 0x01};
    const std::vector<uint8_t> actual(output.begin() + header.size(), output.end());
    if (actual != expected) {
        std::cerr << "actual:";
        for (uint8_t value : actual) std::cerr << ' ' << std::hex << static_cast<unsigned>(value);
        std::cerr << '\n';
    }
    expect(actual == expected, "wrong packed bits");
}

void testRoundTripDiagonal() {
    std::vector<uint8_t> pixels(160 * 80, 0);
    for (int i = 0; i < 80; ++i) pixels[i * 160 + i] = 1;
    std::vector<uint8_t> packed;
    expect(lava::packPbm1(pixels, 160, 80, packed), "diagonal pack failed");
    expect(packed.size() == 1600 + std::string("P4\n160 80\n").size(), "wrong 160x80 size");

    std::vector<uint8_t> decoded;
    uint16_t width = 0, height = 0;
    expect(lava::unpackPbm1(packed, decoded, width, height), "diagonal unpack failed");
    expect(width == 160 && height == 80, "round-trip dimensions changed");
    expect(decoded == pixels, "round-trip pixels changed");
}

void testInvalidPackInputs() {
    std::vector<uint8_t> output;
    expect(!lava::packPbm1({}, 0, 80, output), "zero width accepted");
    expect(!lava::packPbm1(std::vector<uint8_t>(7, 0), 7, 1, output),
           "non-byte-aligned width accepted");
    expect(!lava::packPbm1(std::vector<uint8_t>(3, 0), 16, 1, output),
           "wrong pixel count accepted");
}

void testTruncatedAndTrailingData() {
    std::vector<uint8_t> pixels(16, 0), packed;
    expect(lava::packPbm1(pixels, 16, 1, packed), "valid row rejected");
    std::vector<uint8_t> decoded;
    uint16_t width = 0, height = 0;

    auto truncated = packed;
    truncated.pop_back();
    expect(!lava::unpackPbm1(truncated, decoded, width, height), "truncated data accepted");

    auto trailing = packed;
    trailing.push_back(0);
    expect(!lava::unpackPbm1(trailing, decoded, width, height), "trailing data accepted");

    auto badMagic = packed;
    badMagic[1] = '1';
    expect(!lava::unpackPbm1(badMagic, decoded, width, height), "bad magic accepted");
}

} // namespace

int main() {
    const std::vector<std::pair<const char*, void(*)()>> tests = {
        {"pack_pattern", testPackPattern},
        {"roundtrip_diagonal", testRoundTripDiagonal},
        {"invalid_pack_inputs", testInvalidPackInputs},
        {"truncated_trailing_data", testTruncatedAndTrailingData},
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
    std::cout << passed << " PBM tests passed\n";
    return 0;
}
