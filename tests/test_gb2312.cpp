#include "gb2312.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void testIndexBoundaries() {
    size_t index = 999;
    expect(lava::gb2312Index(0xA1, 0xA1, index) && index == 0, "A1A1 index");
    expect(lava::gb2312Index(0xF7, 0xFE, index) && index == 8177, "F7FE index");
    expect(lava::gb2312Index(0xC8, 0xD5, index) && index == 3718, "日 index");
    expect(lava::gb2312Index(0xC4, 0xEA, index) && index == 3363, "年 index");
}

void testIndexRejectsOutOfRange() {
    size_t index = 0;
    expect(!lava::gb2312Index(0xA0, 0xA1, index), "A0 lead accepted");
    expect(!lava::gb2312Index(0xF8, 0xA1, index), "F8 lead accepted");
    expect(!lava::gb2312Index(0xA1, 0xA0, index), "A0 trail accepted");
    expect(!lava::gb2312Index(0xA1, 0xFF, index), "FF trail accepted");
    expect(!lava::gb2312Index(0x80, 0x80, index), "0x80 accepted");
}

void testAsciiGlyphs() {
    const char text[] = "A0";
    lava::TextGlyph glyph{};
    expect(lava::nextTextGlyph(text, 2, 0, glyph) == 1, "ascii consumption");
    expect(glyph.ascii && glyph.code == 'A' && glyph.width == 6, "ascii A");
    expect(lava::nextTextGlyph(text, 2, 1, glyph) == 1, "ascii digit");
    expect(glyph.ascii && glyph.code == '0' && glyph.width == 6, "ascii 0");
}

void testMixedText() {
    const char text[] = {'A', static_cast<char>(0xC4), static_cast<char>(0xEA), 'B'};
    lava::TextGlyph glyph{};
    expect(lava::nextTextGlyph(text, 4, 0, glyph) == 1 && glyph.ascii, "mixed ascii");
    expect(lava::nextTextGlyph(text, 4, 1, glyph) == 2, "mixed gb length");
    expect(!glyph.ascii && glyph.code == 3363 && glyph.width == 12, "mixed 年");
    expect(lava::nextTextGlyph(text, 4, 3, glyph) == 1 && glyph.ascii, "mixed ascii B");
}

void testSkipsControlAndInvalid() {
    const char text[] = {'\n', 'A', static_cast<char>(0x80), static_cast<char>(0xA1),
                         static_cast<char>(0xFF), 'B'};
    lava::TextGlyph glyph{};
    expect(lava::nextTextGlyph(text, 6, 0, glyph) == 0, "newline not skipped");
    expect(lava::nextTextGlyph(text, 6, 1, glyph) == 1 && glyph.ascii, "A after newline");
    expect(lava::nextTextGlyph(text, 6, 2, glyph) == 0, "0x80 not skipped");
    expect(lava::nextTextGlyph(text, 6, 3, glyph) == 0, "invalid pair not skipped");
    expect(lava::nextTextGlyph(text, 6, 4, glyph) == 0, "lead+FF not skipped");
    expect(lava::nextTextGlyph(text, 6, 5, glyph) == 1 && glyph.ascii, "B at end");
}

void testTruncatedPairAtEnd() {
    const char text[] = {'A', static_cast<char>(0xC4)};
    lava::TextGlyph glyph{};
    expect(lava::nextTextGlyph(text, 2, 1, glyph) == 0, "truncated lead not skipped");
    expect(lava::nextTextGlyph(text, 2, 2, glyph) == 0, "past end");
}

void testDelAndNullInputs() {
    const char text[] = {0x7F, 'A'};
    lava::TextGlyph glyph{};
    expect(lava::nextTextGlyph(text, 2, 0, glyph) == 0, "0x7F not skipped");
    expect(lava::nextTextGlyph(text, 2, 1, glyph) == 1 && glyph.ascii &&
           glyph.code == 'A', "A after 0x7F");
    expect(lava::nextTextGlyph(nullptr, 0, 0, glyph) == 0, "null text accepted");
}

void testIndexUnchangedOnFailure() {
    size_t index = 777;
    expect(!lava::gb2312Index(0xA0, 0xA1, index) && index == 777,
           "index modified on failure");
}

} // namespace

int main() {
    const std::vector<std::pair<const char*, void(*)()>> tests = {
        {"index_boundaries", testIndexBoundaries},
        {"index_rejects_out_of_range", testIndexRejectsOutOfRange},
        {"ascii_glyphs", testAsciiGlyphs},
        {"mixed_text", testMixedText},
        {"skips_control_and_invalid", testSkipsControlAndInvalid},
        {"truncated_pair_at_end", testTruncatedPairAtEnd},
        {"del_and_null_inputs", testDelAndNullInputs},
        {"index_unchanged_on_failure", testIndexUnchangedOnFailure},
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
    std::cout << passed << " gb2312 tests passed\n";
    return 0;
}
