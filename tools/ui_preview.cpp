// Host preview renderer for the pure-LavaX UI library demo.
//
// This is test infrastructure, not part of the library: it runs ui_demo.lav
// on the host VM, renders TextOut/Block/Line into a 320x240 palette buffer,
// and writes PPM frames after each scripted key. Build from lava-cardputer/:
//
//   g++ -std=c++17 -O2 -Ilib/LavaVM/src tools/ui_preview.cpp \
//       lib/LavaVM/src/lava_vm.cpp lib/LavaVM/src/gb2312.cpp -o .test-build/ui_preview
//   .test-build/ui_preview ide/ui_demo.lav /tmp/ui-preview
#include "lava_vm.h"
#include "lava_fonts.h"
#include "lava_font_tail.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int64_t kAscii8Offset = 1536;
constexpr int64_t kGbOffset = 1536 + 2048;
constexpr int64_t kGb16Offset = kGbOffset + 81 * 94 * 24;
constexpr int64_t kFontSize = kGb16Offset + 81 * 94 * 32;

uint8_t fontByte(int64_t address) {
    if (address < 0 || address >= kFontSize) return 0;
    if (address < kAscii8Offset) return lava::kLavaAscii[address];
    if (address < kGbOffset) return lava::kLavaAscii8[address - kAscii8Offset];
    if (address < kGb16Offset) return lava::kLavaGb[address - kGbOffset];
    return lava::kLavaGb16[address - kGb16Offset];
}

int64_t gbAddress(uint8_t lead, uint8_t low, bool large) {
    const int64_t row = lead < 0xB0 ? (lead - 0xA1) : (lead - 0xA7);
    const int64_t offset = (row * 94 + (low - 0xA1)) * (large ? 32 : 24);
    return (large ? kGb16Offset : kGbOffset) + offset;
}

struct PreviewHal final : lava::Hal {
    int32_t width = 320;
    int32_t height = 240;
    std::vector<uint8_t> work;
    std::vector<uint8_t> visible;
    uint8_t palette[256][3] = {};
    int32_t graph_mode = 1;
    int32_t bgcolor = 0;
    int32_t fgcolor = 1;

    bool setScreenSize(int32_t w, int32_t h) override {
        width = w;
        height = h;
        work.assign(static_cast<size_t>(w) * h, 0);
        visible.assign(static_cast<size_t>(w) * h, 0);
        return true;
    }
    void clearScreen() override {
        std::fill(work.begin(), work.end(), static_cast<uint8_t>(bgcolor));
    }
    void setGraphState(int32_t mode, int32_t bg, int32_t fg) override {
        graph_mode = mode;
        bgcolor = bg;
        fgcolor = fg;
    }
    void setPalette(const uint8_t* bgr) override {
        std::memcpy(palette, bgr, 256 * 3);
    }
    void fillRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                  int32_t mode) override {
        std::vector<uint8_t>& target = (mode & 64) ? visible : work;
        const int op = mode & 7;
        const int32_t color = (op == 0) ? bgcolor : fgcolor;
        for (int32_t y = y1; y <= y2; ++y) {
            if (y < 0 || y >= height) continue;
            for (int32_t x = x1; x <= x2; ++x) {
                if (x < 0 || x >= width) continue;
                uint8_t& p = target[static_cast<size_t>(y) * width + x];
                if (op == 2) p = static_cast<uint8_t>(~p & 0xff);
                else p = static_cast<uint8_t>(color);
            }
        }
    }
    void rect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
              int32_t mode) override {
        line(x1, y1, x2, y1, mode);
        line(x2, y1, x2, y2, mode);
        line(x2, y2, x1, y2, mode);
        line(x1, y2, x1, y1, mode);
    }
    void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
              int32_t mode) override {
        std::vector<uint8_t>& target = (mode & 64) ? visible : work;
        int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
        int32_t sx = x0 < x1 ? 1 : -1;
        int32_t dy = y1 > y0 ? -(y1 - y0) : -(y0 - y1);
        int32_t sy = y0 < y1 ? 1 : -1;
        int32_t err = dx + dy;
        for (;;) {
            if (x0 >= 0 && x0 < width && y0 >= 0 && y0 < height) {
                target[static_cast<size_t>(y0) * width + x0] =
                    static_cast<uint8_t>(fgcolor);
            }
            if (x0 == x1 && y0 == y1) break;
            const int32_t e2 = err * 2;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
    void textOut(int32_t x, int32_t y, const char* text, int32_t mode) override {
        if (text == nullptr) return;
        std::vector<uint8_t>& target = (mode & 64) ? visible : work;
        const bool large = (mode & 0x80) != 0;
        const int32_t aw = large ? 8 : 6;
        const int32_t ah = large ? 16 : 12;
        const int32_t gw = large ? 16 : 12;
        size_t pos = 0;
        int32_t fx = x;
        const size_t len = std::strlen(text);
        while (pos < len && fx < width) {
            const uint8_t c = static_cast<uint8_t>(text[pos++]);
            if (c == 0) break;
            if (c < 128) {
                const int64_t address =
                    (large ? kAscii8Offset : 0) + static_cast<int64_t>(c) * (large ? 16 : 12);
                for (int32_t row = 0; row < ah; ++row) {
                    const uint8_t bits = fontByte(address + row);
                    for (int32_t col = 0; col < aw; ++col) {
                        const int32_t px = fx + col;
                        const int32_t py = y + row;
                        if (px < 0 || px >= width || py < 0 || py >= height) continue;
                        target[static_cast<size_t>(py) * width + px] =
                            static_cast<uint8_t>(((bits >> (7 - col)) & 1u) ? fgcolor : bgcolor);
                    }
                }
                fx += aw;
            } else {
                const uint8_t low = pos < len ? static_cast<uint8_t>(text[pos++]) : 0;
                const int64_t address = gbAddress(c, low, large);
                for (int32_t row = 0; row < gw; ++row) {
                    const uint16_t bits = static_cast<uint16_t>(
                        (fontByte(address + row * 2) << 8) |
                        fontByte(address + row * 2 + 1));
                    for (int32_t col = 0; col < gw; ++col) {
                        const int32_t px = fx + col;
                        const int32_t py = y + row;
                        if (px < 0 || px >= width || py < 0 || py >= height) continue;
                        target[static_cast<size_t>(py) * width + px] =
                            static_cast<uint8_t>(((bits >> (15 - col)) & 1u) ? fgcolor : bgcolor);
                    }
                }
                fx += gw;
            }
        }
    }
    void refresh() override {
        visible = work;
    }
    void delayMs(int32_t) override {}
    uint32_t millis() const override { return 0; }
    int32_t getPoint(int32_t x, int32_t y) override {
        if (x < 0 || x >= width || y < 0 || y >= height) return 0;
        return visible[static_cast<size_t>(y) * width + x];
    }
    void writePpm(const std::string& path) {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n" << width << " " << height << "\n255\n";
        for (int32_t y = 0; y < height; ++y) {
            for (int32_t x = 0; x < width; ++x) {
                const uint8_t index = visible[static_cast<size_t>(y) * width + x];
                // The VM hands the HAL B,G,R triples.
                out.put(static_cast<char>(palette[index][2]));
                out.put(static_cast<char>(palette[index][1]));
                out.put(static_cast<char>(palette[index][0]));
            }
        }
    }
};

class ThemeFileSystem final : public lava::FileBackend {
public:
    int32_t open(const std::string& path, const std::string& mode) override {
        std::string local;
        const std::string theme_prefix = "/lava/themes/";
        const std::string syntax_prefix = "/lava/syntax/";
        const std::string dict_prefix = "/lava/dict/";
        if (path.compare(0, theme_prefix.size(), theme_prefix) == 0) {
            local = "ide/themes/" + path.substr(theme_prefix.size());
        } else if (path.compare(0, syntax_prefix.size(), syntax_prefix) == 0) {
            local = "ide/syntax/" + path.substr(syntax_prefix.size());
        } else if (path.compare(0, dict_prefix.size(), dict_prefix) == 0) {
            local = ".dict-build/host/" + path.substr(dict_prefix.size());
        } else if (path == "/lava/dict-result.txt") {
            local = ".dict-build/host/result.txt";
        } else if (path == "/LavaData/py2gb.ime") {
            local = ".build/LavaData/py2gb.ime";
        } else {
            return 0;
        }
        std::ios::openmode m = std::ios::binary;
        if (mode.find('w') != std::string::npos) m |= std::ios::out | std::ios::trunc;
        else if (mode.find('a') != std::string::npos) m |= std::ios::app;
        else m |= std::ios::in;
        if (mode.find('+') != std::string::npos) m |= std::ios::in | std::ios::out;
        const int32_t handle = next_++;
        files_[handle].open(local, m);
        if (!files_[handle]) {
            files_.erase(handle);
            return 0;
        }
        return handle;
    }
    int32_t read(int32_t handle, uint8_t* out, size_t count) override {
        auto it = files_.find(handle);
        if (it == files_.end()) return -1;
        it->second.read(reinterpret_cast<char*>(out), static_cast<std::streamsize>(count));
        return static_cast<int32_t>(it->second.gcount());
    }
    int32_t write(int32_t handle, const uint8_t* in, size_t count) override {
        auto it = files_.find(handle);
        if (it == files_.end()) return -1;
        it->second.write(reinterpret_cast<const char*>(in), static_cast<std::streamsize>(count));
        return it->second ? static_cast<int32_t>(count) : -1;
    }
    int32_t seek(int32_t handle, int32_t offset, int32_t whence) override {
        auto it = files_.find(handle);
        if (it == files_.end()) return -1;
        std::ios::seekdir dir = std::ios::beg;
        if (whence == 1) dir = std::ios::cur;
        if (whence == 2) dir = std::ios::end;
        it->second.seekg(offset, dir);
        it->second.seekp(offset, dir);
        return static_cast<int32_t>(it->second.tellg());
    }
    int32_t tell(int32_t handle) override {
        auto it = files_.find(handle);
        if (it == files_.end()) return -1;
        return static_cast<int32_t>(it->second.tellg());
    }
    bool eof(int32_t handle) override {
        auto it = files_.find(handle);
        if (it == files_.end()) return true;
        return it->second.peek() == std::char_traits<char>::eof();
    }
    void close(int32_t handle) override {
        auto it = files_.find(handle);
        if (it != files_.end()) {
            it->second.close();
            files_.erase(it);
        }
    }
private:
    std::map<int32_t, std::fstream> files_;
    int32_t next_ = 1;
};

std::vector<uint8_t> readFile(const char* path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), {});
}

} // namespace

int main(int argc, char** argv) {
    const char* program = argc > 1 ? argv[1] : "ide/ui_demo.lav";
    const std::string outdir = argc > 2 ? argv[2] : "/tmp/ui-preview";
    auto bytes = readFile(program);
    if (bytes.empty()) {
        std::fprintf(stderr, "cannot read %s\n", program);
        return 1;
    }
    PreviewHal hal;
    ThemeFileSystem fs;
    lava::Vm vm(hal);
    vm.setFileBackend(&fs);
    if (!vm.load(std::move(bytes))) {
        std::fprintf(stderr, "load failed\n");
        return 1;
    }
    // Left/Right tabs, theme steps, F3 menu, menu navigation. An optional
    // third argument overrides the script with comma-separated key codes,
    // e.g. "22,13,122,104,111,110,103,13,13" for a pinyin dictionary query.
    std::vector<int32_t> scripted = {22, 22, 22, 13, 122, 104, 111, 110, 103, 13, 27, 27};
    if (argc > 3) {
        scripted.clear();
        const std::string spec = argv[3];
        size_t start = 0;
        while (start <= spec.size()) {
            const size_t comma = spec.find(',', start);
            const std::string part = spec.substr(
                start, comma == std::string::npos ? std::string::npos : comma - start);
            if (!part.empty()) scripted.push_back(std::atoi(part.c_str()));
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
    }
    int frame = 0;
    size_t key_index = 0;
    for (;;) {
        lava::VmStatus status = vm.status();
        if (status == lava::VmStatus::kWaitingForKey) {
            char path[256];
            std::snprintf(path, sizeof(path), "%s/frame-%02d.ppm", outdir.c_str(), frame++);
            hal.writePpm(path);
            if (key_index >= scripted.size()) break;
            vm.injectKey(scripted[key_index++]);
            continue;
        }
        if (status == lava::VmStatus::kFinished) break;
        if (status == lava::VmStatus::kError) {
            std::fprintf(stderr, "VM error: %s\n", vm.error().c_str());
            return 1;
        }
        vm.step();
    }
    std::printf("frames=%d\n", frame);
    return 0;
}
