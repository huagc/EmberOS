#include "key_mapping.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void testDigitKeysUseGvm1Codes() {
    // GVM1 LAV\x12 key codes for the number row are not ASCII; they come from
    // The Cardputer has a real number row: digits keep their ASCII code.
    // (GVM1's 1->98/2->110/... mapping made every program see b/n/m.)
    expect(lava::keyCodeForChar('0') == 48, "0 mapping");
    expect(lava::keyCodeForChar('1') == 49, "1 mapping");
    expect(lava::keyCodeForChar('2') == 50, "2 mapping");
    expect(lava::keyCodeForChar('3') == 51, "3 mapping");
    expect(lava::keyCodeForChar('4') == 52, "4 mapping");
    expect(lava::keyCodeForChar('5') == 53, "5 mapping");
    expect(lava::keyCodeForChar('6') == 54, "6 mapping");
    expect(lava::keyCodeForChar('7') == 55, "7 mapping");
    expect(lava::keyCodeForChar('8') == 56, "8 mapping");
    expect(lava::keyCodeForChar('9') == 57, "9 mapping");
}

void testLettersAreLowercaseAscii() {
    expect(lava::keyCodeForChar('a') == 97, "a mapping");
    expect(lava::keyCodeForChar('z') == 122, "z mapping");
    expect(lava::keyCodeForChar('A') == 97, "A mapping is lowercase");
    expect(lava::keyCodeForChar('Z') == 122, "Z mapping is lowercase");
}

void testEditorKeepsShiftedUppercase() {
    expect(lava::keyCodeForEditorChar('A', true) == 65, "editor A uppercase");
    expect(lava::keyCodeForEditorChar('Z', true) == 90, "editor Z uppercase");
    expect(lava::keyCodeForEditorChar('a', false) == 97, "editor a lowercase");
    expect(lava::keyCodeForEditorChar('A', false) == 97, "editor A without shift");
    expect(lava::keyCodeForEditorChar('!', true) == 33, "editor shifted bang");
}

void testSpaceAndUnmapped() {
    expect(lava::keyCodeForChar(' ') == 32, "space mapping");
    expect(lava::keyCodeForChar('\n') == 0, "control unmapped");
    expect(lava::keyCodeForChar('\0') == 0, "nul unmapped");
    expect(lava::keyCodeForChar(static_cast<char>(1)) == 0, "control unmapped");
}

void testPunctuationUsesAscii() {
    expect(lava::keyCodeForChar('-') == 45, "minus mapping");
    expect(lava::keyCodeForChar('=') == 61, "equals mapping");
    expect(lava::keyCodeForChar('[') == 91, "left bracket mapping");
    expect(lava::keyCodeForChar(']') == 93, "right bracket mapping");
    expect(lava::keyCodeForChar('\\') == 92, "backslash mapping");
    expect(lava::keyCodeForChar('\'') == 39, "quote mapping");
    expect(lava::keyCodeForChar('`') == 96, "backtick mapping");
    // Shifted arrow-labelled keys and other shifted symbols.
    expect(lava::keyCodeForChar(':') == 58, "colon mapping");
    expect(lava::keyCodeForChar('<') == 60, "less-than mapping");
    expect(lava::keyCodeForChar('>') == 62, "greater-than mapping");
    expect(lava::keyCodeForChar('?') == 63, "question mapping");
    expect(lava::keyCodeForChar('!') == 33, "bang mapping");
}

} // namespace

int main() {
    const std::vector<std::pair<const char*, void(*)()>> tests = {
        {"digit_keys_gvm1_codes", testDigitKeysUseGvm1Codes},
        {"letters_lowercase_ascii", testLettersAreLowercaseAscii},
        {"editor_keeps_shifted_uppercase", testEditorKeepsShiftedUppercase},
        {"space_and_unmapped", testSpaceAndUnmapped},
        {"punctuation_ascii", testPunctuationUsesAscii},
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
    std::cout << passed << " key mapping tests passed\n";
    return 0;
}
