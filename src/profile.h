#pragma once

#include <cstdint>

// Lightweight, opt-in timing counters for the device profiling build.
// The normal firmware pays no cost: LAVA_PROFILE is only defined when a
// build adds -DLAVA_PROFILE explicitly.
namespace prof {

enum Category : uint8_t {
    kWriteBlock = 0,
    kGetBlock,
    kFillRect,
    kRect,
    kLine,
    kPoint,
    kEllipse,
    kTextOut,
    kTextLayer,
    kRefresh,
    kClearScreen,
    kClearVisible,
    kXdraw,
    kFade,
    kSetPalette,
    kDelay,
    kPresent,
    kFileRead,
    kFileWrite,
    kFileSeek,
    kFileOpen,
    kM5Update,
    kKeyPoll,
    kDebugPoll,
    kLoopDelay,
    kCount
};

#ifdef LAVA_PROFILE
#include <Arduino.h>

inline const char* const kCategoryNames[kCount] = {
    "writeblock", "getblock", "fillrect", "rect", "line", "point",
    "ellipse", "textout", "textlayer", "refresh", "clearscreen",
    "clearvisible", "xdraw", "fade", "setpalette", "delay", "present",
    "fileread", "filewrite", "fileseek", "fileopen", "m5update",
    "keypoll", "debugpoll", "loopdelay"};

inline uint64_t category_us[kCount] = {};
inline uint32_t category_calls[kCount] = {};
inline uint32_t category_max_us[kCount] = {};
inline uint64_t vm_us = 0;
inline uint64_t flush_us = 0;
inline uint64_t loop_us = 0;
inline uint32_t steps = 0;
inline uint64_t start_us = 0;

inline void reset()
{
    for (int i = 0; i < kCount; ++i) {
        category_us[i] = 0;
        category_calls[i] = 0;
        category_max_us[i] = 0;
    }
    vm_us = 0;
    flush_us = 0;
    loop_us = 0;
    steps = 0;
    start_us = micros();
}

inline void add(Category category, uint32_t us)
{
    category_us[category] += us;
    ++category_calls[category];
    if (us > category_max_us[category]) category_max_us[category] = us;
}

struct Scope {
    Category category;
    uint32_t start;
    explicit Scope(Category value) : category(value), start(micros()) {}
    ~Scope() { add(category, static_cast<uint32_t>(micros() - start)); }
};

#else

// No-op equivalent, so call sites stay readable without #ifdef noise.
struct Scope {
    explicit Scope(Category) {}
};

inline void reset() {}
inline void add(Category, uint32_t) {}

#endif

} // namespace prof
