#pragma once

#include <cstdint>

namespace lava {

// Translate a printable Cardputer key character to its GVM1 LAV\x12 key code.
// Returns 0 when the character has no GVM1 key code.
//
// Number-row keys and letters both use their ASCII value. (GVM1 encoded
// 1..9 as 98/110/109/... because its keyboard had no digit row; the
// Cardputer does, and the editor needs real digits.) Other printable
// characters keep their ASCII value so shifted punctuation and the
// extended punctuation keys remain usable.
int32_t keyCodeForChar(char c);

// Editor variant: the Cardputer reports uppercase characters while Shift is
// held, and the editor should insert them as uppercase. Other programs keep
// the historical lowercase normalization of keyCodeForChar().
int32_t keyCodeForEditorChar(char c, bool shift);

} // namespace lava
