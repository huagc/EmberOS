#pragma once

#ifdef LAVA_CAPTFT

#include <Arduino.h>

// TERM512 / CapTFT external panel for the Cardputer ADV: a 2.8" 320x240
// ILI9341 SPI module wired like the TERM512 kit (SCLK=G40, MOSI=G14 shared
// with the SD card on SPI2, DC=G6, CS=G5, RST=G3; the backlight has no GPIO
// on that wiring).
//
// This is a deliberately small driver on the Arduino SPI bus rather than a
// LovyanGFX device: LGFX takes over the Arduino SPI peripheral (SPI.end() +
// SPI.begin() plus direct SPI register/DMA use), and sharing that takeover
// with the Arduino SD library made SD writes fail and wedge the card. The
// display and the SD card now use the same SPI object and the same bus lock,
// which is the same serialization AREA512 gets from the IDF SPI driver.
namespace captft {

class Display {
public:
    bool begin();

    // M5GFX-compatible subset used by CardputerHal.
    void setColorDepth(int) {}
    void setSwapBytes(bool) {}
    void setRotation(int) {}
    int getRotation() const { return 1; }
    int width() const { return 320; }
    int height() const { return 240; }
    void startWrite();
    void endWrite();
    void pushImage(int32_t x, int32_t y, int32_t w, int32_t h,
                   const uint16_t* data);
    // Multi-row streaming inside an open startWrite()/endWrite() pair: set
    // one address window and feed rows back to back, letting the panel's
    // address counter advance instead of re-issuing CASET/RASET/RAMWR per row.
    void beginRegion(int32_t x, int32_t y, int32_t w, int32_t h);
    void writeRow(const uint16_t* data, int32_t w);
    void endRegion();
    void fillScreen(uint16_t color);
    void sleep();
    void wakeup();
    // Live SPI clock control (diagnostics): the next transaction uses it.
    void setWriteHz(uint32_t hz) { write_hz_ = hz; }
    uint32_t writeHz() const { return write_hz_; }
    // Diagnostic: command bytes at write_hz_ (40 MHz), pixel data at 80 MHz.
    // Both the command phase and the data phase proved unreliable at 80 MHz
    // on this kit's wiring, so the default keeps the whole transfer at 40.
    void setSplitClock(bool enabled) { split_clock_ = enabled; }
    bool splitClock() const { return split_clock_; }

private:
    void command(uint8_t cmd, const uint8_t* data, size_t len);
    void beginPixels(int32_t x0, int32_t y0, int32_t x1, int32_t y1);
    void endPixels();

    // Widest panel row in bytes (320 pixels x 2 bytes).
    uint8_t line_[640] = {};
    uint32_t write_hz_ = 40000000;
    bool split_clock_ = false;
    bool in_write_ = false;
    bool in_region_ = false;
    bool ready_ = false;
};

Display& display();
bool begin();
void sleep();
void wakeup();

} // namespace captft

#endif
