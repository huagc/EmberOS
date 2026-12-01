#include "cardputer_hal.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "lava_font_tail.h"
#include "lava_fonts.h"
#include "pbm.h"
#include "profile.h"
#include "writeblock_util.h"
#include "xdraw_util.h"

#ifdef LAVA_CAPTFT
#include "captft_display.h"
#endif

namespace {
uint32_t rowHash(const uint8_t* data, int32_t width) {
    uint32_t hash = 2166136261u;
    for (int32_t i = 0; i < width; ++i) {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

// The panel present() writes to: the internal ST7789V2, or the external
// ILI9341 when LAVA_CAPTFT selects the TERM512 build (internal stays off).
#ifdef LAVA_CAPTFT
using PanelRef = captft::Display;
#else
using PanelRef = M5GFX;
#endif
PanelRef& panelDisplay() {
#ifdef LAVA_CAPTFT
    return captft::display();
#else
    return M5Cardputer.Display;
#endif
}
// LavaXVM's resource block layout (LVM.bin): ascii 128x12, ascii8 128x16,
// gbfont 81*94x24, gbfont16 81*94x32. Font lookups use the original signed
// arithmetic, so an invalid lead/low byte walks into the neighbouring font
// tables exactly like the reference implementation.
constexpr int64_t kAsciiOffset = 0;
constexpr int64_t kAscii8Offset = 1536;
constexpr int64_t kGbOffset = 1536 + 2048;
constexpr int64_t kGb16Offset = kGbOffset + 81 * 94 * 24;
constexpr int64_t kFontResourceSize = kGb16Offset + 81 * 94 * 32;
constexpr int64_t kFontResourceTotal =
    kFontResourceSize + static_cast<int64_t>(lava::kLavaFontTailSize);

uint8_t lavaFontByte(int64_t address) {
    if (address < 0 || address >= kFontResourceTotal) return 0;
    if (address < kAscii8Offset) return lava::kLavaAscii[address - kAsciiOffset];
    if (address < kGbOffset) return lava::kLavaAscii8[address - kAscii8Offset];
    if (address < kGb16Offset) return lava::kLavaGb[address - kGbOffset];
    if (address < kFontResourceSize) {
        return lava::kLavaGb16[address - kGb16Offset];
    }
    return lava::kLavaFontTail[address - kFontResourceSize];
}

// LavaXVM font_12x12/font_16x16 address computation (signed by design).
int64_t lavaGbAddress(uint8_t lead, uint8_t low, bool large) {
    const int64_t row = lead < 0xB0 ? (static_cast<int>(lead) - 0xA1)
                                    : (static_cast<int>(lead) - 0xA7);
    const int64_t offset = (row * 94 + (static_cast<int>(low) - 0xA1)) *
                           (large ? 32 : 24);
    return (large ? kGb16Offset : kGbOffset) + offset;
}

// 8-bit channel luminance used by the frame dumps.
uint8_t pixelLuminance(const std::array<uint8_t, 3>& rgb) {
    return static_cast<uint8_t>(
        (static_cast<uint32_t>(rgb[0]) * 77u + static_cast<uint32_t>(rgb[1]) * 150u +
         static_cast<uint32_t>(rgb[2]) * 29u) >>
        8);
}
} // namespace

bool CardputerHal::begin() {
#ifdef LAVA_CAPTFT
    // Bring up the external TERM512 ILI9341 before the first frame; the
    // internal ST7789V2 is switched off in setup().
    if (!captft::begin()) return false;
#endif
    // Platform display palette for the 2-colour mode: white background, black
    // ink (the reference's non-GRAY palette is green-on-black).
    palette_.fill(0);
    palette_[0] = 0xFFFFu;
    palette_[1] = 0x0000u;
    rebuildPaletteLuts();
    if (!setScreenSize(160, 80)) return false;
    // The ST7789V2 and ILI9341 latch each RGB565 word MSB-first. Without this
    // the panel shows every colour byte-swapped (red becomes blue, yellow
    // becomes magenta); black/white 2-colour output is invariant, which is why
    // this only surfaces in 4/8-colour programs.
    panelDisplay().setSwapBytes(true);
    panelDisplay().fillScreen(TFT_BLACK);

    // Do not present the blank 160x80 buffer here. Palette index 0 is white
    // in 2-colour mode, so the initial present painted a white 320x160 block
    // with black letterbox bars until the 320x240 launcher drew its first
    // frame. Keep the panel black; the launcher's first Refresh() presents.
    canvas_dirty_ = true;
    dirty_ = true;
    return true;
}

namespace {
// Static boot splash: pixel-ember mark + EmberOS wordmark, held for 1 s.
// The 13x13 art is the same as menu/menu.c and docs/brand/emberos/logo.svg.
constexpr int32_t kBootWidth = 320;
constexpr int32_t kBootHeight = 240;
constexpr int32_t kSplashScale = 4;
constexpr int32_t kSplashSize = 15 * kSplashScale; // 60
constexpr int32_t kSplashX = (kBootWidth - kSplashSize) / 2;
constexpr int32_t kSplashY = 42;
constexpr uint8_t kEmberArt[169] = {
    0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 2, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 0,
    0, 0, 0, 1, 2, 2, 2, 2, 2, 1, 0, 0, 0,
    0, 0, 0, 1, 2, 2, 2, 2, 2, 1, 0, 0, 0,
    0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0,
    0, 0, 1, 2, 2, 3, 3, 3, 2, 2, 1, 0, 0,
    0, 1, 2, 2, 3, 3, 3, 3, 3, 2, 2, 1, 0,
    0, 1, 2, 2, 3, 3, 4, 3, 3, 2, 2, 1, 0,
    0, 1, 2, 2, 2, 3, 3, 3, 2, 2, 2, 1, 0,
    0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0,
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0,
};
// Art value -> palette index (2 outline, 4 body, 5 amber, 6 core).
constexpr uint8_t kEmberColor[5] = {0, 2, 4, 5, 6};
// 0 black, 1 coal, 2 outline, 3 deep ember, 4 body, 5 amber, 6 core,
// 7 pale wordmark.
constexpr uint8_t kSplashPalette[8][3] = {
    {0x00, 0x00, 0x00}, {0x24, 0x15, 0x12}, {0x7A, 0x25, 0x0C}, {0xB9, 0x34, 0x0F},
    {0xF0, 0x5A, 0x1E}, {0xFF, 0xAE, 0x3D}, {0xFF, 0xE3, 0xA8}, {0xFF, 0xE0, 0xA0},
};
// Oversized terminal wordmark: the 8x16 LavaX font at 4x, with a cream-to-
// ember vertical gradient, a hotter OS, one-pixel CRT scanlines and a deep-
// ember rim. 7 glyphs x (8 + 1 tracking) x 4 = 248 px wide.
constexpr int32_t kWordScale = 4;
constexpr int32_t kWordTracking = 1; // in font pixels
constexpr int32_t kWordAdvance = (8 + kWordTracking) * kWordScale;
constexpr int32_t kWordX = 36;
constexpr int32_t kWordY = 124;
constexpr int32_t kWordWidth = (7 * (8 + kWordTracking) - kWordTracking) * kWordScale;
constexpr uint8_t kEmberRows[16] = {7, 7, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 4, 4, 4, 4};
constexpr uint8_t kOsRows[16] = {5, 5, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4};
constexpr uint8_t kDim[8] = {0, 0, 2, 2, 3, 4, 5, 6};
} // namespace

void CardputerHal::bootPrepare() {
    if (headless_) return;
    if (!setScreenSize(kBootWidth, kBootHeight)) return;
    uint8_t bgr[768];
    std::memset(bgr, 0, sizeof(bgr));
    for (int i = 0; i < 8; ++i) {
        bgr[i * 3] = kSplashPalette[i][2];
        bgr[i * 3 + 1] = kSplashPalette[i][1];
        bgr[i * 3 + 2] = kSplashPalette[i][0];
    }
    setPalette(bgr);
}

void CardputerHal::bootFill(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                            uint8_t color) {
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);
    if (x1 < 0 || y1 < 0 || x0 >= view_width_ || y0 >= view_height_) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= view_width_) x1 = view_width_ - 1;
    if (y1 >= view_height_) y1 = view_height_ - 1;
    for (int32_t y = y0; y <= y1; ++y) {
        const auto begin = work_.begin() + static_cast<size_t>(y) * view_width_;
        std::fill(begin + x0, begin + x1 + 1, color);
    }
}

void CardputerHal::bootDrawLogo() {
    const int32_t x = kSplashX;
    const int32_t y = kSplashY;
    const int32_t s = kSplashScale;
    bootFill(x, y, x + kSplashSize - 1, y + kSplashSize - 1, 1);
    // Cut the four corners so the mark keeps the rounded app-tile look.
    bootFill(x, y, x + s - 1, y + s - 1, 0);
    bootFill(x + kSplashSize - s, y, x + kSplashSize - 1, y + s - 1, 0);
    bootFill(x, y + kSplashSize - s, x + s - 1, y + kSplashSize - 1, 0);
    bootFill(x + kSplashSize - s, y + kSplashSize - s,
             x + kSplashSize - 1, y + kSplashSize - 1, 0);
    for (int32_t row = 0; row < 13; ++row) {
        for (int32_t col = 0; col < 13; ++col) {
            const uint8_t value = kEmberArt[row * 13 + col];
            if (value == 0) continue;
            const int32_t px = x + s + col * s;
            const int32_t py = y + s + row * s;
            bootFill(px, py, px + s - 1, py + s - 1, kEmberColor[value]);
        }
    }
}

void CardputerHal::bootDrawWordmark(int32_t x, int32_t y, int32_t scale) {
    static const char word[] = "EmberOS";
    // Pass 1: the deep-ember rim around every glyph pixel.
    for (int32_t g = 0; g < 7; ++g) {
        const uint8_t code = static_cast<uint8_t>(word[g]);
        const int64_t address =
            kAscii8Offset + static_cast<int64_t>(code) * 16;
        for (int32_t row = 0; row < 16; ++row) {
            const uint8_t bits = lavaFontByte(address + row);
            for (int32_t col = 0; col < 8; ++col) {
                if (((bits >> (7 - col)) & 1u) == 0) continue;
                const int32_t px = x + (g * (8 + kWordTracking) + col) * scale;
                const int32_t py = y + row * scale;
                bootFill(px - 1, py - 1, px + scale, py + scale, 3);
            }
        }
    }
    // Pass 2: gradient fill with 1-px scanlines.
    for (int32_t g = 0; g < 7; ++g) {
        const uint8_t code = static_cast<uint8_t>(word[g]);
        const int64_t address =
            kAscii8Offset + static_cast<int64_t>(code) * 16;
        for (int32_t row = 0; row < 16; ++row) {
            const uint8_t bits = lavaFontByte(address + row);
            const uint8_t base = g < 5 ? kEmberRows[row] : kOsRows[row];
            for (int32_t col = 0; col < 8; ++col) {
                if (((bits >> (7 - col)) & 1u) == 0) continue;
                const int32_t px = x + (g * (8 + kWordTracking) + col) * scale;
                const int32_t py = y + row * scale;
                for (int32_t dy = 0; dy < scale; ++dy) {
                    const uint8_t color =
                        ((py + dy) & 1) ? kDim[base] : base;
                    bootFill(px, py + dy, px + scale - 1, py + dy, color);
                }
            }
        }
    }
}

void CardputerHal::showBootSplash() {
    if (headless_) return;
    bootPrepare();
    if (view_width_ != kBootWidth || view_height_ != kBootHeight) return;
    std::fill(work_.begin(), work_.end(), static_cast<uint8_t>(0));
    bootDrawLogo();
    bootDrawWordmark(kWordX, kWordY, kWordScale);
    // HUD rule under the wordmark: a body line with amber end ticks.
    bootFill(kWordX, 198, kWordX + kWordWidth - 1, 198, 4);
    bootFill(kWordX, 196, kWordX + 2, 200, 5);
    bootFill(kWordX + kWordWidth - 3, 196, kWordX + kWordWidth - 1, 200, 5);
    refresh();
    present();
}

void CardputerHal::playBootSplash() {
    showBootSplash();
    delay(1000);
}

bool CardputerHal::setHeadless(bool enabled) {
    headless_ = enabled;
    if (enabled) {
        std::vector<uint8_t>().swap(visible_);
        std::vector<uint8_t>().swap(work_);
        std::vector<int32_t>().swap(circle_buf_);
        std::vector<uint16_t>().swap(src_col_);
        std::vector<uint16_t>().swap(src_row_);
        std::vector<uint16_t>().swap(line_buf_);
        std::vector<ScaleTap>().swap(x_taps_);
        std::vector<ScaleTap>().swap(y_taps_);
        std::vector<uint32_t>().swap(row_hash_);
        std::vector<uint8_t>().swap(src_changed_);
        std::vector<uint8_t>().swap(dst_changed_);
        awaiting_first_frame_ = false;
        dirty_ = false;
        canvas_dirty_ = false;
    }
    return true;
}

bool CardputerHal::hasScreenSize(int32_t width, int32_t height) const {
    if (headless_ || width <= 0 || height <= 0) return false;
    const size_t count = static_cast<size_t>(width) * static_cast<size_t>(height);
    return width == view_width_ && height == view_height_ &&
           visible_.size() == count && work_.size() == count;
}

bool CardputerHal::setScreenSize(int32_t width, int32_t height) {
    if (headless_) return true;
    if (width <= 0 || height <= 0) return false;
    const size_t count = static_cast<size_t>(width) * static_cast<size_t>(height);
    if (count > static_cast<size_t>(320) * 240) return false;
    if (width == view_width_ && height == view_height_ && visible_.size() == count &&
        work_.size() == count) {
        return true;
    }
    // Fail cleanly instead of aborting on an oversized allocation. The VM
    // loads its code before calling this, so the check sees the real cost of
    // the current program.
    const size_t needed = count * 2; // visible + offscreen
    // The previous program's window buffers can be reused by the allocator, so
    // a 320x240 game switching to the 160x80 launcher does not need both
    // windows at once. Free them first when the window size changes.
    const size_t reclaim = visible_.capacity() + work_.capacity() +
                           circle_buf_.capacity() * sizeof(int32_t);
    if (ESP.getFreeHeap() + reclaim < needed + 16384) {
        Serial.printf("SCREEN %dx%d fail total free=%u reclaim=%u need=%u\n",
                      static_cast<int>(width), static_cast<int>(height),
                      static_cast<unsigned>(ESP.getFreeHeap()),
                      static_cast<unsigned>(reclaim),
                      static_cast<unsigned>(needed));
        return false;
    }
    // Each framebuffer must be one contiguous block; total free heap alone
    // does not guarantee that. With -fno-exceptions a failed vector
    // allocation aborts, so reject early when the largest block is too small.
    const size_t largest = freeMemory(); // 0 = host HAL has no information
    if (largest != 0 && largest < count) {
        Serial.printf("SCREEN %dx%d fail largest=%u count=%u free=%u\n",
                      static_cast<int>(width), static_cast<int>(height),
                      static_cast<unsigned>(largest), static_cast<unsigned>(count),
                      static_cast<unsigned>(ESP.getFreeHeap()));
        return false;
    }
    if (visible_.size() != count || work_.size() != count) {
        std::vector<uint8_t>().swap(visible_);
        std::vector<uint8_t>().swap(work_);
        std::vector<int32_t>().swap(circle_buf_);
    }
    // Scaling buffers are sized for the old window. Release them now so
    // their blocks can merge with the framebuffer allocation; layout()
    // recreates them for the new window.
    std::vector<ScaleTap>().swap(x_taps_);
    std::vector<ScaleTap>().swap(y_taps_);
    std::vector<uint32_t>().swap(row_hash_);
    std::vector<uint8_t>().swap(src_changed_);
    std::vector<uint8_t>().swap(dst_changed_);
    std::vector<uint16_t>().swap(line_buf_);
    std::vector<uint16_t>().swap(src_col_);
    std::vector<uint16_t>().swap(src_row_);
    // The firmware is built without exceptions, so a failed vector
    // allocation aborts. Allocate the two framebuffers one at a time: this
    // succeeds when free space is two separate blocks instead of one
    // 2*count region, and the second check keeps a failed work_ allocation
    // from aborting.
    visible_.assign(count, 0);
    const size_t remaining = freeMemory();
    if (remaining != 0 && remaining < count) {
        std::vector<uint8_t>().swap(visible_);
        Serial.printf("SCREEN %dx%d fail second largest=%u count=%u free=%u\n",
                      static_cast<int>(width), static_cast<int>(height),
                      static_cast<unsigned>(remaining),
                      static_cast<unsigned>(count),
                      static_cast<unsigned>(ESP.getFreeHeap()));
        return false;
    }
    work_.assign(count, 0);
    view_width_ = width;
    view_height_ = height;
    circle_buf_.assign(static_cast<size_t>(height), -1);
    layout();
    canvas_dirty_ = true;
    dirty_ = true;
    return true;
}

void CardputerHal::layout() {
    // Largest aspect-preserving rectangle that fits the panel. On the internal
    // 240x135 panel 160x80 is the established 240x120 at (0,7).
#ifdef LAVA_CAPTFT
    // On the external 320x240 panel the upscale is capped by scale_percent_
    // (default 200: the 160x80 window fills the width as 320x160). SCALEPCT
    // 150 trades image size for speed: 240x120 at (40,60), 44% fewer pixels
    // per full frame and ~19 ms instead of ~31 ms. Always proportional (no
    // stretching/cropping), with black letterbox bars.
    const int32_t limit_width =
        std::min(kPanelWidth, view_width_ * scale_percent_ / 100);
    const int32_t limit_height =
        std::min(kPanelHeight, view_height_ * scale_percent_ / 100);
#else
    const int32_t limit_width = kPanelWidth;
    const int32_t limit_height = kPanelHeight;
#endif
    if (limit_width * view_height_ <= limit_height * view_width_) {
        dst_width_ = limit_width;
        dst_height_ = (view_height_ * limit_width + view_width_ / 2) / view_width_;
    } else {
        dst_height_ = limit_height;
        dst_width_ = (view_width_ * limit_height + view_height_ / 2) / view_height_;
    }
    if (dst_width_ < 1) dst_width_ = 1;
    if (dst_height_ < 1) dst_height_ = 1;
    dst_x_ = (kPanelWidth - dst_width_) / 2;
    dst_y_ = (kPanelHeight - dst_height_) / 2;
    // Exact integer upscale (160x80 -> 320x160 on the external panel, or 1:1
    // windows): every destination pixel covers a single source pixel, so the
    // box filter is a nearest-neighbour palette copy.
    integer_scale_ = false;
    if (view_width_ > 0 && view_height_ > 0 &&
        dst_width_ % view_width_ == 0 && dst_height_ % view_height_ == 0) {
        integer_scale_ = true;
        const int32_t sx = dst_width_ / view_width_;
        const int32_t sy = dst_height_ / view_height_;
        src_col_.resize(static_cast<size_t>(dst_width_));
        src_row_.resize(static_cast<size_t>(dst_height_));
        for (int32_t x = 0; x < dst_width_; ++x) {
            src_col_[static_cast<size_t>(x)] =
                static_cast<uint16_t>(x / sx);
        }
        for (int32_t y = 0; y < dst_height_; ++y) {
            src_row_[static_cast<size_t>(y)] =
                static_cast<uint16_t>(y / sy);
        }
    } else {
        src_col_.clear();
        src_row_.clear();
    }
    scale3x2_ = !integer_scale_ &&
                dst_width_ * 2 == view_width_ * 3 &&
                dst_height_ * 2 == view_height_ * 3;
    auto build = [](std::vector<ScaleTap>& taps, int32_t dst, int32_t src) {
        taps.resize(static_cast<size_t>(dst));
        for (int32_t i = 0; i < dst; ++i) {
            const int32_t start = i * src; // units of 1/dst source pixels
            const int32_t end = (i + 1) * src;
            const int32_t s0 = start / dst;
            const int32_t overlap0 = std::min(end, (s0 + 1) * dst) - start;
            int32_t s1 = s0;
            int32_t overlap1 = 0;
            if (end > (s0 + 1) * dst) {
                s1 = s0 + 1;
                overlap1 = end - (s0 + 1) * dst;
            }
            taps[i].s0 = static_cast<int16_t>(s0);
            taps[i].s1 = static_cast<int16_t>(s1);
            taps[i].w0 = static_cast<uint16_t>(overlap0);
            taps[i].w1 = static_cast<uint16_t>(overlap1);
        }
    };
    build(x_taps_, dst_width_, view_width_);
    build(y_taps_, dst_height_, view_height_);
    weight_total_ = view_width_ * view_height_;
    line_buf_.assign(static_cast<size_t>(dst_width_), 0);
    row_hash_.assign(static_cast<size_t>(view_height_), 0);
    src_changed_.assign(static_cast<size_t>(view_height_), 0);
    dst_changed_.assign(static_cast<size_t>(dst_height_), 0);
    layout_dirty_ = true;
    full_present_ = true;
}

void CardputerHal::setScalePercent(int32_t percent) {
    if (percent < 50) percent = 50;
    if (percent > 200) percent = 200;
#ifdef LAVA_CAPTFT
    if (percent == scale_percent_) return;
    scale_percent_ = percent;
    layout();
    full_present_ = true;
    dirty_ = true;
    canvas_dirty_ = true;
    present();
#else
    (void)percent;
#endif
}

void CardputerHal::present() {
    if (headless_) return;
    if (awaiting_first_frame_) {
        // Vm::load() cleared the visible buffer and installed the new
        // program's palette. Do not push that blank buffer: a 320x240 menu
        // can spend a second scanning the card before its first Refresh(),
        // and the light background would flash white over the previous
        // program's final frame. Any direct visible draw or Refresh() ends
        // the hold.
        dirty_ = true;
        canvas_dirty_ = true;
        return;
    }
    if (!panel_enabled_) {
        // Diagnostic mode: keep the canvas and VM running without touching
        // the shared SPI bus.
        dirty_ = false;
        canvas_dirty_ = false;
        return;
    }
    prof::Scope prof_scope(prof::kPresent);
    const uint32_t present_start_us = micros();
    if (visible_.size() !=
            static_cast<size_t>(view_width_) * static_cast<size_t>(view_height_) ||
        work_.size() != visible_.size() ||
        x_taps_.size() != static_cast<size_t>(dst_width_) ||
        y_taps_.size() != static_cast<size_t>(dst_height_) ||
        line_buf_.size() != static_cast<size_t>(dst_width_) ||
        row_hash_.size() != static_cast<size_t>(view_height_) ||
        src_changed_.size() != static_cast<size_t>(view_height_) ||
        dst_changed_.size() != static_cast<size_t>(dst_height_) ||
        weight_total_ <= 0) {
        return;
    }
    const bool full = layout_dirty_ || full_present_;
    if (full) {
        if (layout_dirty_) {
            // A new window size/scale: wipe the whole panel first, otherwise
            // the previous frame's pixels remain in the letterbox bands.
            panelDisplay().fillScreen(TFT_BLACK);
            layout_dirty_ = false;
        }
        full_present_ = false;
    }
    bool any = false;
    for (int32_t y = 0; y < view_height_; ++y) {
        const uint32_t hash = rowHash(
            visible_.data() + static_cast<size_t>(y) * view_width_, view_width_);
        const bool changed = full || row_hash_[static_cast<size_t>(y)] != hash;
        src_changed_[static_cast<size_t>(y)] = changed ? 1 : 0;
        row_hash_[static_cast<size_t>(y)] = hash;
        any = any || changed;
    }
    if (any) {
        for (int32_t y = 0; y < dst_height_; ++y) {
            const ScaleTap& tap = y_taps_[static_cast<size_t>(y)];
            dst_changed_[static_cast<size_t>(y)] =
                (src_changed_[static_cast<size_t>(tap.s0)] ||
                 src_changed_[static_cast<size_t>(tap.s1)]) ? 1 : 0;
        }
#ifdef LAVA_CAPTFT
        panelDisplay().startWrite();
        if (stream_regions_) {
            // Stream each run of consecutive changed rows through one panel
            // window: the ILI9341 address counter advances by itself, so only
            // one CASET/RASET/RAMWR sequence is needed per run instead of one
            // per row.
            int32_t run_start = -1;
            const auto pushRun = [&](int32_t y0, int32_t y1) {
                panelDisplay().beginRegion(dst_x_, dst_y_ + y0, dst_width_,
                                           y1 - y0);
                for (int32_t y = y0; y < y1; ++y) {
                    uint32_t mark_us = micros();
                    renderScaledRow(y, line_buf_.data());
                    render_us_total_ += micros() - mark_us;
                    mark_us = micros();
                    panelDisplay().writeRow(line_buf_.data(), dst_width_);
                    push_us_total_ += micros() - mark_us;
                    ++present_rows_total_;
                }
                panelDisplay().endRegion();
            };
            for (int32_t y = 0; y < dst_height_; ++y) {
                if (dst_changed_[static_cast<size_t>(y)]) {
                    if (run_start < 0) run_start = y;
                } else if (run_start >= 0) {
                    pushRun(run_start, y);
                    run_start = -1;
                }
            }
            if (run_start >= 0) pushRun(run_start, dst_height_);
        } else {
            for (int32_t y = 0; y < dst_height_; ++y) {
                if (!dst_changed_[static_cast<size_t>(y)]) continue;
                uint32_t mark_us = micros();
                renderScaledRow(y, line_buf_.data());
                render_us_total_ += micros() - mark_us;
                mark_us = micros();
                panelDisplay().pushImage(dst_x_, dst_y_ + y, dst_width_, 1,
                                         line_buf_.data());
                push_us_total_ += micros() - mark_us;
                ++present_rows_total_;
            }
        }
        panelDisplay().endWrite();
#else
        panelDisplay().startWrite();
        for (int32_t y = 0; y < dst_height_; ++y) {
            if (!dst_changed_[static_cast<size_t>(y)]) continue;
            uint32_t mark_us = micros();
            renderScaledRow(y, line_buf_.data());
            render_us_total_ += micros() - mark_us;
            mark_us = micros();
            panelDisplay().pushImage(dst_x_, dst_y_ + y, dst_width_, 1,
                                     line_buf_.data());
            push_us_total_ += micros() - mark_us;
            ++present_rows_total_;
        }
        panelDisplay().endWrite();
#endif
        ++present_count_;
        last_present_ms_ = millis();
    }
    present_us_last_ = micros() - present_start_us;
    present_us_total_ += present_us_last_;
    ++present_stat_count_;
    dirty_ = false;
    canvas_dirty_ = false;
}

void CardputerHal::rebuildPaletteLuts() {
    for (int i = 0; i < 256; ++i) {
        const uint16_t rgb = palette_[i];
        const uint32_t r5 = (rgb >> 11) & 0x1f;
        const uint32_t g6 = (rgb >> 5) & 0x3f;
        const uint32_t b5 = rgb & 0x1f;
        lut_red_[i] = static_cast<uint8_t>((r5 * 255u + 15u) / 31u);
        lut_green_[i] = static_cast<uint8_t>((g6 * 255u + 31u) / 63u);
        lut_blue_[i] = static_cast<uint8_t>((b5 * 255u + 15u) / 31u);
    }
}

void CardputerHal::renderScaledRow(int32_t y, uint16_t* out) const {
    if (scale_fast_ && integer_scale_ &&
        src_row_.size() == static_cast<size_t>(dst_height_) &&
        src_col_.size() == static_cast<size_t>(dst_width_)) {
        // Every destination pixel samples exactly one source pixel.
        const uint8_t* row = visible_.data() +
                             static_cast<size_t>(src_row_[y]) * view_width_;
        for (int32_t x = 0; x < dst_width_; ++x) {
            out[x] = palette_[row[src_col_[x]]];
        }
        return;
    }
    if (scale_fast_ && scale3x2_) {
        renderScaledRow3x2(y, out);
        return;
    }
    // Expand the palette to 8-bit channels (cached), then box-filter the taps.
    // Per-axis weights sum to the source dimension, so the 2D total is
    // view_width*view_height (weight_total_).
    const ScaleTap& ty = y_taps_[static_cast<size_t>(y)];
    const uint8_t* row0 = visible_.data() + static_cast<size_t>(ty.s0) * view_width_;
    const uint8_t* row1 = visible_.data() + static_cast<size_t>(ty.s1) * view_width_;
    for (int32_t x = 0; x < dst_width_; ++x) {
        const ScaleTap& tx = x_taps_[static_cast<size_t>(x)];
        const int32_t w00 = ty.w0 * tx.w0;
        const int32_t w10 = ty.w1 * tx.w0;
        const int32_t w01 = ty.w0 * tx.w1;
        const int32_t w11 = ty.w1 * tx.w1;
        const uint8_t i00 = row0[tx.s0];
        const uint8_t i10 = row1[tx.s0];
        const uint8_t i01 = row0[tx.s1];
        const uint8_t i11 = row1[tx.s1];
        const int32_t r = (lut_red_[i00] * w00 + lut_red_[i10] * w10 +
                           lut_red_[i01] * w01 + lut_red_[i11] * w11) /
                          weight_total_;
        const int32_t g = (lut_green_[i00] * w00 + lut_green_[i10] * w10 +
                           lut_green_[i01] * w01 + lut_green_[i11] * w11) /
                          weight_total_;
        const int32_t b = (lut_blue_[i00] * w00 + lut_blue_[i10] * w10 +
                           lut_blue_[i01] * w01 + lut_blue_[i11] * w11) /
                          weight_total_;
        out[x] = static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) |
                                       (b >> 3));
    }
}

void CardputerHal::renderScaledRow3x2(int32_t y, uint16_t* out) const {
    // 3 destination rows/columns per 2 source rows/columns. Destination 3k
    // copies source 2k, 3k+1 averages sources 2k and 2k+1, 3k+2 copies 2k+1.
    // Every tap has the same weight, so each channel is a sum of 1, 2 or 4
    // values divided by that count.
    const int32_t k = y / 3;
    const int32_t ycase = y - k * 3;
    const uint8_t* row_a =
        visible_.data() + static_cast<size_t>(2 * k) * view_width_;
    const uint8_t* row_b = row_a;
    if (ycase == 1) {
        row_b = row_a + view_width_;
    } else if (ycase == 2) {
        row_a += view_width_;
        row_b = row_a;
    }
    const bool vertical = ycase == 1;
    const auto pack = [](int32_t r, int32_t g, int32_t b) {
        return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) |
                                     (b >> 3));
    };
    const int32_t pairs = view_width_ / 2;
    for (int32_t j = 0; j < pairs; ++j) {
        const uint8_t a0 = row_a[2 * j];
        const uint8_t a1 = row_a[2 * j + 1];
        const int32_t ox = 3 * j;
        if (!vertical) {
            out[ox] = palette_[a0];
            out[ox + 2] = palette_[a1];
            out[ox + 1] = pack((lut_red_[a0] + lut_red_[a1]) >> 1,
                               (lut_green_[a0] + lut_green_[a1]) >> 1,
                               (lut_blue_[a0] + lut_blue_[a1]) >> 1);
        } else {
            const uint8_t b0 = row_b[2 * j];
            const uint8_t b1 = row_b[2 * j + 1];
            out[ox] = pack((lut_red_[a0] + lut_red_[b0]) >> 1,
                           (lut_green_[a0] + lut_green_[b0]) >> 1,
                           (lut_blue_[a0] + lut_blue_[b0]) >> 1);
            out[ox + 2] = pack((lut_red_[a1] + lut_red_[b1]) >> 1,
                               (lut_green_[a1] + lut_green_[b1]) >> 1,
                               (lut_blue_[a1] + lut_blue_[b1]) >> 1);
            out[ox + 1] =
                pack((lut_red_[a0] + lut_red_[b0] + lut_red_[a1] +
                      lut_red_[b1]) >> 2,
                     (lut_green_[a0] + lut_green_[b0] + lut_green_[a1] +
                      lut_green_[b1]) >> 2,
                     (lut_blue_[a0] + lut_blue_[b0] + lut_blue_[a1] +
                      lut_blue_[b1]) >> 2);
        }
    }
}

uint8_t CardputerHal::readPixelAt(bool visible, int32_t x, int32_t y) const {
    if (x < 0 || x >= view_width_ || y < 0 || y >= view_height_) return 0;
    const std::vector<uint8_t>& buffer = visible ? visible_ : work_;
    return buffer[static_cast<size_t>(y) * view_width_ + static_cast<size_t>(x)];
}

void CardputerHal::writePixelAt(bool visible, int32_t x, int32_t y, uint8_t value) {
    if (x < 0 || x >= view_width_ || y < 0 || y >= view_height_) return;
    std::vector<uint8_t>& buffer = visible ? visible_ : work_;
    buffer[static_cast<size_t>(y) * view_width_ + static_cast<size_t>(x)] = value;
    if (visible) canvas_dirty_ = true;
}

void CardputerHal::invertPixelAt(bool visible, int32_t x, int32_t y) {
    if (x < 0 || x >= view_width_ || y < 0 || y >= view_height_) return;
    std::vector<uint8_t>& buffer = visible ? visible_ : work_;
    uint8_t& value = buffer[static_cast<size_t>(y) * view_width_ + static_cast<size_t>(x)];
    value = static_cast<uint8_t>(value ^ invertMask());
    if (visible) canvas_dirty_ = true;
}

uint8_t CardputerHal::paintValue(int32_t kind) const {
    if (graph_mode_ == 1) return kind == 0 ? 0 : 1;
    return kind == 0 ? bgcolor_ : fgcolor_;
}

uint8_t CardputerHal::invertMask() const {
    if (graph_mode_ == 4) return 0x0f;
    if (graph_mode_ == 8) return 0xff;
    return 0x01;
}

void CardputerHal::applyRasterOp(bool visible, int32_t x, int32_t y, uint8_t source,
                                 int32_t op, bool inverted_branch) {
    // LavaXVM write_comm() bit operations, expressed on palette values.
    if (inverted_branch) source = static_cast<uint8_t>(source ^ invertMask());
    uint8_t dest = readPixelAt(visible, x, y);
    switch (op & 7) {
    case 3: dest = static_cast<uint8_t>(dest | source); break;
    case 4: dest = static_cast<uint8_t>(dest & source); break;
    case 5: dest = static_cast<uint8_t>(dest ^ source); break;
    default: dest = source; break;
    }
    writePixelAt(visible, x, y, dest);
}

void CardputerHal::markDirty() {
    last_draw_ms_ = millis();
    dirty_ = true;
}

void CardputerHal::clearScreen() {
    if (headless_) return;
    prof::Scope prof_scope(prof::kClearScreen);
    // LavaXVM clearscreen(): clears the offscreen draw buffer to 0 (2-colour)
    // or bgcolor.
    std::fill(work_.begin(), work_.end(),
              static_cast<uint8_t>(graph_mode_ == 1 ? 0 : bgcolor_));
    markDirty();
}

void CardputerHal::clearVisible() {
    if (headless_) return;
    prof::Scope prof_scope(prof::kClearVisible);
    // LavaXVM SetGraphMode(): memsets the visible LCD buffer to 0.
    std::fill(visible_.begin(), visible_.end(), 0);
    canvas_dirty_ = true;
    markDirty();
}

void CardputerHal::setGraphState(int32_t mode, int32_t bgcolor, int32_t fgcolor) {
    // A color change only affects pixels drawn after it; the existing palette
    // indices stay valid. Only a graph-mode change can reinterpret them, so
    // leave the row diff in charge for SetFgColor/SetBgColor. This lets the
    // editor push just the rows it actually repainted instead of a full frame
    // on every color change.
    const bool mode_changed = graph_mode_ != mode;
    graph_mode_ = mode;
    bgcolor_ = static_cast<uint8_t>(bgcolor);
    fgcolor_ = static_cast<uint8_t>(fgcolor);
    if (mode_changed) full_present_ = true;
    markDirty();
}

void CardputerHal::setPalette(const uint8_t* bgr) {
    if (bgr == nullptr) return;
    prof::Scope prof_scope(prof::kSetPalette);
    for (int i = 0; i < 256; ++i) {
        const uint8_t blue = bgr[i * 3];
        const uint8_t green = bgr[i * 3 + 1];
        const uint8_t red = bgr[i * 3 + 2];
        palette_[i] = static_cast<uint16_t>(((red & 0xF8) << 8) |
                                            ((green & 0xFC) << 3) | (blue >> 3));
    }
    rebuildPaletteLuts();
    full_present_ = true;
    canvas_dirty_ = true;
    dirty_ = true;
}

void CardputerHal::fade(int32_t level) {
    if (headless_) return;
    if (graph_mode_ == 1) return;
    prof::Scope prof_scope(prof::kFade);
    awaiting_first_frame_ = false;
    const uint8_t fade_value = static_cast<uint8_t>((level & 0xf) ^ 0xf);
    for (size_t i = 0; i < visible_.size() && i < work_.size(); ++i) {
        const uint8_t pixel = work_[i];
        visible_[i] = pixel < fade_value ? fade_value : pixel;
    }
    canvas_dirty_ = true;
    markDirty();
}

void CardputerHal::textOut(int32_t x, int32_t y, const char* text, int32_t mode) {
    if (headless_) return;
    if (text == nullptr) return;
    prof::Scope prof_scope(prof::kTextOut);
    if (trace_text_) {
        Serial.printf("TX %d %d %d eip=%u ptr=%d caller=%u:", static_cast<int>(x),
                      static_cast<int>(y), static_cast<int>(mode),
                      vm_for_trace_ ? static_cast<unsigned>(vm_for_trace_->lastTextEip()) : 0u,
                      vm_for_trace_ ? static_cast<int>(vm_for_trace_->lastTextPointer()) : 0,
                      vm_for_trace_ ? static_cast<unsigned>(vm_for_trace_->lastTextCaller()) : 0u);
        if (vm_for_trace_) {
            Serial.printf(" str=0x%x@0x%x", static_cast<unsigned>(vm_for_trace_->lastStringValue()),
                          static_cast<unsigned>(vm_for_trace_->lastStringEip()));
            Serial.printf(" strlen(ptr=0x%x)=%d",
                          static_cast<unsigned>(vm_for_trace_->lastStrlenPointer()),
                          static_cast<int>(vm_for_trace_->lastStrlenResult()));
            const int32_t* slots = vm_for_trace_->lastFuncSlots();
            Serial.printf(" func(argc=%u frame=%d slots=%d,%d,%d,%d)",
                          static_cast<unsigned>(vm_for_trace_->lastFuncArgc()),
                          static_cast<int>(vm_for_trace_->lastFuncFrame()),
                          static_cast<int>(slots[0]), static_cast<int>(slots[1]),
                          static_cast<int>(slots[2]), static_cast<int>(slots[3]));
        }
        for (size_t i = 0; i < 20 && text[i] != 0; ++i) {
            Serial.printf(" %02x", static_cast<unsigned char>(text[i]));
        }
        Serial.print('\n');
    }
    const bool visible = (mode & 64) != 0;
    if (visible) awaiting_first_frame_ = false;
    const int op = mode & 7;
    const bool inverted_branch = (mode & 8) != 0 || op == 2;
    const bool large_font = (mode & 0x80) != 0;
    // write_comm() mirrors when the glyph width is a whole number of source
    // bytes: 8/16 in 2-colour mode, any even width in 4bpp mode, always in
    // 8bpp mode. All glyph widths here are even, so only the 2-colour mode
    // restricts mirroring to the large font.
    const bool mirror = (mode & 0x20) != 0 && (graph_mode_ != 1 || large_font);
    const int32_t ascii_width = large_font ? 8 : 6;
    const int32_t ascii_height = large_font ? 16 : 12;
    const int32_t gb_width = large_font ? 16 : 12;
    // Editor content may request integer pixel scaling in mode bits 8..11.
    int32_t scale = (static_cast<uint32_t>(mode) >> 8) & 0x0f;
    if (scale < 1) scale = 1;
    if (scale > 4) scale = 4;
    const int32_t ascii_advance = ascii_width * scale;
    const int32_t gb_advance = gb_width * scale;
    const size_t length = std::strlen(text);
    size_t pos = 0;
    // Editor text sets bit 12 so negative x clips instead of wrapping: a
    // horizontally scrolled line passes x = ED_CODE_X - left_px.
    const bool signed_x = (static_cast<uint32_t>(mode) & 0x1000u) != 0;
    int32_t font_x = signed_x ? x : static_cast<int32_t>(static_cast<uint16_t>(x));
    const int32_t font_y = static_cast<uint16_t>(y);
    const auto paint = [&](int32_t px, int32_t py, bool bit) {
        const uint8_t source =
            graph_mode_ == 1 ? static_cast<uint8_t>(bit ? 1 : 0)
                             : static_cast<uint8_t>(bit ? fgcolor_ : bgcolor_);
        applyRasterOp(visible, px, py, source, op, inverted_branch);
    };
    // The editor redraws a whole screen of text every frame, so the common
    // op (plain copy) gets a direct row store instead of one read+write
    // helper call per pixel. OR/AND/XOR and the inverted variants keep the
    // generic per-pixel path; partially clipped glyphs use it too.
    const bool simple_op = !inverted_branch && (op & 7) != 3 && (op & 7) != 4 &&
                           (op & 7) != 5;
    const uint8_t fg = graph_mode_ == 1 ? 1 : fgcolor_;
    const uint8_t bg = graph_mode_ == 1 ? 0 : bgcolor_;
    uint8_t* canvas = visible ? visible_.data() : work_.data();
    while (font_x < view_width_ && pos < length) {
        const uint8_t code = static_cast<uint8_t>(text[pos++]);
        if (code == 0) break;
        if (code < 128) {
            // LavaXVM: ascii+code*12 for the small font, ascii8+code*16 for
            // the large one (ascii8 starts after the 128 12-byte glyphs).
            const int64_t address =
                (large_font ? kAscii8Offset : kAsciiOffset) +
                static_cast<int64_t>(code) * (large_font ? 16 : 12);
            for (int32_t row = 0; row < ascii_height; ++row) {
                const uint8_t bits = lavaFontByte(address + row);
                const int32_t py = font_y + row;
                const int32_t py0 = font_y + row * scale;
                if (scale == 1 && simple_op && font_x >= 0 &&
                    font_x < view_width_ &&
                    font_x + ascii_width <= view_width_ &&
                    py >= 0 && py < view_height_) {
                    uint8_t* dst = canvas +
                                   static_cast<size_t>(py) * view_width_ +
                                   static_cast<size_t>(font_x);
                    for (int32_t col = 0; col < ascii_width; ++col) {
                        const int32_t source_col =
                            mirror ? (ascii_width - 1 - col) : col;
                        dst[col] = ((bits >> (7 - source_col)) & 1u) ? fg : bg;
                    }
                } else {
                    for (int32_t col = 0; col < ascii_width; ++col) {
                        const int32_t source_col =
                            mirror ? (ascii_width - 1 - col) : col;
                        const bool on = ((bits >> (7 - source_col)) & 1u) != 0;
                        const int32_t px = static_cast<int32_t>(font_x) + col * scale;
                        for (int32_t sy = 0; sy < scale; ++sy) {
                            for (int32_t sx = 0; sx < scale; ++sx) {
                                paint(px + sx, py0 + sy, on);
                            }
                        }
                    }
                }
            }
            font_x += ascii_advance;
        } else {
            const uint8_t low = pos < length ? static_cast<uint8_t>(text[pos++]) : 0;
            const int64_t glyph_address = lavaGbAddress(code, low, large_font);
            for (int32_t row = 0; row < gb_width; ++row) {
                const uint16_t bits = static_cast<uint16_t>(
                    (lavaFontByte(glyph_address + row * 2) << 8) |
                    lavaFontByte(glyph_address + row * 2 + 1));
                const int32_t py = font_y + row;
                const int32_t py0 = font_y + row * scale;
                if (scale == 1 && simple_op && font_x >= 0 &&
                    font_x < view_width_ &&
                    font_x + gb_width <= view_width_ &&
                    py >= 0 && py < view_height_) {
                    uint8_t* dst = canvas +
                                   static_cast<size_t>(py) * view_width_ +
                                   static_cast<size_t>(font_x);
                    for (int32_t col = 0; col < gb_width; ++col) {
                        const int32_t source_col =
                            mirror ? (gb_width - 1 - col) : col;
                        dst[col] = ((bits >> (15 - source_col)) & 1u) ? fg : bg;
                    }
                } else {
                    for (int32_t col = 0; col < gb_width; ++col) {
                        const int32_t source_col =
                            mirror ? (gb_width - 1 - col) : col;
                        const bool on = ((bits >> (15 - source_col)) & 1u) != 0;
                        const int32_t px = static_cast<int32_t>(font_x) + col * scale;
                        for (int32_t sy = 0; sy < scale; ++sy) {
                            for (int32_t sx = 0; sx < scale; ++sx) {
                                paint(px + sx, py0 + sy, on);
                            }
                        }
                    }
                }
            }
            font_x += gb_advance;
        }
    }
    if (visible) canvas_dirty_ = true;
    markDirty();
}

int32_t CardputerHal::getPoint(int32_t x, int32_t y) {
    if (headless_) return 0;
    // LavaXVM get_dot(): the raw visible-buffer byte (palette index).
    return readPixelAt(true, x, y);
}

void CardputerHal::line(int32_t x0in, int32_t y0in, int32_t x1in, int32_t y1in,
                        int32_t mode) {
    if (headless_) return;
    const int32_t kind = mode & 3;
    if (kind == 3) return;
    prof::Scope prof_scope(prof::kLine);
    const bool visible = (mode & 64) != 0;
    if (visible) awaiting_first_frame_ = false;
    const auto putDot = [&](uint16_t xx, uint16_t yy) {
        if (xx >= static_cast<uint16_t>(view_width_)) return;
        if (yy >= static_cast<uint16_t>(view_height_)) return;
        if (kind == 2) {
            invertPixelAt(visible, xx, yy);
        } else {
            writePixelAt(visible, xx, yy, paintValue(kind));
        }
    };
    uint16_t x0 = static_cast<uint16_t>(x0in);
    uint16_t y0 = static_cast<uint16_t>(y0in);
    uint16_t x1 = static_cast<uint16_t>(x1in);
    uint16_t y1 = static_cast<uint16_t>(y1in);
    if (x0 == x1) {
        const uint16_t start = y0 < y1 ? y0 : y1;
        const uint16_t end = y0 < y1 ? y1 : y0;
        for (uint32_t yy = start; yy <= end; ++yy) {
            putDot(x0, static_cast<uint16_t>(yy));
        }
        markDirty();
        return;
    }
    if (y0 == y1) {
        if (y0 >= static_cast<uint16_t>(view_height_)) return;
        uint16_t start = x0;
        uint16_t end = x1;
        if (start > end) std::swap(start, end);
        if (start >= static_cast<uint16_t>(view_width_)) return;
        if (end >= static_cast<uint16_t>(view_width_)) {
            end = static_cast<uint16_t>(view_width_ - 1);
        }
        for (uint32_t xx = start; xx <= end; ++xx) {
            putDot(static_cast<uint16_t>(xx), y0);
        }
        markDirty();
        return;
    }
    if (x1 < x0) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }
    const uint16_t delta_x = static_cast<uint16_t>(x1 - x0);
    const uint16_t delta_y = static_cast<uint16_t>(
        std::abs(static_cast<int>(y1) - static_cast<int>(y0)));
    const int incy = y1 > y0 ? 1 : -1;
    const uint16_t distance = delta_x > delta_y ? delta_x : delta_y;
    uint16_t tt = 0;
    uint16_t xerr = 0;
    uint16_t yerr = 0;
    uint16_t xx = x0;
    uint16_t yy = y0;
    for (;;) {
        putDot(xx, yy);
        xerr = static_cast<uint16_t>(xerr + delta_x);
        yerr = static_cast<uint16_t>(yerr + delta_y);
        if (xerr >= distance) {
            xerr = static_cast<uint16_t>(xerr - distance);
            ++xx;
        }
        if (yerr >= distance) {
            yerr = static_cast<uint16_t>(yerr - distance);
            yy = static_cast<uint16_t>(yy + incy);
        }
        ++tt;
        if (distance < tt) break;
    }
    markDirty();
}

void CardputerHal::ellipse(int32_t xin, int32_t yin, int32_t rx, int32_t ry, int32_t fill,
                           int32_t mode) {
    if (headless_) return;
    const int32_t kind = mode & 3;
    if (kind == 3) return;
    prof::Scope prof_scope(prof::kEllipse);
    const bool visible = (mode & 64) != 0;
    if (visible) awaiting_first_frame_ = false;
    const auto putPixel = [&](int32_t px, int32_t py) {
        if (px < 0 || py < 0 || px >= view_width_ || py >= view_height_) return;
        if (kind == 2) {
            invertPixelAt(visible, px, py);
        } else {
            writePixelAt(visible, px, py, paintValue(kind));
        }
    };
    const int32_t x0 = static_cast<int16_t>(static_cast<uint16_t>(xin));
    const int32_t y0 = static_cast<int16_t>(static_cast<uint16_t>(yin));
    const uint16_t distant_a = static_cast<uint16_t>(rx);
    const uint16_t distant_b = static_cast<uint16_t>(ry);
    const bool fill_mode = fill != 0;
    int32_t* circle_buf = circle_buf_.data();
    if (fill_mode) {
        std::fill(circle_buf_.begin(), circle_buf_.end(), -1);
    }
    const auto putDot4 = [&](int32_t x, int32_t y, int32_t cx, int32_t cy, bool filled) {
        if (filled) {
            if (cy - y >= 0 && cy - y < view_height_) {
                if (x >= circle_buf[cy - y]) circle_buf[cy - y] = x;
            }
            if (cy + y >= 0 && cy + y < view_height_) {
                if (x >= circle_buf[cy + y]) circle_buf[cy + y] = x;
            }
        } else if (x == 0) {
            putPixel(cx, cy + y);
            putPixel(cx, cy - y);
        } else if (y == 0) {
            putPixel(cx + x, cy);
            putPixel(cx - x, cy);
        } else {
            putPixel(cx + x, cy + y);
            putPixel(cx - x, cy + y);
            putPixel(cx + x, cy - y);
            putPixel(cx - x, cy - y);
        }
    };
    if (distant_a == 0) {
        putPixel(x0, y0);
        markDirty();
        return;
    }
    const uint16_t circle_r = distant_a > distant_b ? distant_a : distant_b;
    int32_t incx = -1;
    int32_t incy = 1;
    int32_t fy = 1;
    int32_t fx = 1 - 2 * static_cast<int32_t>(circle_r);
    int32_t fxy = 0;
    uint16_t delta_x = 0;
    uint16_t delta_y = 0;
    uint16_t dot_start = 0;
    int32_t temp_x = distant_a;
    int32_t temp_y = 0;
    putDot4(temp_x, temp_y, x0, y0, fill_mode);
    do {
        if (fxy >= 0) {
            delta_x = static_cast<uint16_t>(delta_x + distant_a);
            if (delta_x >= circle_r) {
                temp_x += incx;
                delta_x = static_cast<uint16_t>(delta_x - circle_r);
                if (temp_x + 1 != static_cast<int32_t>(distant_a)) {
                    putDot4(temp_x, temp_y, x0, y0, fill_mode);
                }
            }
            fxy -= std::abs(fx);
            fx += 2;
            if (fx < 0 || fx >= 3) continue;
            incy = -incy;
            fy = -fy + 2;
            fxy = -fxy;
        } else {
            delta_y = static_cast<uint16_t>(delta_y + distant_b);
            if (delta_y >= circle_r) {
                delta_y = static_cast<uint16_t>(delta_y - circle_r);
                temp_y += incy;
                if ((temp_y == 1 || temp_y == 2) && dot_start == 0) {
                    putDot4(static_cast<int32_t>(distant_a), temp_y, x0, y0, fill_mode);
                } else {
                    dot_start = 1;
                    putDot4(temp_x, temp_y, x0, y0, fill_mode);
                }
            }
            fxy += std::abs(fy);
            fy += 2;
            if (fy < 0 || fy > 2) continue;
            incx = -incx;
            fx = -fx + 2;
            fxy = -fxy;
        }
    } while (temp_x);
    if (fill_mode) {
        for (int32_t row = 0; row < view_height_; ++row) {
            if (circle_buf[row] < 0) continue;
            const int32_t span = circle_buf[row] * 2 + 1;
            for (int32_t j = 0; j < span; ++j) {
                putPixel(x0 - circle_buf[row] + j, row);
            }
        }
    }
    markDirty();
}

void CardputerHal::fillRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t mode) {
    if (headless_) return;
    const int32_t kind = mode & 3;
    if (kind == 3) return;
    // HAL contract: bit 64 set selects the visible buffer. The VM applies
    // LavaXVM's point/line/circle/ellipse bit-64 inversion before calling.
    prof::Scope prof_scope(prof::kFillRect);
    const bool visible = (mode & 64) != 0;
    if (visible) awaiting_first_frame_ = false;
    uint16_t left = static_cast<uint16_t>(x1);
    uint16_t right = static_cast<uint16_t>(x2);
    if (left > right) std::swap(left, right);
    if (left >= static_cast<uint16_t>(view_width_)) left = view_width_ - 1;
    if (right >= static_cast<uint16_t>(view_width_)) right = view_width_ - 1;
    uint16_t top = static_cast<uint16_t>(y1);
    uint16_t bottom = static_cast<uint16_t>(y2);
    if (top > bottom) std::swap(top, bottom);
    if (top >= static_cast<uint16_t>(view_height_)) top = view_height_ - 1;
    if (bottom >= static_cast<uint16_t>(view_height_)) bottom = view_height_ - 1;
    for (int32_t y = top; y <= static_cast<int32_t>(bottom); ++y) {
        for (int32_t x = left; x <= static_cast<int32_t>(right); ++x) {
            if (kind == 2) invertPixelAt(visible, x, y);
            else writePixelAt(visible, x, y, paintValue(kind));
        }
    }
    markDirty();
}

void CardputerHal::rect(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t mode) {
    if (headless_) return;
    const int32_t kind = mode & 3;
    if (kind == 3) return;
    // HAL contract: bit 64 set selects the visible buffer. The VM applies
    // LavaXVM's point/line/circle/ellipse bit-64 inversion before calling.
    prof::Scope prof_scope(prof::kRect);
    const bool visible = (mode & 64) != 0;
    if (visible) awaiting_first_frame_ = false;
    uint16_t left = static_cast<uint16_t>(x1);
    uint16_t right = static_cast<uint16_t>(x2);
    if (left > right) std::swap(left, right);
    if (left >= static_cast<uint16_t>(view_width_)) left = view_width_ - 1;
    if (right >= static_cast<uint16_t>(view_width_)) right = view_width_ - 1;
    uint16_t top = static_cast<uint16_t>(y1);
    uint16_t bottom = static_cast<uint16_t>(y2);
    if (top > bottom) std::swap(top, bottom);
    if (top >= static_cast<uint16_t>(view_height_)) top = view_height_ - 1;
    if (bottom >= static_cast<uint16_t>(view_height_)) bottom = view_height_ - 1;
    const auto plot = [&](int32_t x, int32_t y) {
        if (kind == 2) invertPixelAt(visible, x, y);
        else writePixelAt(visible, x, y, paintValue(kind));
    };
    for (int32_t x = left; x <= static_cast<int32_t>(right); ++x) plot(x, top);
    for (int32_t y = top; y <= static_cast<int32_t>(bottom); ++y) plot(left, y);
    for (int32_t y = top; y <= static_cast<int32_t>(bottom); ++y) plot(right, y);
    for (int32_t x = left; x <= static_cast<int32_t>(right); ++x) plot(x, bottom);
    markDirty();
}

void CardputerHal::point(int32_t x, int32_t y, int32_t mode) {
    if (headless_) return;
    const int32_t kind = mode & 3;
    if (kind == 3) return;
    prof::Scope prof_scope(prof::kPoint);
    const bool visible = (mode & 64) != 0;
    if (visible) awaiting_first_frame_ = false;
    if (kind == 2) {
        invertPixelAt(visible, x, y);
    } else {
        writePixelAt(visible, x, y, paintValue(kind));
    }
    markDirty();
}

void CardputerHal::getBlock(int32_t xin, int32_t yin, int32_t win, int32_t hin,
                            int32_t mode, uint8_t* out) {
    if (headless_) return;
    if (out == nullptr) return;
    prof::Scope prof_scope(prof::kGetBlock);
    const bool visible = (mode & 64) != 0;
    const uint16_t width = static_cast<uint16_t>(win);
    const uint16_t height = static_cast<uint16_t>(hin);
    if (width == 0 || height == 0) return;
    const uint16_t x_bak = static_cast<uint16_t>(xin);
    const uint16_t y_bak = static_cast<uint16_t>(yin);
    const auto pixel = [&](uint32_t x, uint32_t y) -> uint8_t {
        if (x >= static_cast<uint32_t>(view_width_)) return 0;
        if (y >= static_cast<uint32_t>(view_height_)) return 0;
        return readPixelAt(visible, static_cast<int32_t>(x), static_cast<int32_t>(y));
    };
    if (graph_mode_ == 1) {
        // c_getblock(): width is converted to bytes (>>3) and x is aligned.
        const uint16_t bytes_per_row = static_cast<uint16_t>(width >> 3);
        const uint16_t aligned_x = static_cast<uint16_t>(x_bak & 0xfff8);
        size_t out_index = 0;
        for (uint16_t row = 0; row < height; ++row) {
            for (uint16_t byte = 0; byte < bytes_per_row; ++byte) {
                uint8_t bits = 0;
                for (int bit = 0; bit < 8; ++bit) {
                    const uint32_t px = aligned_x + static_cast<uint32_t>(byte) * 8 + bit;
                    const uint32_t py = y_bak + row;
                    if (pixel(px, py) != 0) {
                        bits |= static_cast<uint8_t>(1u << (7 - bit));
                    }
                }
                out[out_index++] = bits;
            }
        }
    } else if (graph_mode_ == 4) {
        const uint16_t bytes_per_row =
            static_cast<uint16_t>((static_cast<uint16_t>(width & 0xfff8)) >> 1);
        const uint16_t aligned_x = static_cast<uint16_t>(x_bak & 0xfff8);
        size_t out_index = 0;
        for (uint16_t row = 0; row < height; ++row) {
            for (uint16_t byte = 0; byte < bytes_per_row; ++byte) {
                const uint32_t px = aligned_x + static_cast<uint32_t>(byte) * 2;
                const uint32_t py = y_bak + row;
                const uint8_t high = static_cast<uint8_t>(pixel(px, py) & 0x0f);
                const uint8_t low = static_cast<uint8_t>(pixel(px + 1, py) & 0x0f);
                out[out_index++] = static_cast<uint8_t>((high << 4) | low);
            }
        }
    } else {
        size_t out_index = 0;
        for (uint16_t row = 0; row < height; ++row) {
            for (uint16_t col = 0; col < width; ++col) {
                out[out_index++] =
                    pixel(static_cast<uint32_t>(x_bak) + col,
                          static_cast<uint32_t>(y_bak) + row);
            }
        }
    }
}

void CardputerHal::writeBlock(int32_t xin, int32_t yin, int32_t win, int32_t hin,
                              int32_t mode, const uint8_t* in) {
    if (headless_) return;
    // LavaXVM c_writeblock()/write_comm(): one destination byte per pixel, the
    // source packing depends on the graph mode (1bpp bits, 4bpp nibbles or
    // 8bpp bytes), bit 0x20 mirrors the source row and the low four bits are
    // the raster op.
    if (in == nullptr) return;
    prof::Scope prof_scope(prof::kWriteBlock);
    uint16_t width = static_cast<uint16_t>(win);
    uint16_t height = static_cast<uint16_t>(hin);
    if (width == 0 || height == 0) return;
    const bool visible = (mode & 64) != 0;
    if (visible) awaiting_first_frame_ = false;
    const bool negative = (mode & 0x20) != 0;
    const int op = mode & 7;
    const bool inverted_branch = (mode & 8) != 0 || op == 2;
    uint16_t bytes_per_row = 0;
    bool mirror = false;
    if (graph_mode_ == 1) {
        bytes_per_row = static_cast<uint16_t>((width + 7) >> 3);
        mirror = negative && (width & 7) == 0;
    } else if (graph_mode_ == 4) {
        bytes_per_row = static_cast<uint16_t>((width + 1) >> 1);
        mirror = negative && (width & 1) == 0;
    } else {
        bytes_per_row = width;
        mirror = negative;
    }
    const uint16_t width_orig = width;
    int32_t x_bak = static_cast<int32_t>(static_cast<uint16_t>(xin));
    uint16_t y = static_cast<uint16_t>(yin);
    const uint8_t* td = in;
    if (y >= static_cast<uint16_t>(view_height_)) {
        const int32_t temp = 0x10000 - static_cast<int32_t>(y);
        if (height <= temp) return;
        height = static_cast<uint16_t>(height - temp);
        td += static_cast<size_t>(temp) * bytes_per_row;
        y = 0;
    }
    if (static_cast<int32_t>(y) + height > view_height_) {
        height = static_cast<uint16_t>(view_height_ - static_cast<int32_t>(y));
    }
    int32_t source_base = 0; // first source pixel after left clipping
    if (x_bak >= view_width_) {
        const int32_t temp = 0x10000 - x_bak;
        if (width <= temp) return;
        width = static_cast<uint16_t>(width - temp);
        source_base = temp;
        if (graph_mode_ == 1) {
            if ((temp & 7) != 0) {
                ++width;
                x_bak = -(temp & 7);
                if (width > view_width_ - x_bak) {
                    width = static_cast<uint16_t>(view_width_ - x_bak);
                }
            } else {
                x_bak = 0;
                if (width > view_width_) width = view_width_;
            }
        } else if (graph_mode_ == 4) {
            if ((temp & 1) != 0) {
                ++width;
                x_bak = -1;
                if (width > view_width_ + 1) width = view_width_ + 1;
            } else {
                x_bak = 0;
                if (width > view_width_) width = view_width_;
            }
        } else {
            x_bak = 0;
            if (width > view_width_) width = view_width_;
        }
    } else if (x_bak + width > view_width_) {
        width = static_cast<uint16_t>(view_width_ - x_bak);
    }
    const int32_t skip = x_bak < 0 ? -x_bak : 0;
    // Fast path for the common opaque 1bpp map/tile copy: overwrite, no
    // mirror/inversion, and no clipping remaining. The general path below
    // still handles every other raster operation and packing mode.
    if (graph_mode_ == 1 && !negative && !inverted_branch && op == 1 &&
        source_base == 0 && skip == 0 && x_bak >= 0 && width > 0 &&
        height > 0 &&
        x_bak + static_cast<int32_t>(width) <= view_width_ &&
        static_cast<int32_t>(y) + static_cast<int32_t>(height) <= view_height_) {
        std::vector<uint8_t>& target = visible ? visible_ : work_;
        uint8_t* dest = target.data() + static_cast<size_t>(y) * view_width_ +
                        static_cast<size_t>(x_bak);
        lava::writeBlock1bppOpaque(dest, view_width_, td, bytes_per_row,
                                   width, height);
        if (visible) canvas_dirty_ = true;
        markDirty();
        return;
    }
    const uint8_t* row_ptr = td;
    for (uint16_t row = 0; row < height; ++row, ++y) {
        int32_t x = x_bak < 0 ? 0 : x_bak;
        for (int32_t j = skip; j < static_cast<int32_t>(width); ++j, ++x) {
            int32_t source_index = source_base + (j - skip);
            if (mirror) {
                source_index = static_cast<int32_t>(width_orig) - 1 - source_index;
            }
            if (source_index < 0) source_index = 0;
            uint8_t source = 0;
            if (graph_mode_ == 1) {
                const uint8_t byte = row_ptr[source_index >> 3];
                source = static_cast<uint8_t>(
                    (byte >> (7 - (source_index & 7))) & 1u);
            } else if (graph_mode_ == 4) {
                const uint8_t byte = row_ptr[source_index >> 1];
                source = static_cast<uint8_t>((source_index & 1)
                                                  ? (byte & 0x0f)
                                                  : (byte >> 4));
            } else {
                source = row_ptr[source_index];
            }
            applyRasterOp(visible, x, y, source, op, inverted_branch);
        }
        row_ptr += bytes_per_row;
    }
    markDirty();
}

void CardputerHal::textLayerCell(int32_t cell_x, int32_t cell_y, int32_t cell_w,
                                 int32_t cell_h, bool gb, uint16_t code) {
    if (headless_) return;
    // LavaXVM update_lcd_small()/update_lcd_large(): the VM computes the
    // reference small_left/small_up offsets, so (cell_x, cell_y) is already
    // the glyph's top-left pixel. The small console uses the 6x12/12x12
    // fonts, the large console the 8x16/16x16 fonts. Glyphs are opaque.
    prof::Scope prof_scope(prof::kTextLayer);
    const bool large = cell_w >= 8;
    (void)cell_h;
    awaiting_first_frame_ = false;
    const auto valueFor = [&](bool ink) -> uint8_t {
        if (graph_mode_ == 1) return static_cast<uint8_t>(ink ? 1 : 0);
        return static_cast<uint8_t>(ink ? fgcolor_ : bgcolor_);
    };
    if (!gb) {
        int32_t width;
        int32_t height;
        int32_t gx;
        int32_t gy;
        int64_t address;
        if (large) {
            width = 8;
            height = 16;
            gx = cell_x;
            gy = cell_y;
            address = code < 128
                          ? kAscii8Offset + static_cast<int64_t>(code) * 16
                          : -1;
        } else {
            width = 6;
            height = 12;
            gx = cell_x;
            gy = cell_y;
            address = code < 128
                          ? kAsciiOffset + static_cast<int64_t>(code) * 12
                          : -1;
        }
        for (int32_t row = 0; row < height; ++row) {
            const uint8_t bits = lavaFontByte(address < 0 ? -1 : address + row);
            for (int32_t col = 0; col < width; ++col) {
                const bool ink = ((bits >> (7 - col)) & 1u) != 0;
                writePixelAt(true, gx + col, gy + row, valueFor(ink));
            }
        }
    } else {
        int32_t width;
        int32_t height;
        int32_t gx;
        int32_t gy;
        if (large) {
            width = 16;
            height = 16;
            gx = cell_x;
            gy = cell_y;
        } else {
            width = 12;
            height = 12;
            gx = cell_x;
            gy = cell_y;
        }
        const int64_t glyph_address =
            lavaGbAddress(static_cast<uint8_t>(code >> 8),
                          static_cast<uint8_t>(code & 0xff), large);
        for (int32_t row = 0; row < height; ++row) {
            const uint16_t bits = static_cast<uint16_t>(
                (lavaFontByte(glyph_address + row * 2) << 8) |
                lavaFontByte(glyph_address + row * 2 + 1));
            for (int32_t col = 0; col < width; ++col) {
                const bool ink = ((bits >> (15 - col)) & 1u) != 0;
                writePixelAt(true, gx + col, gy + row, valueFor(ink));
            }
        }
    }
    canvas_dirty_ = true;
    markDirty();
}

uint32_t CardputerHal::millis() const {
    return static_cast<uint32_t>(::millis());
}

size_t CardputerHal::freeMemory() const {
    // The VM sizes a 24/32-bit program's data area from the largest contiguous
    // block; ESP.getFreeHeap() overstates what a single allocation can take.
    return static_cast<size_t>(ESP.getMaxAllocHeap());
}

size_t CardputerHal::totalFreeMemory() const {
    // Automatic data paging can use several smaller free blocks as separate
    // page frames, so it needs the total free heap rather than the largest
    // single block.
    return static_cast<size_t>(ESP.getFreeHeap());
}

void CardputerHal::refresh() {
    if (headless_) return;
    prof::Scope prof_scope(prof::kRefresh);
    // LavaXVM scroll_to_lcd(): copy the offscreen buffer onto the visible one.
    awaiting_first_frame_ = false;
    visible_ = work_;
    canvas_dirty_ = true;
    markDirty();
}

void CardputerHal::xdraw(int32_t mode) {
    if (headless_) return;
    prof::Scope prof_scope(prof::kXdraw);
    if (mode == 6) {
        // c_xdraw mode 6 copies the visible buffer into the offscreen buffer.
        work_ = visible_;
        markDirty();
        return;
    }
    if (mode < 0 || mode > 5) return;
    const uint8_t fill = static_cast<uint8_t>(graph_mode_ == 1 ? 0 : bgcolor_);
    // Modes 0..5 are equivalent to the reference's snapshot-then-write loop;
    // doing them in place avoids a full-canvas allocation/copy per call.
    lava::xdrawBuffer(work_.data(), view_width_, view_height_, mode, fill);
    markDirty();
}

void CardputerHal::snapshotViewport(uint8_t* out) {
    if (headless_) return;
    // Device GRAPH/GBUF mirror: 160x80 1bpp, nonzero pixels are ink.
    if (out == nullptr) return;
    const size_t stride = static_cast<size_t>(view_width_) / 8;
    for (int32_t y = 0; y < view_height_; ++y) {
        for (size_t byte = 0; byte < stride; ++byte) {
            uint8_t bits = 0;
            for (int bit = 0; bit < 8; ++bit) {
                if (readPixelAt(true, static_cast<int32_t>(byte) * 8 + bit, y) != 0) {
                    bits |= static_cast<uint8_t>(1u << (7 - bit));
                }
            }
            out[static_cast<size_t>(y) * stride + byte] = bits;
        }
    }
}

void CardputerHal::delayMs(int32_t ms) {
    // Start timing before the panel push: the game's Delay() is its frame
    // pacing and the original LCD update was effectively instant. Counting
    // the SPI transfer inside the delay hides most of it behind the game's
    // own wait instead of adding ~20 ms to every frame.
    const uint32_t start = ::millis();
    if (canvas_dirty_ && ms > 0) {
        present();
    }
    {
        prof::Scope prof_scope(prof::kDelay);
        while (static_cast<int32_t>(::millis() - start) < ms) {
            if (key_pump_) key_pump_();
            if (abort_delay_ && abort_delay_()) break;
            ::delay(1);
        }
    }
    if (canvas_dirty_) present();
}

void CardputerHal::flush() {
    if (headless_) return;
    if (canvas_dirty_) present();
}

void CardputerHal::repaint() {
    if (headless_) return;
    // The panel keeps no framebuffer of its own and loses its image in light
    // sleep. Recompute the letterbox bands and push the visible canvas.
    awaiting_first_frame_ = false;
    layout_dirty_ = true;
    dirty_ = true;
    canvas_dirty_ = true;
    present();
}

bool CardputerHal::needsPresent() const {
    if (headless_) return false;
    // Present after the drawing has settled (MyGVM's redraw timeout) OR when
    // a whole frame interval has passed. The second condition matters for
    // games like tetris that redraw continuously: without it last_draw_ms_ is
    // refreshed before the 60 ms window ever elapses, so the panel would
    // freeze at the first frame while the VM keeps running.
    const uint32_t now = millis();
#ifdef LAVA_CAPTFT
    // The external panel is faster; present sooner so continuously redrawing
    // games are not capped at the internal panel's 10 fps.
    return dirty_ && (now - last_draw_ms_ >= 30 || now - last_present_ms_ >= 50);
#else
    return dirty_ && (now - last_draw_ms_ >= 60 || now - last_present_ms_ >= 100);
#endif
}

void CardputerHal::dumpColorFrame(Stream& output) {
    // P6 PPM of the logical window, palette-expanded from the visible buffer.
    // The 1bpp dumps collapse colour to luminance; this keeps the real colours
    // for 4/8-colour mode verification.
    const int width = view_width_;
    const int height = view_height_;
    output.printf("P6\n%d %d\n255\n", width, height);
    for (int32_t y = 0; y < height; ++y) {
        for (int32_t x = 0; x < width; ++x) {
            const uint16_t rgb = palette_[readPixelAt(true, x, y)];
            const uint8_t channels[3] = {
                static_cast<uint8_t>(((rgb >> 11) & 0x1f) * 255u / 31u),
                static_cast<uint8_t>(((rgb >> 5) & 0x3f) * 255u / 63u),
                static_cast<uint8_t>((rgb & 0x1f) * 255u / 31u)};
            output.write(channels, 3);
        }
    }
    output.flush();
}

void CardputerHal::dumpPanelFrame(Stream& output) {
    // P6 PPM of what present() sends to the panel: the scaled window centred
    // with black letterbox bars. Lets the scaling/layout be verified without
    // a camera (240x135 internally, 320x240 on the external ILI9341).
    output.printf("P6\n%d %d\n255\n", kPanelWidth, kPanelHeight);
    std::vector<uint16_t> row(static_cast<size_t>(dst_width_), 0);
    for (int32_t y = 0; y < kPanelHeight; ++y) {
        const bool inside_y = y >= dst_y_ && y < dst_y_ + dst_height_;
        if (inside_y) {
            renderScaledRow(y - dst_y_, row.data());
        }
        for (int32_t x = 0; x < kPanelWidth; ++x) {
            uint16_t rgb = 0;
            if (inside_y && x >= dst_x_ && x < dst_x_ + dst_width_) {
                rgb = row[static_cast<size_t>(x - dst_x_)];
            }
            const uint8_t channels[3] = {
                static_cast<uint8_t>(((rgb >> 11) & 0x1f) * 255u / 31u),
                static_cast<uint8_t>(((rgb >> 5) & 0x3f) * 255u / 63u),
                static_cast<uint8_t>((rgb & 0x1f) * 255u / 31u)};
            output.write(channels, 3);
        }
    }
    output.flush();
}

void CardputerHal::showStatus(const char* title, const char* detail) {
    // The error path can run after a failed framebuffer allocation; drawing
    // into the empty buffers would fault.
    if (headless_ || visible_.empty() || work_.empty()) return;
    // Draw a small white banner with the 6x12 font at the bottom of the
    // logical window.
    awaiting_first_frame_ = false;
    const int32_t banner_top = view_height_ > 24 ? view_height_ - 24 : 0;
    for (int32_t y = banner_top; y < view_height_; ++y) {
        for (int32_t x = 0; x < view_width_; ++x) {
            writePixelAt(true, x, y, 0);
        }
    }
    const uint8_t ink = graph_mode_ == 1 ? 1 : fgcolor_;
    const auto drawText = [&](const char* text, int32_t x0, int32_t y0) {
        int32_t x = x0;
        for (const char* p = text; *p != 0 && x + 5 < view_width_; ++p) {
            const uint8_t c = static_cast<uint8_t>(*p);
            const int64_t address = kAsciiOffset + static_cast<int64_t>(c & 0x7f) * 12;
            for (int32_t row = 0; row < 12; ++row) {
                const uint8_t bits = lavaFontByte(address + row);
                for (int32_t col = 0; col < 6; ++col) {
                    if (((bits >> (7 - col)) & 1u) != 0) {
                        writePixelAt(true, x + col, y0 + row, ink);
                    }
                }
            }
            x += 6;
        }
    };
    drawText(title, 4, 59);
    drawText(detail, 4, 69);
    canvas_dirty_ = true;
    present();
}

void CardputerHal::checkScalePaths(Stream& output) {
    if (dst_width_ <= 0 || dst_height_ <= 0 ||
        visible_.size() !=
            static_cast<size_t>(view_width_) * static_cast<size_t>(view_height_)) {
        output.print("SCALECHK invalid\n");
        return;
    }
    std::vector<uint16_t> fast(static_cast<size_t>(dst_width_));
    std::vector<uint16_t> reference(static_cast<size_t>(dst_width_));
    uint32_t mismatches = 0;
    int32_t first_y = -1;
    int32_t first_x = -1;
    uint16_t first_fast = 0;
    uint16_t first_ref = 0;
    for (int32_t y = 0; y < dst_height_; ++y) {
        scale_fast_ = true;
        renderScaledRow(y, fast.data());
        scale_fast_ = false;
        renderScaledRow(y, reference.data());
        for (int32_t x = 0; x < dst_width_; ++x) {
            if (fast[static_cast<size_t>(x)] ==
                reference[static_cast<size_t>(x)]) {
                continue;
            }
            ++mismatches;
            if (first_y < 0) {
                first_y = y;
                first_x = x;
                first_fast = fast[static_cast<size_t>(x)];
                first_ref = reference[static_cast<size_t>(x)];
            }
        }
    }
    scale_fast_ = true;
    output.printf(
        "SCALECHK dst=%dx%d integer=%d scale3x2=%d mismatch=%u first=%d,%d "
        "%04x/%04x\n",
        static_cast<int>(dst_width_), static_cast<int>(dst_height_),
        integer_scale_ ? 1 : 0, scale3x2_ ? 1 : 0,
        static_cast<unsigned>(mismatches), static_cast<int>(first_y),
        static_cast<int>(first_x), static_cast<unsigned>(first_fast),
        static_cast<unsigned>(first_ref));
}

void CardputerHal::dumpFrame(Stream& output) {
    const int width = view_width_;
    const int height = view_height_;
    std::vector<uint8_t> pixels(static_cast<size_t>(width) * height, 0);
    for (int32_t y = 0; y < height; ++y) {
        for (int32_t x = 0; x < width; ++x) {
            const uint16_t rgb = palette_[readPixelAt(true, x, y)];
            const std::array<uint8_t, 3> channels = {
                static_cast<uint8_t>(((rgb >> 11) & 0x1f) * 255u / 31u),
                static_cast<uint8_t>(((rgb >> 5) & 0x3f) * 255u / 63u),
                static_cast<uint8_t>((rgb & 0x1f) * 255u / 31u)};
            pixels[static_cast<size_t>(y) * width + x] =
                pixelLuminance(channels) < 128 ? 1 : 0;
        }
    }
    std::vector<uint8_t> pbm;
    if (!lava::packPbm1(pixels, width, height, pbm)) {
        output.print("ERR frame\n");
        return;
    }
    output.write(pbm.data(), pbm.size());
    output.flush();
}

void CardputerHal::dumpWorkFrame(Stream& output) {
    const int width = view_width_;
    const int height = view_height_;
    std::vector<uint8_t> pixels(static_cast<size_t>(width) * height, 0);
    for (int32_t y = 0; y < height; ++y) {
        for (int32_t x = 0; x < width; ++x) {
            const uint16_t rgb = palette_[readPixelAt(false, x, y)];
            const std::array<uint8_t, 3> channels = {
                static_cast<uint8_t>(((rgb >> 11) & 0x1f) * 255u / 31u),
                static_cast<uint8_t>(((rgb >> 5) & 0x3f) * 255u / 63u),
                static_cast<uint8_t>((rgb & 0x1f) * 255u / 31u)};
            pixels[static_cast<size_t>(y) * width + x] =
                pixelLuminance(channels) < 128 ? 1 : 0;
        }
    }
    std::vector<uint8_t> pbm;
    if (!lava::packPbm1(pixels, width, height, pbm)) {
        output.print("ERR frame\n");
        return;
    }
    output.write(pbm.data(), pbm.size());
    output.flush();
}
