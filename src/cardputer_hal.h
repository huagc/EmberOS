#pragma once

#include <M5Cardputer.h>

#include <array>
#include <functional>
#include <vector>

#include "lava_vm.h"

class CardputerHal final : public lava::Hal {
public:
    CardputerHal() = default;

    bool begin();
    // Power-on EmberOS splash: static pixel-ember mark + EmberOS wordmark,
    // held for 1 s. Called from setup(); showBootSplash() is exposed for the
    // SPLASH debug capture.
    void playBootSplash();
    void showBootSplash();
    void clearScreen() override;
    void clearVisible() override;
    void textOut(int32_t x, int32_t y, const char* text, int32_t mode) override;
    void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t mode) override;
    void fillRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t mode) override;
    void rect(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t mode) override;
    void ellipse(int32_t x, int32_t y, int32_t rx, int32_t ry, int32_t fill, int32_t mode) override;
    void point(int32_t x, int32_t y, int32_t mode) override;
    int32_t getPoint(int32_t x, int32_t y) override;
    void refresh() override;
    void getBlock(int32_t x, int32_t y, int32_t w, int32_t h, int32_t mode, uint8_t* out) override;
    void writeBlock(int32_t x, int32_t y, int32_t w, int32_t h, int32_t mode, const uint8_t* in) override;
    void textLayerCell(int32_t x, int32_t y, int32_t cell_w, int32_t cell_h,
                       bool gb, uint16_t code) override;
    uint32_t millis() const override;
    // Largest allocatable heap block, used to size the data area of 24/32-bit
    // RAM programs.
    size_t freeMemory() const override;
    size_t totalFreeMemory() const override;
    // True while a headless tool (the on-device compiler) owns the VM. The
    // main loop runs much larger step batches and skips the 1 ms frame delay.
    bool headless() const { return headless_; }
    void xdraw(int32_t mode) override;
    void snapshotViewport(uint8_t* out) override;
    void delayMs(int32_t ms) override;
    void flush() override;
    bool needsPresent() const override;
    // Force a full panel repaint from the current visible buffer. Used after
    // light sleep, when the panel lost its content while the CPU was asleep.
    void repaint();
    void setGraphState(int32_t mode, int32_t bgcolor, int32_t fgcolor) override;
    void setPalette(const uint8_t* bgr) override;
    void fade(int32_t level) override;
    bool setScreenSize(int32_t width, int32_t height) override;
    bool hasScreenSize(int32_t width, int32_t height) const override;
    // Tool programs run without a framebuffer: free the canvas buffers and
    // make every drawing entry point a no-op until headless mode is cleared.
    bool setHeadless(bool enabled) override;
    // Do not push the blank visible buffer Vm::load() creates; wait for the
    // new program's first Refresh() or direct visible draw. Called before a
    // program load so a slow startup (the 320x240 launcher scans the card)
    // cannot flash an all-white zeroed buffer over the previous frame.
    void holdFirstFrame() { awaiting_first_frame_ = true; }
    uint32_t presentCount() const { return present_count_; }
    // Diagnostic counters for the present() cost: total wall time, the part
    // spent rendering scaled rows and the part spent pushing them to the panel.
    uint32_t presentStatCount() const { return present_stat_count_; }
    uint32_t presentUsTotal() const { return present_us_total_; }
    uint32_t renderUsTotal() const { return render_us_total_; }
    uint32_t pushUsTotal() const { return push_us_total_; }
    uint32_t presentUsLast() const { return present_us_last_; }
    uint32_t presentRowsTotal() const { return present_rows_total_; }
    void resetPresentStats() {
        present_stat_count_ = 0;
        present_us_total_ = 0;
        render_us_total_ = 0;
        push_us_total_ = 0;
        present_rows_total_ = 0;
    }
    // Force the next present() to push every row (used by the PBENCH command).
    void forceFullPresent() { full_present_ = true; }
    void presentNow() { present(); }
    // Diagnostic: skip panel writes while keeping the canvas/VM running.
    void setPanelEnabled(bool enabled) { panel_enabled_ = enabled; }
    // Diagnostic: stream consecutive changed rows through one panel window
    // (true) or re-issue the address window for every row (false).
    void setStreamRegions(bool enabled) { stream_regions_ = enabled; }
    bool streamRegions() const { return stream_regions_; }
    // Diagnostic: use the integer/3:2 render fast paths (true) or the generic
    // box filter (false). The two must produce identical output.
    void setScaleFast(bool enabled) { scale_fast_ = enabled; }
    bool scaleFast() const { return scale_fast_; }
    // Largest upscale of the window onto the external panel, in percent
    // (150 = the 160x80 -> 240x120 default, 200 = 160x80 -> 320x160).
    void setScalePercent(int32_t percent);
    int32_t scalePercent() const { return scale_percent_; }

    void setTextTrace(bool enabled) { trace_text_ = enabled; }
    void setVmForTrace(const lava::Vm* vm) { vm_for_trace_ = vm; }
    // Called from inside delayMs() so the VM's held-key state stays fresh while
    // the game sleeps (dialogs delay 500 ms before polling checkkey).
    void setKeyPump(std::function<void()> pump) { key_pump_ = std::move(pump); }
    // Called from inside delayMs() so a hotkey can abort a long game delay
    // instead of waiting for it to elapse.
    void setDelayAbort(std::function<bool()> abort) { abort_delay_ = std::move(abort); }

    void showStatus(const char* title, const char* detail);
    void dumpFrame(Stream& output);
    void dumpWorkFrame(Stream& output);
    void dumpColorFrame(Stream& output);
    void dumpPanelFrame(Stream& output);
    // Diagnostic: render every destination row with both the fast path and the
    // generic box filter and report differences (they must be identical).
    void checkScalePaths(Stream& output);

private:
    // The logical LavaX window (160..320 x 80..240) is scaled with a box
    // filter to the largest rectangle of the same aspect ratio that fits the
    // panel and centred there, so the 160x80 default keeps its 2x look on the
    // external panel and 1.5x on the internal one. Each buffer byte is a
    // palette index, matching LavaXVM's one-byte-per-pixel BmpData for graph
    // modes 1, 4 and 8.
#ifdef LAVA_CAPTFT
    // TERM512 external ILI9341: 320x240, with black letterbox bands.
    static constexpr int32_t kPanelWidth = 320;
    static constexpr int32_t kPanelHeight = 240;
#else
    static constexpr int32_t kPanelWidth = 240;
    static constexpr int32_t kPanelHeight = 135;
#endif

    bool trace_text_ = false;
    bool panel_enabled_ = true;
    bool stream_regions_ = true;
    bool scale_fast_ = true;
    int32_t scale_percent_ = 200;
    const lava::Vm* vm_for_trace_ = nullptr;
    std::function<void()> key_pump_;
    std::function<bool()> abort_delay_;

    void layout();
    void present();
    void bootPrepare();
    void bootFill(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t color);
    void bootDrawLogo();
    void bootDrawWordmark(int32_t x, int32_t y, int32_t scale);
    void rebuildPaletteLuts();
    void renderScaledRow(int32_t y, uint16_t* out) const;
    void renderScaledRow3x2(int32_t y, uint16_t* out) const;
    uint8_t readPixelAt(bool visible, int32_t x, int32_t y) const;
    void writePixelAt(bool visible, int32_t x, int32_t y, uint8_t value);
    void invertPixelAt(bool visible, int32_t x, int32_t y);
    uint8_t paintValue(int32_t kind) const; // kind 0 background, 1 foreground
    uint8_t invertMask() const;
    void applyRasterOp(bool visible, int32_t x, int32_t y, uint8_t source,
                       int32_t op, bool inverted_branch);
    void markDirty();

    int32_t view_width_ = 160;
    int32_t view_height_ = 80;
    int32_t dst_width_ = kPanelWidth;
    int32_t dst_height_ = 120;
    int32_t dst_x_ = 0;
    int32_t dst_y_ = 7;
    int32_t weight_total_ = 1;
    // Set when the window layout changes so present() can wipe the panel
    // outside the new scaled rectangle (otherwise a previous window's image
    // stays visible as letterbox bands).
    bool layout_dirty_ = true;
    // Palette/graph changes require a full repaint; otherwise present() only
    // pushes the destination rows whose source rows changed.
    bool full_present_ = true;
    std::vector<uint32_t> row_hash_;
    std::vector<uint8_t> src_changed_;
    std::vector<uint8_t> dst_changed_;

    bool headless_ = false;
    // Set when a cleared visible buffer must not be pushed before the program
    // has produced its first frame. Vm::load() clears the visible buffer and
    // pushes the program's palette; a menu that spends a second scanning the
    // card would otherwise present an all-zero buffer in the new light
    // palette (a white flash) before its first Refresh().
    bool awaiting_first_frame_ = false;
    std::vector<uint8_t> visible_; // palette indices, view_width_ x view_height_
    std::vector<uint8_t> work_;    // offscreen palette indices, same size
    std::array<uint16_t, 256> palette_{}; // RGB565, rebuilt from setPalette()
    // Palette channels expanded to 8 bits, rebuilt only when the palette
    // changes instead of once per scaled row.
    std::array<uint8_t, 256> lut_red_{};
    std::array<uint8_t, 256> lut_green_{};
    std::array<uint8_t, 256> lut_blue_{};
    int32_t graph_mode_ = 1;
    uint8_t bgcolor_ = 0;
    uint8_t fgcolor_ = 15;

    // Nearest-neighbour fast path: when the panel rectangle is an exact
    // integer multiple of the window (the usual 160x80 -> 320x160 on the
    // external panel), each destination pixel samples one source pixel, so
    // the general box filter reduces to a palette lookup.
    bool integer_scale_ = false;
    // Externally visible panel rectangle is exactly 3/2 of the window in both
    // axes (the 160x80 -> 240x120 case): each destination pixel is one source
    // pixel, the average of two, or the average of four, so the box filter
    // reduces to adds and shifts instead of divisions.
    bool scale3x2_ = false;
    std::vector<uint16_t> src_col_;
    std::vector<uint16_t> src_row_;

    std::vector<uint16_t> line_buf_; // one scaled RGB565 output row
    std::vector<int32_t> circle_buf_; // ellipse scanline workspace

    // Box-filter taps. A destination column/row covers [i*src/dst,
    // (i+1)*src/dst) source pixels, so it overlaps at most two source pixels
    // (the minimum scale on this panel is 0.5625). Weights are in units of
    // 1/dst source pixels and sum to src; the 2D weight total is
    // src_width*src_height.
    struct ScaleTap {
        int16_t s0;
        int16_t s1;
        uint16_t w0;
        uint16_t w1;
    };
    std::vector<ScaleTap> x_taps_;
    std::vector<ScaleTap> y_taps_;
    mutable uint32_t last_draw_ms_ = 0;
    mutable uint32_t last_present_ms_ = 0;
    mutable bool dirty_ = false;
    mutable uint32_t present_count_ = 0;
    mutable bool canvas_dirty_ = false;
    // present() diagnostics: cumulative wall time and its two halves.
    uint32_t present_stat_count_ = 0;
    uint32_t present_us_total_ = 0;
    uint32_t present_us_last_ = 0;
    uint32_t render_us_total_ = 0;
    uint32_t push_us_total_ = 0;
    uint32_t present_rows_total_ = 0;
};
