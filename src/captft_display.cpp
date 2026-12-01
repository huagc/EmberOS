#include "captft_display.h"

#ifdef LAVA_CAPTFT

#include <SPI.h>

#include <initializer_list>

#include "soc/soc.h"
#include "soc/spi_reg.h"
#include "soc/spi_struct.h"

namespace {
// TERM512/CapTFT wiring on the Cardputer ADV. SCLK/MOSI are shared with the
// SD card on SPI2; MISO belongs to the SD card (the panel is write-only).
constexpr int kPinSclk = 40;
constexpr int kPinMiso = 39;
constexpr int kPinMosi = 14;
constexpr int kPinDc = 6;
constexpr int kPinCs = 5;
constexpr int kPinRst = 3;
constexpr int kPinSdCs = 12;

constexpr int32_t kPanelWidth = 320;
constexpr int32_t kPanelHeight = 240;
// Address-window commands go out at the proven 40 MHz. Pixel data can run at
// the SPI peripheral's maximum (80 MHz on the ESP32-S3); the Arduino HAL
// cannot switch clocks inside a transaction, so the SPI2 clock register is
// written directly while the bus is idle between the two phases.
constexpr uint32_t kCmdHz = 40000000;
constexpr uint32_t kDataHz = 80000000;

void setBusClockHz(uint32_t hz) {
    auto* dev = reinterpret_cast<volatile spi_dev_t*>(DR_REG_SPI2_BASE);
    dev->clock.val = (hz >= kDataHz) ? SPI_CLK_EQU_SYSCLK
                                     : spiFrequencyToClockDiv(hz);
}

// MADCTL for the LGFX configuration AREA512 uses: memory 240x320, rotation 1,
// offset_rotation 2, RGB order. LGFX computes internal_rotation 3 ->
// MAD_MV|MAD_MY|MAD_ML and adds MAD_BGR (0x08): 0xB8.
constexpr uint8_t kMadCtl = 0xB8;

} // namespace

namespace captft {

Display& display() {
    static Display instance;
    return instance;
}

bool begin() {
    return display().begin();
}

void sleep() {
    display().sleep();
}

void wakeup() {
    display().wakeup();
}

bool Display::begin() {
    if (ready_) return true;

    pinMode(kPinSdCs, OUTPUT);
    digitalWrite(kPinSdCs, HIGH);
    pinMode(kPinCs, OUTPUT);
    digitalWrite(kPinCs, HIGH);
    pinMode(kPinDc, OUTPUT);
    digitalWrite(kPinDc, HIGH);
    pinMode(kPinRst, OUTPUT);

    // The SD library normally initializes this bus; repeat it here so the
    // panel also works if it is brought up first. SPI.begin() is idempotent.
    SPI.begin(kPinSclk, kPinMiso, kPinMosi, kPinSdCs);

    digitalWrite(kPinRst, LOW);
    delay(20);
    digitalWrite(kPinRst, HIGH);
    delay(120);

    startWrite();
    // ILI9341 initialization, same sequence as the Panel_ILI9341 table the
    // AREA512 CapTFT build uses (LovyanGFX, FreeBSD licence).
    const auto cmd = [this](uint8_t opcode,
                            std::initializer_list<uint8_t> data = {}) {
        command(opcode, data.begin(), data.size());
    };
    cmd(0xEF, {0x03, 0x80, 0x02});
    cmd(0xCF, {0x00, 0xC1, 0x30});
    cmd(0xED, {0x64, 0x03, 0x12, 0x81});
    cmd(0xE8, {0x85, 0x00, 0x78});
    cmd(0xCB, {0x39, 0x2C, 0x00, 0x34, 0x02});
    cmd(0xF7, {0x20});
    cmd(0xEA, {0x00, 0x00});
    cmd(0xC0, {0x23});
    cmd(0xC1, {0x10});
    cmd(0xC5, {0x3E, 0x28});
    cmd(0xC7, {0x86});
    cmd(0xB1, {0x00, 0x13});
    cmd(0xF2, {0x00});
    cmd(0x26, {0x01});
    cmd(0xE0, {0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1,
              0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00});
    cmd(0xE1, {0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
              0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F});
    cmd(0xB6, {0x08, 0xC2, 0x27});
    cmd(0x11); // sleep out
    delay(120);
    cmd(0x38); // display inversion off
    cmd(0x29); // display on
    delay(100);
    cmd(0x3A, {0x55}); // 16-bit RGB565
    cmd(0x36, {kMadCtl});
    endWrite();

    ready_ = true;
    fillScreen(0x0000);
    return true;
}

void Display::startWrite() {
    if (in_write_) return;
    SPI.beginTransaction(SPISettings(write_hz_, MSBFIRST, SPI_MODE0));
    in_write_ = true;
}

void Display::endWrite() {
    if (!in_write_) return;
    in_write_ = false;
    SPI.endTransaction();
}

void Display::command(uint8_t cmd, const uint8_t* data, size_t len) {
    digitalWrite(kPinCs, LOW);
    digitalWrite(kPinDc, LOW);
    SPI.transfer(cmd);
    if (len != 0) {
        digitalWrite(kPinDc, HIGH);
        SPI.writeBytes(data, len);
    }
    digitalWrite(kPinCs, HIGH);
}

void Display::beginPixels(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    if (split_clock_) setBusClockHz(kCmdHz);
    const uint8_t columns[4] = {static_cast<uint8_t>(x0 >> 8),
                                static_cast<uint8_t>(x0),
                                static_cast<uint8_t>(x1 >> 8),
                                static_cast<uint8_t>(x1)};
    command(0x2A, columns, 4); // column address set
    const uint8_t rows[4] = {static_cast<uint8_t>(y0 >> 8),
                             static_cast<uint8_t>(y0),
                             static_cast<uint8_t>(y1 >> 8),
                             static_cast<uint8_t>(y1)};
    command(0x2B, rows, 4); // row address set

    // Keep CS low so the pixel stream follows RAMWR without a gap.
    digitalWrite(kPinCs, LOW);
    digitalWrite(kPinDc, LOW);
    SPI.transfer(0x2C);
    digitalWrite(kPinDc, HIGH);
    if (split_clock_) setBusClockHz(kDataHz);
}

void Display::endPixels() {
    digitalWrite(kPinCs, HIGH);
}

void Display::pushImage(int32_t x, int32_t y, int32_t w, int32_t h,
                        const uint16_t* data) {
    if (!ready_ || data == nullptr || w <= 0 || h <= 0) return;
    if (w > kPanelWidth) w = kPanelWidth;
    const bool outer = !in_write_;
    if (outer) startWrite();
    for (int32_t row = 0; row < h; ++row) {
        beginPixels(x, y + row, x + w - 1, y + row);
        const uint16_t* src = data + static_cast<size_t>(row) * w;
        for (int32_t i = 0; i < w; ++i) {
            line_[2 * i] = static_cast<uint8_t>(src[i] >> 8);
            line_[2 * i + 1] = static_cast<uint8_t>(src[i] & 0xFF);
        }
        SPI.writeBytes(line_, static_cast<size_t>(w) * 2);
        endPixels();
    }
    if (outer) endWrite();
}

void Display::beginRegion(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!ready_ || in_region_ || w <= 0 || h <= 0) return;
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > kPanelWidth) w = kPanelWidth - x;
    if (y + h > kPanelHeight) h = kPanelHeight - y;
    if (w <= 0 || h <= 0) return;
    beginPixels(x, y, x + w - 1, y + h - 1);
    in_region_ = true;
}

void Display::writeRow(const uint16_t* data, int32_t w) {
    if (!in_region_ || data == nullptr || w <= 0) return;
    if (w > kPanelWidth) w = kPanelWidth;
    for (int32_t i = 0; i < w; ++i) {
        line_[2 * i] = static_cast<uint8_t>(data[i] >> 8);
        line_[2 * i + 1] = static_cast<uint8_t>(data[i] & 0xFF);
    }
    SPI.writeBytes(line_, static_cast<size_t>(w) * 2);
}

void Display::endRegion() {
    if (!in_region_) return;
    endPixels();
    in_region_ = false;
}

void Display::fillScreen(uint16_t color) {
    if (!ready_) return;
    const bool outer = !in_write_;
    if (outer) startWrite();
    beginPixels(0, 0, kPanelWidth - 1, kPanelHeight - 1);
    const uint8_t hi = static_cast<uint8_t>(color >> 8);
    const uint8_t lo = static_cast<uint8_t>(color & 0xFF);
    for (int32_t i = 0; i < kPanelWidth; ++i) {
        line_[2 * i] = hi;
        line_[2 * i + 1] = lo;
    }
    for (int32_t row = 0; row < kPanelHeight; ++row) {
        SPI.writeBytes(line_, kPanelWidth * 2);
    }
    endPixels();
    if (outer) endWrite();
}

void Display::sleep() {
    if (!ready_) return;
    // This ILI9341 module shows a white field in DISPOFF/SLPIN while its
    // backlight is on (BLK is tied to 3.3V in the TERM512 wiring). Keep the
    // panel on and fill GRAM with black instead; the backlight stays on but
    // the screen reads black. CardputerHal::repaint() redraws on wake.
    fillScreen(0x0000);
}

void Display::wakeup() {
    // The panel was never put into DISPOFF/SLPIN; the caller repaints.
}

} // namespace captft

#endif
