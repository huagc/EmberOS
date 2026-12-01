#include "key_mapping.h"

namespace lava {

int32_t keyCodeForChar(char c) {
    if (c >= 'A' && c <= 'Z') {
        c = static_cast<char>(c - 'A' + 'a');
    }
    if (c >= 'a' && c <= 'z') {
        return static_cast<int32_t>(static_cast<uint8_t>(c));
    }
    // The Cardputer has real number-row keys. GVM1 encoded them as letters
    // (1 -> 'b', 2 -> 'n', ...), which made every program see b/n/m instead
    // of digits; send ASCII digits so the key that is labelled 1 types 1.
    if (c >= '0' && c <= '9') {
        return static_cast<int32_t>(static_cast<uint8_t>(c));
    }
    // Other printable keys (punctuation, shifted symbols, Tab...) use their
    // ASCII value. The four arrow-labelled punctuation keys are handled by
    // the caller before reaching here.
    if (c >= 32 && c <= 126) {
        return static_cast<int32_t>(static_cast<uint8_t>(c));
    }
    return 0;
}

int32_t keyCodeForEditorChar(char c, bool shift) {
    if (shift && c >= 'A' && c <= 'Z') {
        return static_cast<int32_t>(static_cast<uint8_t>(c));
    }
    return keyCodeForChar(c);
}

} // namespace lava
