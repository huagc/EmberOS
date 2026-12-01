#include <M5Cardputer.h>
#include <Preferences.h>
#include <SD.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_heap_caps.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "cardputer_hal.h"
#include "key_mapping.h"
#include "polling_keyboard.h"
#include "profile.h"

#ifdef LAVA_CAPTFT
#include "captft_display.h"
#endif

// The on-device compiler, editor and launcher are linked into the firmware
// image and executed in place from flash: no 110/50/28 KB read from the card
// and no heap copy. scripts/embed_lavac.py generates this assembly blob;
// when an image was not built, launch falls back to the SD copy.
extern "C" {
extern const uint8_t lavac_lav_start[];
extern const uint8_t lavac_lav_end[];
extern const uint8_t editor_lav_start[];
extern const uint8_t editor_lav_end[];
extern const uint8_t menu_lav_start[];
extern const uint8_t menu_lav_end[];
}

namespace {
// Cardputer ADV microSD slot (same SPI wiring as the Cardputer).
constexpr int kSdSckPin = 40;
constexpr int kSdMisoPin = 39;
constexpr int kSdMosiPin = 14;
constexpr int kSdCsPin = 12;
// GO button on the Cardputer ADV: GPIO0, active low (the same pin M5Unified
// exposes as BtnA). Used as the light-sleep toggle; not part of the LavaX
// keyboard matrix, so a GO press is never delivered to a program.
constexpr gpio_num_t kGoPin = GPIO_NUM_0;
// Backlight brightness (PWM on GPIO38): Fn+- / Fn+= adjust it in steps. The
// floor keeps a dark screen distinguishable from sleep; values persist in NVS.
constexpr uint8_t kBrightnessStep = 32;
constexpr uint8_t kBrightnessMin = 16;
constexpr uint8_t kBrightnessMax = 255;
constexpr uint8_t kBrightnessDefault = 128;
uint8_t brightness_level = kBrightnessDefault;
// The launcher is an ordinary LavaX program on the card. It writes the
// selected program to kRequestPath and exits; the firmware then runs that
// program and boots the launcher again when the program exits.
constexpr const char* kMenuPath = "/lava/menu.lav";
constexpr const char* kRequestPath = "/lava/menu.run";
constexpr const char* kGameSourcePath = "/LavaData/GameSource.dat";

// LavaX file syscalls backed by the TF card. The VM resolves paths against
// its current directory before calling here; the card layout mirrors the
// game's /LavaData paths. /sys/battery and /sys/brightness are synthesized by
// the firmware so LavaX programs can show the battery and backlight state
// without a syscall extension.
class SdFileBackend final : public lava::FileBackend {
public:
    int32_t open(const std::string& path, const std::string& mode) override {
        prof::Scope prof_scope(prof::kFileOpen);
        for (size_t i = 0; i < slots_.size(); ++i) {
            if (slots_[i].active) continue;
            Slot& slot = slots_[i];
            if (path == "/sys/battery" && !mode.empty() && mode[0] == 'r') {
                char text[12] = {};
                const int32_t level = M5.Power.getBatteryLevel();
                if (level < 0) {
                    std::snprintf(text, sizeof(text), "?\n");
                } else {
                    std::snprintf(text, sizeof(text), "%d%s\n",
                                  static_cast<int>(level),
                                  M5.Power.isCharging() ? "+" : "");
                }
                slot.active = true;
                slot.virtual_file = true;
                slot.position = 0;
                slot.data = text;
                return static_cast<int32_t>(i) + 1;
            }
            if (path == "/sys/brightness" && !mode.empty() && mode[0] == 'r') {
                char text[8] = {};
                std::snprintf(text, sizeof(text), "%u\n",
                              static_cast<unsigned>(brightness_level));
                slot.active = true;
                slot.virtual_file = true;
                slot.position = 0;
                slot.data = text;
                return static_cast<int32_t>(i) + 1;
            }
            fs::File file = SD.open(path.c_str(), mode.c_str());
            if (!file) return 0;
            slot.active = true;
            slot.virtual_file = false;
            slot.file = file;
            slot.position = 0;
            slot.data.clear();
            return static_cast<int32_t>(i) + 1;
        }
        return 0;
    }
    int32_t read(int32_t handle, uint8_t* out, size_t count) override {
        Slot& slot = at(handle);
        if (!slot.active) return -1;
        prof::Scope prof_scope(prof::kFileRead);
        if (slot.virtual_file) {
            const size_t available = slot.data.size() - slot.position;
            const size_t amount = count < available ? count : available;
            if (amount > 0) {
                std::memcpy(out, slot.data.data() + slot.position, amount);
            }
            slot.position += amount;
            return static_cast<int32_t>(amount);
        }
        return static_cast<int32_t>(slot.file.read(out, count));
    }
    int32_t write(int32_t handle, const uint8_t* in, size_t count) override {
        Slot& slot = at(handle);
        if (!slot.active || slot.virtual_file) return -1;
        prof::Scope prof_scope(prof::kFileWrite);
        return static_cast<int32_t>(slot.file.write(in, count));
    }
    int32_t seek(int32_t handle, int32_t offset, int32_t whence) override {
        Slot& slot = at(handle);
        if (!slot.active || whence < 0 || whence > 2) return -1;
        prof::Scope prof_scope(prof::kFileSeek);
        if (slot.virtual_file) {
            int64_t target = offset;
            if (whence == 1) target += static_cast<int64_t>(slot.position);
            else if (whence == 2) target += static_cast<int64_t>(slot.data.size());
            if (target < 0 ||
                target > static_cast<int64_t>(slot.data.size())) {
                return -1;
            }
            slot.position = static_cast<size_t>(target);
            return static_cast<int32_t>(target);
        }
        if (!slot.file.seek(offset, static_cast<SeekMode>(whence))) return -1;
        return static_cast<int32_t>(slot.file.position());
    }
    int32_t tell(int32_t handle) override {
        Slot& slot = at(handle);
        if (!slot.active) return -1;
        if (slot.virtual_file) return static_cast<int32_t>(slot.position);
        return static_cast<int32_t>(slot.file.position());
    }
    bool eof(int32_t handle) override {
        Slot& slot = at(handle);
        if (!slot.active) return true;
        if (slot.virtual_file) return slot.position >= slot.data.size();
        return !slot.file || slot.file.position() >= slot.file.size();
    }
    void close(int32_t handle) override {
        Slot& slot = at(handle);
        if (!slot.active) return;
        if (!slot.virtual_file && slot.file) {
            slot.file.close();
            slot.file = fs::File();
        }
        slot.active = false;
        slot.virtual_file = false;
        slot.position = 0;
        slot.data.clear();
    }
    bool listDir(const std::string& path,
                 std::vector<FileBackend::DirEntry>& out) override {
        fs::File dir = SD.open(path.c_str());
        if (!dir || !dir.isDirectory()) {
            if (dir) dir.close();
            return false;
        }
        fs::File entry = dir.openNextFile();
        while (entry) {
            std::string full = entry.name();
            const size_t slash = full.find_last_of('/');
            if (slash != std::string::npos) full = full.substr(slash + 1);
            FileBackend::DirEntry item;
            item.name = full;
            item.directory = entry.isDirectory();
            item.size = static_cast<uint32_t>(entry.size());
            if (!item.name.empty()) out.push_back(std::move(item));
            entry.close();
            entry = dir.openNextFile();
        }
        dir.close();
        return true;
    }
    bool statPath(const std::string& path, bool& directory,
                  uint32_t& size) override {
        if (path == "/sys/battery" || path == "/sys/brightness") {
            directory = false;
            size = 4;
            return true;
        }
        fs::File file = SD.open(path.c_str());
        if (!file) return false;
        directory = file.isDirectory();
        size = static_cast<uint32_t>(file.size());
        file.close();
        return true;
    }
    bool makeDir(const std::string& path) override {
        return SD.mkdir(path.c_str());
    }
    bool removeFile(const std::string& path) override {
        if (SD.remove(path.c_str())) return true;
        return SD.rmdir(path.c_str());
    }

private:
    struct Slot {
        fs::File file;
        bool active = false;
        bool virtual_file = false;
        std::string data;
        size_t position = 0;
    };
    Slot& at(int32_t handle) {
        static Slot invalid;
        if (handle <= 0 || handle > static_cast<int32_t>(slots_.size())) {
            return invalid;
        }
        return slots_[static_cast<size_t>(handle - 1)];
    }
    std::array<Slot, 4> slots_;
};

SdFileBackend sd_files;

bool mountSdCard() {
    SPI.begin(kSdSckPin, kSdMisoPin, kSdMosiPin, kSdCsPin);
    // AREA512's CapTFT build enables the internal pull-ups on all four SD
    // lines before mounting: Arduino's SPI.begin() leaves MISO as a bare
    // input, and a floating MISO/MOSI garbles CMD0/CMD8 (GO_IDLE_STATE
    // failed). The external panel reconfigures these shared pins, so this is
    // done again on every mount.
    gpio_set_pull_mode(static_cast<gpio_num_t>(kSdSckPin), GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(static_cast<gpio_num_t>(kSdMisoPin), GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(static_cast<gpio_num_t>(kSdMosiPin), GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(static_cast<gpio_num_t>(kSdCsPin), GPIO_PULLUP_ONLY);
#ifdef LAVA_CAPTFT
    // The external panel shares SCK/MOSI with the SD card. At 25 MHz the SD
    // reads became unreliable once the panel was refreshing, so use a slower
    // clock on the shared bus and fall back further if the card still fails.
    constexpr uint32_t kSdHz = 20000000;
#else
    constexpr uint32_t kSdHz = 25000000;
#endif
    if (!SD.begin(kSdCsPin, SPI, kSdHz)) {
        SD.end();
        if (!SD.begin(kSdCsPin, SPI, 4000000)) return false;
    }
    if (SD.cardType() == CARD_NONE) return false;
    SD.mkdir("/lava");
    SD.mkdir("/LavaData");
    return true;
}

bool readSdFile(const char* path, std::vector<uint8_t>& out,
                std::string& error) {
    fs::File file = SD.open(path, FILE_READ);
    if (!file) {
        error = "cannot open";
        return false;
    }
    const size_t size = file.size();
    // The firmware is built with -fno-exceptions: a failed vector allocation
    // calls std::terminate and reboots. Check the largest free block before
    // asking the allocator for the whole image; an oversized .lav should
    // produce LAUNCH ERR, not a reset.
    const size_t largest = static_cast<size_t>(ESP.getMaxAllocHeap());
    if (largest != 0 && size > largest) {
        file.close();
        Serial.printf("LAUNCH ERR image too large %s size=%u largest=%u\n",
                      path, static_cast<unsigned>(size),
                      static_cast<unsigned>(largest));
        error = "image too large";
        return false;
    }
    out.resize(size);
    const size_t got = size == 0 ? 0 : file.read(out.data(), size);
    file.close();
    if (got != size) {
        out.clear();
        error = "read failed";
        return false;
    }
    return true;
}

bool endsWithLav(const std::string& name) {
    if (name.size() < 4) return false;
    std::string tail = name.substr(name.size() - 4);
    for (char& value : tail) {
        if (value >= 'A' && value <= 'Z') value = static_cast<char>(value + 32);
    }
    return tail == ".lav";
}

// Only flat program paths from the launcher's two scan directories are
// accepted: /lava/<name>.lav and /LAVA2/<name>.lav.
bool isLavProgramPath(const std::string& path) {
    if (path.size() < 10 || path.size() > 64) return false;
    size_t prefix = 0;
    if (path.compare(0, 6, "/lava/") == 0) {
        prefix = 6;
    } else if (path.compare(0, 7, "/LAVA2/") == 0) {
        prefix = 7;
    } else {
        return false;
    }
    if (path.find('/', prefix) != std::string::npos) return false;
    if (path.find("..") != std::string::npos) return false;
    if (!endsWithLav(path)) return false;
    fs::File file = SD.open(path.c_str(), FILE_READ);
    if (!file) return false;
    const bool directory = file.isDirectory();
    file.close();
    return !directory;
}

// Read and remove the launcher's selection. Returns false for a missing or
// invalid request; the stale file is removed either way.
bool takeMenuRequest(std::string& path) {
    fs::File file = SD.open(kRequestPath, FILE_READ);
    if (!file) return false;
    char buffer[80] = {};
    const size_t got = file.read(reinterpret_cast<uint8_t*>(buffer), sizeof(buffer) - 1);
    file.close();
    SD.remove(kRequestPath);
    size_t length = 0;
    while (length < got && buffer[length] != '\0' && buffer[length] != '\r' &&
           buffer[length] != '\n') {
        ++length;
    }
    std::string request(buffer, length);
    while (!request.empty() && (request.front() == ' ' || request.front() == '\t')) {
        request.erase(0, 1);
    }
    while (!request.empty() && (request.back() == ' ' || request.back() == '\t')) {
        request.pop_back();
    }
    if (!isLavProgramPath(request)) {
        Serial.printf("LAUNCH ERR request '%s'\n", request.c_str());
        return false;
    }
    path = request;
    return true;
}

void listSdDir(const char* path) {
    fs::File dir = SD.open(path);
    if (!dir || !dir.isDirectory()) {
        Serial.printf("ERR ls %s\n", path);
        return;
    }
    fs::File entry = dir.openNextFile();
    while (entry) {
        Serial.printf("LS %s %u%s\n", entry.name(),
                      static_cast<unsigned>(entry.size()),
                      entry.isDirectory() ? "/" : "");
        entry.close();
        entry = dir.openNextFile();
    }
    dir.close();
    Serial.print("LS done\n");
}

void statSdFile(const char* path) {
    fs::File file = SD.open(path, FILE_READ);
    if (!file) {
        Serial.printf("STAT %s missing\n", path);
        return;
    }
    Serial.printf("STAT %s %u\n", path, static_cast<unsigned>(file.size()));
    file.close();
}

void hexSdFile(const char* path, uint32_t offset, uint32_t length) {
    fs::File file = SD.open(path, FILE_READ);
    if (!file) {
        Serial.printf("ERR hex %s\n", path);
        return;
    }
    if (offset > file.size()) offset = file.size();
    if (length > 256) length = 256;
    if (length > file.size() - offset) length = file.size() - offset;
    file.seek(offset);
    uint8_t buffer[256];
    const size_t got = file.read(buffer, length);
    file.close();
    for (size_t i = 0; i < got; i += 16) {
        Serial.printf("HEX %04x:", static_cast<unsigned>(offset + i));
        for (size_t j = i; j < got && j < i + 16; ++j) {
            Serial.printf(" %02x", buffer[j]);
        }
        Serial.print('\n');
    }
    Serial.print("HEX done\n");
}

// Read exactly `count` bytes from USB serial, or time out. The block-ack
// uploader depends on this: a short read means the CDC receive ring dropped
// bytes during an SD-card stall, which the host answers by resending the
// whole block instead of the file silently losing a chunk.
bool readSerialExact(uint8_t* out, size_t count, uint32_t timeout_ms) {
    size_t got = 0;
    uint32_t last = millis();
    while (got < count) {
        const int available = Serial.available();
        if (available > 0) {
            size_t want = static_cast<size_t>(available);
            if (want > count - got) want = count - got;
            const size_t n = Serial.readBytes(out + got, want);
            if (n > 0) {
                got += n;
                last = millis();
                continue;
            }
        }
        if (millis() - last > timeout_ms) return false;
        delay(1);
    }
    return true;
}

// CRC-16/CCITT over the block header's offset/length plus its payload. The
// uploader adds a magic word as well: a single dropped header byte used to
// shift the fields into a plausible short length, which wrote 16 wrong bytes
// and still ended with a size-only "UPLOAD OK".
uint16_t uploadCrc16(const uint8_t* data, size_t length, uint16_t crc = 0xFFFF) {
    for (size_t i = 0; i < length; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8;
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021)
                                 : static_cast<uint16_t>(crc << 1);
        }
    }
    return crc;
}

void uploadSdFile(const char* path, uint32_t size) {
    fs::File file = SD.open(path, FILE_WRITE);
    if (!file) {
        Serial.printf("UPLOAD ERR open %s\n", path);
        return;
    }
    Serial.print("READY\n");
    Serial.flush();
    uint8_t header[16];
    uint8_t buffer[4096];
    uint32_t received = 0;
    int failures = 0;
    const auto flushInput = []() {
        while (Serial.available() > 0) Serial.read();
    };
    const auto u32le = [](const uint8_t* p) {
        return static_cast<uint32_t>(p[0]) |
               (static_cast<uint32_t>(p[1]) << 8) |
               (static_cast<uint32_t>(p[2]) << 16) |
               (static_cast<uint32_t>(p[3]) << 24);
    };
    while (received < size) {
        // A timed-out or corrupt header means the block did not arrive
        // intact: answer NAK so the host resends it. Give up after a minute
        // of failures so a disconnected host cannot pin the device forever.
        const auto retry = [&]() {
            delay(20);  // let in-flight bytes land before discarding them
            flushInput();
            if (++failures > 60) {
                Serial.print("UPLOAD ERR timeout\n");
                return false;
            }
            Serial.print("UPLOAD NAK\n");
            return true;
        };
        if (!readSerialExact(header, sizeof(header), 3000)) {
            if (!retry()) break;
            continue;
        }
        const uint32_t magic = u32le(header);
        const uint32_t offset = u32le(header + 4);
        const uint32_t length = u32le(header + 8);
        const uint16_t crc = static_cast<uint16_t>(header[12]) |
                             (static_cast<uint16_t>(header[13]) << 8);
        if (magic != 0x4B424C4BU || length == 0 || length > sizeof(buffer)) {
            if (!retry()) break;
            continue;
        }
        if (!readSerialExact(buffer, length, 3000)) {
            if (!retry()) break;
            continue;
        }
        if (uploadCrc16(buffer, length, uploadCrc16(header + 4, 8)) != crc) {
            if (!retry()) break;
            continue;
        }
        if (offset != received) {
            // Duplicate of a block already written (its ACK was lost) or a
            // stale retry: the payload was consumed above, do NOT append it
            // again, and report the real progress.
            Serial.printf("ACK %u\n", static_cast<unsigned>(received));
            continue;
        }
        if (length > size - received) {
            if (!retry()) break;
            continue;
        }
        if (file.write(buffer, length) != length) {
            Serial.print("UPLOAD ERR write\n");
            break;
        }
        received += length;
        failures = 0;
        Serial.printf("ACK %u\n", static_cast<unsigned>(received));
    }
    file.close();
    fs::File check = SD.open(path, FILE_READ);
    const uint32_t on_card = check ? static_cast<uint32_t>(check.size()) : 0;
    if (check) check.close();
    Serial.printf("UPLOAD %s %u/%u card=%u\n",
                  on_card == size ? "OK" : "ERR",
                  static_cast<unsigned>(received), static_cast<unsigned>(size),
                  static_cast<unsigned>(on_card));
}

} // namespace

CardputerHal hal;
lava::Vm vm(hal);
bool text_trace = false;
bool presented_while_waiting = false;
char debug_command[64] = {};
size_t debug_command_length = 0;
bool debug_discard_overflow = false;
std::vector<int32_t> last_held_keys;
std::vector<int32_t> debug_keys; // injected key codes (comma separated)
// One-shot paged-data request for the next launchProgram(): logical data
// bytes and page size. The VM consumes it in loadImage().
size_t paged_data_request = 0;
size_t paged_data_page = 4096;
uint32_t debug_key_until = 0;
std::array<uint8_t, 128> key_state{}; // 0 idle, 1 active pulse, 2 wait release
std::array<uint32_t, 128> key_active_since{};

bool current_is_menu = false;
bool current_is_editor = false;
bool fast_program = false;
std::string current_program_path;

// Shell-backed Exec(): each suspended program has a full VM checkpoint on
// the card while its child runs, so the child gets all the RAM the parent
// used (editor + compiler, compiler + compiled program). Frames nest: the
// editor saves to susp0, the compiler to susp1, ...
constexpr const char* kSnapshotDir = "/lava/ide";
constexpr size_t kMaxSuspendedPrograms = 3;
struct SuspendedFrame {
    std::string program;
    std::string snapshot;
    bool is_menu = false;
    bool paged_data = false;
    size_t data_bytes = 0;
    size_t data_page = 0;
};
std::vector<SuspendedFrame> suspended_frames;

std::string snapshotPath(size_t depth) {
    char path[48];
    std::snprintf(path, sizeof(path), "%s/susp%u.sav", kSnapshotDir,
                  static_cast<unsigned>(depth));
    return path;
}

void clearSuspendedFrames() {
    for (const SuspendedFrame& frame : suspended_frames) {
        SD.remove(frame.snapshot.c_str());
    }
    suspended_frames.clear();
}
bool end_handled = false;
bool waiting_for_menu = false;
bool keys_need_release = false;
uint32_t keys_need_release_since = 0;
bool exit_combo_latched = false;
bool last_raw_ctrl = false;
bool last_raw_opt = false;
bool last_raw_alt = false;
uint32_t menu_due_ms = 0;

void rebuildKeyboardReader() {
    // Reinstall the polling reader (also used as the KRESET recovery).
    // Polling has no GPIO interrupt flag to lose, so a burst of key events
    // cannot leave the controller with unread events forever.
    M5Cardputer.Keyboard.begin(
        std::unique_ptr<KeyboardReader>(new PollingTca8418Reader()));
}

// The on-device compiler is headless: it never draws, needs the screen
// buffers freed for its fixed data area, and is normally executed from the
// embedded flash image (see launchProgram). The launcher's system-tool tag
// uses lavac.lav; lavac_device.lav is the canonical embedded name. Treat both
// as the same tool so the card copy cannot be mistaken for a generic program.
bool isHeadlessTool(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    const std::string base =
        slash == std::string::npos ? path : path.substr(slash + 1);
    return base == "lavac_device.lav" || base == "lavac.lav";
}

// The editor needs its fixed 33 KiB data area while reusing the 320x240
// screen buffers. Its VM run uses the large batch in the main loop: the
// editor is event-driven and returns to getchar after each frame.
bool isEditorProgram(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    const std::string base =
        slash == std::string::npos ? path : path.substr(slash + 1);
    return base == "editor.lav";
}

bool isDictionaryProgram(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    const std::string base =
        slash == std::string::npos ? path : path.substr(slash + 1);
    return base == "dict.lav";
}

// The tutorial reader lays out a whole page per key press (text plus images),
// so it is event-driven like the editor and dictionary: let it run a large
// batch until getchar() parks it instead of the interactive 64 steps/ms.
bool isTutorialProgram(const std::string& path) {
    const size_t slash = path.find_last_of('/');
    const std::string base =
        slash == std::string::npos ? path : path.substr(slash + 1);
    return base == "tutorial.lav";
}

// Optional /lava/paged.cfg: "<name|*> <bytes> [page]" per line. It lets a
// card-side app request the VM's paged data area without a serial command.
bool pagedProfileFor(const std::string& path, size_t& bytes, size_t& page) {
    if (!SD.exists("/lava/paged.cfg")) return false;
    fs::File file = SD.open("/lava/paged.cfg", FILE_READ);
    if (!file) return false;
    char buffer[512] = {};
    const size_t got = file.read(reinterpret_cast<uint8_t*>(buffer),
                                 sizeof(buffer) - 1);
    file.close();
    if (got == 0) return false;
    buffer[got] = 0;
    const size_t slash = path.find_last_of('/');
    const std::string base =
        slash == std::string::npos ? path : path.substr(slash + 1);
    const char* cursor = buffer;
    while (*cursor != 0) {
        const char* end = std::strchr(cursor, '\n');
        if (end == nullptr) end = cursor + std::strlen(cursor);
        char name[64] = {};
        unsigned long want = 0;
        unsigned long page_size = 4096;
        const std::string line(cursor, static_cast<size_t>(end - cursor));
        if (std::sscanf(line.c_str(), "%63s %lu %lu", name, &want,
                        &page_size) >= 2 &&
            (base == name || std::strcmp(name, "*") == 0) && want >= 8192 &&
            want <= (4UL << 20) && page_size >= 1024 && page_size <= 16384 &&
            (page_size & (page_size - 1)) == 0) {
            bytes = static_cast<size_t>(want);
            page = static_cast<size_t>(page_size);
            return true;
        }
        cursor = end;
        if (*cursor == '\n') ++cursor;
    }
    return false;
}

// Unload the running program before its successor is selected, then hand the
// image to the VM without a second heap copy (SD files are moved; the
// embedded compiler is borrowed from flash).
bool launchProgram(const std::string& path, bool is_menu,
                   const std::string& args = std::string()) {
    vm.unload();
    // Vm::load() clears the visible buffer and installs the new palette.
    // Hold that blank buffer back until the program draws its first frame;
    // otherwise the launcher's card scan shows a white zeroed screen.
    hal.holdFirstFrame();
    const bool tool = isHeadlessTool(path);
    const bool editor = isEditorProgram(path);
    const bool dictionary = isDictionaryProgram(path);
    const bool tutorial = isTutorialProgram(path);
    // The launcher has a large UI library, tag parser and pinyin input.
    // At the interactive 64-steps/ms pace its first frame took seconds; it
    // is event-driven like the editor, so let it run a large batch until
    // getchar() parks it.
    fast_program = tool || editor || dictionary || tutorial || is_menu;
    current_program_path = path;
    vm.setHeadlessLoad(tool);
    vm.setLavacLoad(tool);
    vm.setEditorLoad(editor);
    vm.setDictionaryLoad(dictionary);
    // The editor and the on-device compiler may Exec() another program; the
    // shell checkpoints their VM state instead of nesting a second VM.
    vm.setHostExec(tool || editor);
    if (tool) {
        // Free the previous program's 320x240 framebuffer and scaling
        // buffers: the compiler is headless, and its fixed 112 KB data area
        // must fit in the largest remaining block.
        hal.setHeadless(true);
    }
    rebuildKeyboardReader();
    current_is_menu = is_menu;
    current_is_editor = editor;
    end_handled = false;
    waiting_for_menu = false;
    menu_due_ms = 0;
    presented_while_waiting = false;
    last_held_keys.clear();
    std::fill(key_state.begin(), key_state.end(), 0);
    // The key that ended the previous program (usually Enter) may still be
    // held; do not deliver it to the program that is starting now. The
    // timeout keeps a stuck/ghost key from blocking the new program forever.
    keys_need_release = true;
    keys_need_release_since = millis();

    const size_t lavac_size =
        static_cast<size_t>(lavac_lav_end - lavac_lav_start);
    const size_t editor_size =
        static_cast<size_t>(editor_lav_end - editor_lav_start);
    const size_t menu_size =
        static_cast<size_t>(menu_lav_end - menu_lav_start);
    const bool embedded_tool = tool && lavac_size > 0;
    const bool embedded_editor = editor && editor_size > 0;
    const bool embedded_menu = is_menu && menu_size > 0;
    const bool embedded = embedded_tool || embedded_editor || embedded_menu;
    if (tool && !embedded_tool) {
        Serial.println("EMBED lavac unavailable, using SD copy");
    }
    if (editor && !embedded_editor) {
        Serial.println("EMBED editor unavailable, using SD copy");
    }
    if (is_menu && !embedded_menu) {
        Serial.println("EMBED menu unavailable, using SD copy");
    }
    std::vector<uint8_t> program;
    std::string read_error;
    // The image is read into one contiguous heap block. The previous
    // program's 320x240 framebuffers (up to two 76,800-byte buffers) are
    // still allocated here, so the largest free block can be too small even
    // when the total heap would suffice (e.g. 45,044 B free with 50,423 B
    // images). Release the framebuffers and scaling state first; loadImage()
    // allocates the new program's window after the read. RUNH has always
    // used this order for headless tools.
    bool reclaimed_screens = false;
    if (!embedded && !tool) {
        fs::File probe = SD.open(path.c_str(), FILE_READ);
        if (probe) {
            const size_t image_size = probe.size();
            probe.close();
            const size_t largest = static_cast<size_t>(ESP.getMaxAllocHeap());
            if (largest != 0 && image_size > largest) {
                Serial.printf("RECLAIM screens %s size=%u largest=%u\n",
                              path.c_str(),
                              static_cast<unsigned>(image_size),
                              static_cast<unsigned>(largest));
                hal.setHeadless(true);
                reclaimed_screens = true;
            }
        }
    }
    if (!embedded && !readSdFile(path.c_str(), program, read_error)) {
        if (reclaimed_screens) {
            // Restore a window so the status banner is visible; the launcher
            // retry allocates its own screen afterwards.
            hal.setHeadless(false);
            hal.setScreenSize(320, 240);
        }
        // readSdFile already prints the size/largest detail for an oversized
        // image; do not duplicate that line. Other failures have no detail.
        if (read_error != "image too large") {
            Serial.printf("LAUNCH ERR %s %s\n", read_error.c_str(),
                          path.c_str());
        }
        hal.showStatus(read_error == "image too large" ? "LAV Too Big"
                                                       : "Missing LAV",
                       path.c_str());
        end_handled = true;
        return false;
    }
    if (reclaimed_screens) {
        // setHeadless(true) cleared the hold; keep the blank buffer off the
        // panel until the new program draws its first frame.
        hal.holdFirstFrame();
    }
    const uint8_t* image = embedded_menu ? menu_lav_start
                           : embedded_editor ? editor_lav_start
                                             : lavac_lav_start;
    const size_t image_size = embedded_menu ? menu_size
                              : embedded_editor ? editor_size : lavac_size;
    const size_t bytes = embedded ? image_size : program.size();
    if (paged_data_request == 0) {
        pagedProfileFor(path, paged_data_request, paged_data_page);
    }
    if (paged_data_request != 0) {
        vm.setPagedData(paged_data_request, paged_data_page);
        paged_data_request = 0;
    }
    vm.setMenuLoad(is_menu);
    const bool loaded = embedded ? vm.loadView(image, image_size)
                                 : vm.load(std::move(program));
    if (!loaded) {
        vm.setMenuLoad(false);
        vm.setLavacLoad(false);
        vm.setEditorLoad(false);
        vm.setDictionaryLoad(false);
        vm.setDeferredScreen(false);
        if (tool) {
            vm.setHeadlessLoad(false);
            hal.setHeadless(false);
        }
        if (reclaimed_screens) {
            hal.setHeadless(false);
            hal.setScreenSize(320, 240);
        }
        Serial.printf("LAUNCH ERR %s: %s\n", path.c_str(), vm.error().c_str());
        hal.showStatus("Load Error", vm.error().c_str());
        end_handled = true;
        return false;
    }
    vm.setMenuLoad(false);
    vm.setLavacLoad(false);
    vm.setEditorLoad(false);
    vm.setDictionaryLoad(false);
    vm.setDeferredScreen(false);
    // LavaXVM CMDLINE: "<program path> <arguments>", as a nested Exec() builds
    // it. The on-device compiler uses this for the source/output paths and
    // the run-after-compile flag.
    vm.setCommandLine(args.empty() ? std::string() : path + " " + args);
    // LavaXVM lavReset() starts a program in its file manager's directory.
    // Games can then open data files placed next to their .lav with relative
    // names; Shenzhou's absolute /LavaData paths are unaffected.
    const size_t slash = path.find_last_of('/');
    vm.setWorkingDirectory(slash == std::string::npos
                               ? "/"
                               : path.substr(0, slash == 0 ? 1 : slash));
    if (embedded_editor) {
        Serial.printf("EMBED editor %u\n", static_cast<unsigned>(editor_size));
    } else if (embedded_tool) {
        Serial.printf("EMBED lavac %u\n", static_cast<unsigned>(lavac_size));
    } else if (embedded_menu) {
        Serial.printf("EMBED menu %u\n", static_cast<unsigned>(menu_size));
    }
    Serial.printf("RUN OK %s %u ram=%u data=%u paged=%d\n", path.c_str(),
                  static_cast<unsigned>(bytes), static_cast<unsigned>(vm.ramBits()),
                  static_cast<unsigned>(vm.dataSize()),
                  vm.pagedData() ? 1 : 0);
    return true;
}

// A program called Exec(): checkpoint its complete VM state to the card, free
// its RAM, and run the requested program. The frame is restored when the
// child exits (handleProgramEnd), so Exec() returns in the original program.
void restoreSuspended(int32_t code);

void handleSuspend() {
    const std::string target = vm.hostExecPath();
    const std::string args = vm.hostExecArgs();
    if (target.empty() || suspended_frames.size() >= kMaxSuspendedPrograms) {
        Serial.printf("SUSPEND rejected target=%s depth=%u\n", target.c_str(),
                      static_cast<unsigned>(suspended_frames.size()));
        vm.resumeHostExec(-1);
        end_handled = false;
        return;
    }
    SuspendedFrame frame;
    frame.program = current_program_path;
    frame.is_menu = current_is_menu;
    frame.paged_data = vm.pagedData();
    frame.data_bytes = vm.dataSize();
    frame.data_page = vm.dataPageSize();
    frame.snapshot = snapshotPath(suspended_frames.size());
    SD.mkdir(kSnapshotDir);
    fs::File file = SD.open(frame.snapshot.c_str(), FILE_WRITE);
    const size_t data_size = vm.dataSize();
    bool saved = false;
    if (file) {
        saved = vm.saveState([&](const uint8_t* bytes, size_t count) {
            return file.write(bytes, count) == count;
        });
        file.close();
    }
    if (!saved) {
        Serial.printf("SUSPEND save failed %s\n", frame.snapshot.c_str());
        SD.remove(frame.snapshot.c_str());
        // Keep the parent running in place; Exec() reports failure.
        vm.resumeHostExec(-1);
        end_handled = false;
        return;
    }
    suspended_frames.push_back(frame);
    Serial.printf("SUSPEND %s -> %s data=%u child=%s\n", frame.program.c_str(),
                  frame.snapshot.c_str(), static_cast<unsigned>(data_size),
                  target.c_str());
    // Give the screen back before the child decides whether it needs it; the
    // launcher profile of the child (if any) frees it again.
    hal.setHeadless(false);
    if (!launchProgram(target, false, args)) {
        // The child could not be loaded. Unwind as if it had exited with -1;
        // its load error was already printed and shown.
        Serial.printf("SUSPEND launch failed %s\n", target.c_str());
        restoreSuspended(-1);
    }
}

// Restore the VM checkpoint of the program that called Exec() and return the
// child's exit code from Exec(). Declared before handleProgramEnd, which uses
// it when a child program finishes.
void restoreSuspended(int32_t code) {
    if (suspended_frames.empty()) return;
    SuspendedFrame frame = suspended_frames.back();
    suspended_frames.pop_back();
    const std::string child_error = vm.error();
    if (!child_error.empty()) {
        Serial.printf("CHILD ERR %s: %s\n", current_program_path.c_str(),
                      child_error.c_str());
    }
    const bool headless_parent = isHeadlessTool(frame.program);
    if (!headless_parent) {
        // Free the child VM and allocate the editor's 320x240 framebuffers
        // before loading the 45 KB editor image. Loading the code first
        // fragments the heap so the two 76.8 KB screen buffers no longer
        // fit (observed: second block 75,764 vs 76,800 needed).
        vm.unload();
        hal.setHeadless(false);
        if (!hal.setScreenSize(320, 240)) {
            Serial.printf("RESUME screen failed %s free=%u largest=%u\n",
                          frame.program.c_str(),
                          static_cast<unsigned>(ESP.getFreeHeap()),
                          static_cast<unsigned>(ESP.getMaxAllocHeap()));
            hal.showStatus("Resume Error", "screen buffer allocation");
            vm.requestExit(-1);
            end_handled = false;
            return;
        }
    } else {
        hal.setHeadless(false);
    }
    if (frame.paged_data) {
        paged_data_request = frame.data_bytes;
        paged_data_page = frame.data_page;
    }
    if (!launchProgram(frame.program, frame.is_menu)) {
        Serial.printf("RESUME launch failed %s\n", frame.program.c_str());
        hal.showStatus("Resume Error", frame.program.c_str());
        vm.requestExit(-1);
        end_handled = false;
        return;
    }
    fs::File file = SD.open(frame.snapshot.c_str(), FILE_READ);
    bool restored = false;
    if (file) {
        restored = vm.restoreState([&](uint8_t* bytes, size_t count) {
            return file.read(bytes, count) == static_cast<int>(count);
        });
        file.close();
    }
    SD.remove(frame.snapshot.c_str());
    if (!restored) {
        Serial.printf("RESUME restore failed %s: %s\n", frame.program.c_str(),
                      vm.error().c_str());
        hal.showStatus("Resume Error", vm.error().c_str());
        vm.requestExit(-1);
        end_handled = false;
        return;
    }
    if (!vm.resumeHostExec(code)) {
        Serial.printf("RESUME exec result failed %s: %s\n",
                      frame.program.c_str(), vm.error().c_str());
        hal.showStatus("Resume Error", vm.error().c_str());
        vm.requestExit(-1);
        end_handled = false;
        return;
    }
    Serial.printf("RESUME %s code=%d\n", frame.program.c_str(),
                  static_cast<int>(code));
}

void retryMenuAfterDelay() {
    waiting_for_menu = true;
    menu_due_ms = millis() + 2500;
}

// A user-facing program load failed: leave the error on screen briefly, then
// bring the launcher back. Do not do this for the launcher itself (a missing
// menu would retry forever) or for internal Exec() unwind paths.
void retryMenuAfterLaunchFailure(const std::string& path) {
    if (path != kMenuPath) retryMenuAfterDelay();
}

// Called once when the current program stops. A game returns to the
// launcher; the launcher itself exits only after writing a selection.
void handleProgramEnd() {
    const bool error = vm.status() == lava::VmStatus::kError || !vm.error().empty();
    vm.setHeadlessLoad(false);
    if (error) hal.setHeadless(false);
    if (!suspended_frames.empty()) {
        // A child of Exec() finished (or failed): return to the program that
        // called it, which is waiting in a checkpoint on the card.
        restoreSuspended(error ? -1 : vm.exitCode());
        return;
    }
    if (current_is_menu) {
        std::string next;
        if (!error && takeMenuRequest(next) && next != kMenuPath) {
            if (launchProgram(next, false)) return;
            // The selection failed to load; its error is on screen. Give the
            // user a moment to read it and then show the launcher again.
            retryMenuAfterDelay();
            return;
        }
        // A launcher that exits without a usable selection must not spin.
        if (!error) {
            hal.showStatus("Launcher", "no selection");
        } else {
            hal.showStatus("VM Error", vm.error().c_str());
        }
        return;
    }
    if (error) {
        hal.showStatus("VM Error", vm.error().c_str());
        retryMenuAfterDelay();
        return;
    }
    // Normal game exit: back to the launcher.
    if (!launchProgram(kMenuPath, true)) {
        // launchProgram already put the load error on screen; try again so a
        // transient failure does not leave the device on the status page.
        retryMenuAfterDelay();
    }
}

// Alt (or the Ctrl+Opt+C combo) leaves the running program through the
// normal end path, which returns to the launcher. The launcher itself is
// protected, so there is always a way back to the file list.
void triggerExitHotkey() {
    if (current_is_menu || end_handled) {
        Serial.print("EXIT ignored\n");
        return;
    }
    if (vm.status() != lava::VmStatus::kRunning &&
        vm.status() != lava::VmStatus::kWaitingForKey) {
        Serial.print("EXIT ignored\n");
        return;
    }
    vm.requestExit(0);
    Serial.print("EXIT hotkey\n");
}

void debounceKeys(const std::vector<int32_t>& raw, std::vector<int32_t>& out) {
    const uint32_t now = millis();
    std::array<bool, 128> present{};
    for (const int32_t code : raw) {
        if (code > 0 && code < 128) present[code] = true;
    }
    for (int code = 1; code < 128; ++code) {
        switch (key_state[code]) {
        case 0: // idle
            if (present[code]) {
                key_state[code] = 1;
                key_active_since[code] = now;
                out.push_back(code);
            }
            break;
        case 1: // delivering until the VM consumes the key
            if (!present[code]) {
                key_state[code] = 0;
            } else if (vm.keyState(code) == 2) {
                key_state[code] = 2; // consumed: stop re-pressing while held
                out.push_back(code); // but keep it held so the VM stays consumed
            } else if (now - key_active_since[code] < 500) {
                out.push_back(code);
            } else {
                key_state[code] = 2;
                out.push_back(code);
            }
            break;
        default: // consumed or pulse expired; hold until the physical release
            if (!present[code]) {
                key_state[code] = 0;
            } else {
                if (vm.keyState(code) == 0) {
                    // releasekey() cleared the state (getchar re-arm path)
                    key_state[code] = 1;
                    key_active_since[code] = now;
                }
                out.push_back(code);
            }
            break;
        }
    }
}

void addKeyCode(std::vector<int32_t>& codes, int32_t code) {
    if (code == 0) return;
    if (std::find(codes.begin(), codes.end(), code) == codes.end()) {
        codes.push_back(code);
    }
}

void collectKeyCodes(const Keyboard_Class::KeysState& keys, std::vector<int32_t>& codes) {
    for (const char value : keys.word) {
        // Ctrl+1..5 is the function layer (F1..F5/Help), replacing the old
        // Opt+1..5 chords. The keyboard reports the shifted symbol while Ctrl
        // is held ('!' for Ctrl+1, '@' for Ctrl+2, ...), so accept both.
        if (keys.ctrl) {
            if (value == '1' || value == '!') {
                addKeyCode(codes, 28);
                continue;
            }
            if (value == '2' || value == '@') {
                addKeyCode(codes, 29);
                continue;
            }
            if (value == '3' || value == '#') {
                addKeyCode(codes, 30);
                continue;
            }
            if (value == '4' || value == '$') {
                addKeyCode(codes, 31);
                continue;
            }
            if (value == '5' || value == '%') {
                addKeyCode(codes, 25);
                continue;
            }
            // Ctrl+8/9/0: editor compile / run / compile-and-run. Control
            // codes 1..3 are otherwise unused and are passed through by the
            // editor's printable filter; other programs ignore them.
            if (value == '8' || value == '*') {
                addKeyCode(codes, 1);
                continue;
            }
            if (value == '9' || value == '(') {
                addKeyCode(codes, 2);
                continue;
            }
            if (value == '0' || value == ')') {
                addKeyCode(codes, 3);
                continue;
            }
            // Ctrl+6: cycle the editor content font.
            if (value == '6' || value == '^') {
                addKeyCode(codes, 4);
                continue;
            }
        }
        // Ctrl+S: save the active editor tab.
        if (keys.ctrl && (value == 's' || value == 'S')) {
            addKeyCode(codes, 7);
            continue;
        }
        // Ctrl+T: quit the tutorial reader to the launcher. Control code 8
        // is unused by any other chord; the reader saves its position first.
        if (keys.ctrl && (value == 't' || value == 'T')) {
            addKeyCode(codes, 8);
            continue;
        }
        // Ctrl+Z / Ctrl+Opt+Z: editor undo / redo. Alt is physically next to
        // Opt on the bottom row; accept it too so a stray Alt press does not
        // turn the chord into ESC before the editor sees the redo code.
        if (keys.ctrl && (value == 'z' || value == 'Z')) {
            addKeyCode(codes, (keys.opt || keys.alt) ? 6 : 5);
            continue;
        }
        // Opt+; / Opt+. are PageUp/PageDown on the extended layer.
        if (keys.opt && value == ';') {
            addKeyCode(codes, 19);
            continue;
        }
        if (keys.opt && value == '.') {
            addKeyCode(codes, 14);
            continue;
        }
        // The four arrow-labelled keys also act as arrows without Fn.
        switch (value) {
        case ';': addKeyCode(codes, 20); break; // up
        case ',': addKeyCode(codes, 23); break; // left
        case '.': addKeyCode(codes, 21); break; // down
        case '/': addKeyCode(codes, 22); break; // right
        default:
            // keyCodeForChar() normalizes letters to lowercase. The editor
            // must keep the keyboard's shifted uppercase instead; other
            // programs keep the old lowercase behavior.
            if (current_is_editor) {
                addKeyCode(codes, lava::keyCodeForEditorChar(value, keys.shift));
            } else {
                addKeyCode(codes, lava::keyCodeForChar(value));
            }
            break;
        }
    }
    if (keys.enter) addKeyCode(codes, 13);
    // The WQX delete/backspace key is F2 (0x1d); the LavaX compiler's editor
    // and text inputs handle F2 and ignore the PC Backspace/Delete codes.
    // Send it for both the Backspace key and Fn+Backspace (the key labelled
    // del), so deleting works in the compiler without a chord.
    if (keys.backspace) addKeyCode(codes, 29);
    // Shift is the WQX SHIFT key (26). The LavaX compiler uses it to cycle
    // the filename prompt between han/num/eng; without it the prompt stays
    // in Chinese mode and produces a GBK filename the SD layer cannot
    // create. Send it only when Shift is pressed alone: Shift+key is a
    // character modifier, not the standalone key.
    if (keys.shift && keys.word.empty() && !keys.enter && !keys.backspace &&
        !keys.space && !keys.tab && !keys.del && !keys.up && !keys.down &&
        !keys.left && !keys.right && !keys.f1 && !keys.f2 && !keys.f3 &&
        !keys.f4 && !keys.f5 && !keys.esc && !keys.ctrl && !keys.opt &&
        !keys.alt) {
        addKeyCode(codes, 26);
    }
    // Alt is the WQX 跳出 key: send ESC (27) to every program. Under Ctrl it
    // is part of the Ctrl+Opt/Alt+Z redo chord, so do not also send ESC and
    // mask the redo code.
    if (keys.alt && !keys.ctrl) addKeyCode(codes, 27);
    if (keys.esc) addKeyCode(codes, 27);
    if (keys.space) addKeyCode(codes, 32);
    if (keys.tab) addKeyCode(codes, 9);
    // The four arrow-labelled keys are arrows when pressed alone. With Fn
    // they type the punctuation printed on the key caps, which the compiler
    // editor needs for C source (;, comma, period, slash).
    if (keys.fn && keys.up) {
        addKeyCode(codes, 59); // Fn+; = ';'
    } else if (keys.up) {
        addKeyCode(codes, 20);
    }
    if (keys.fn && keys.down) {
        addKeyCode(codes, 46); // Fn+. = '.'
    } else if (keys.down) {
        addKeyCode(codes, 21);
    }
    if (keys.fn && keys.right) {
        addKeyCode(codes, 47); // Fn+/ = '/'
    } else if (keys.right) {
        addKeyCode(codes, 22);
    }
    if (keys.fn && keys.left) {
        addKeyCode(codes, 44); // Fn+, = ','
    } else if (keys.left) {
        addKeyCode(codes, 23);
    }
    // Fn+Backspace (the key labelled del) is F2 like Backspace above.
    if (keys.del) addKeyCode(codes, 29);
    // Fn+1..5 no longer map to F1..F5: the function layer is Ctrl+1..5 above,
    // so Fn+number does not race with the number row.
}

// Backlight brightness -----------------------------------------------------
uint8_t loadBrightness() {
    Preferences prefs;
    if (!prefs.begin("lava", true)) return kBrightnessDefault;
    const uint8_t value = prefs.getUChar("bright", kBrightnessDefault);
    prefs.end();
    return value;
}

void applyBrightness(uint8_t value, bool persist) {
    if (value < kBrightnessMin) value = kBrightnessMin;
    if (value > kBrightnessMax) value = kBrightnessMax;
    brightness_level = value;
#ifndef LAVA_CAPTFT
    // The internal panel's backlight is on GPIO38. The TERM512 external panel
    // wires its BLK pin to the 3.3 V rail, so it has no software brightness.
    M5.Display.setBrightness(value);
#endif
    if (persist) {
        Preferences prefs;
        if (prefs.begin("lava", false)) {
            prefs.putUChar("bright", value);
            prefs.end();
        }
    }
    // The launcher reads /sys/brightness on every redraw. Wake it from
    // getchar() with a harmless key so the footer percentage follows
    // Fn+-/Fn+= immediately; 0 matches none of the launcher's actions.
    if (current_is_menu && vm.status() == lava::VmStatus::kWaitingForKey) {
        vm.injectKey(0);
    }
    Serial.printf("BRIGHT %u\n", static_cast<unsigned>(value));
}

void adjustBrightness(int delta) {
    int value = static_cast<int>(brightness_level) +
                delta * static_cast<int>(kBrightnessStep);
    if (value < kBrightnessMin) value = kBrightnessMin;
    if (value > kBrightnessMax) value = kBrightnessMax;
    applyBrightness(static_cast<uint8_t>(value), true);
}

// Fn+- / Fn+= adjust the backlight; the fn layer reports F11/F12, which are
// not sent to the VM. One step per press (the flag stays set while held).
void pollBrightnessKeys(const Keyboard_Class::KeysState& keys) {
    static bool f11_down = false;
    static bool f12_down = false;
    if (keys.f11 && !f11_down) adjustBrightness(-1);
    if (keys.f12 && !f12_down) adjustBrightness(+1);
    f11_down = keys.f11;
    f12_down = keys.f12;
}

// Light sleep controlled by the GO button. The VM is paused between steps
// (or inside a HAL delay), so RAM, the file backend and the current program
// all survive; only the panel and CPU power down. GPIO light-sleep wake is
// used instead of deep sleep: GO is GPIO0, a boot strapping pin, and holding
// it through a deep-sleep wake can select the ROM download mode.
void panelSleep() {
#ifdef LAVA_CAPTFT
    // The internal panel is already off; blank the external ILI9341.
    captft::sleep();
#else
    M5.Display.sleep();
#endif
}

void panelWake() {
#ifdef LAVA_CAPTFT
    captft::wakeup();
#else
    M5.Display.wakeup();
#endif
}

void enterLightSleep(uint32_t timer_ms = 0) {
    Serial.print("SLEEP\n");
    panelSleep();
    pinMode(kGoPin, INPUT_PULLUP);

    // The press that triggered sleep is normally still held. Releasing it
    // before arming the low-level wake source avoids an immediate wake.
    uint32_t start = millis();
    while (digitalRead(kGoPin) == LOW && millis() - start < 3000) {
        delay(10);
    }
    if (digitalRead(kGoPin) == LOW) {
        Serial.print("SLEEP canceled: GO is stuck low\n");
        panelWake();
        hal.repaint();
        return;
    }

    const bool go_armed =
        gpio_wakeup_enable(kGoPin, GPIO_INTR_LOW_LEVEL) == ESP_OK &&
        esp_sleep_enable_gpio_wakeup() == ESP_OK;
    if (!go_armed && timer_ms == 0) {
        Serial.print("SLEEP canceled: GO wake unavailable\n");
        panelWake();
        hal.repaint();
        return;
    }
    if (timer_ms != 0) {
        esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(timer_ms) * 1000ULL);
    }
    esp_light_sleep_start();
    // The debug timer is one-shot for this sleep; do not let a stale timer
    // from a GO-woken test wake the next sleep early.
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
    gpio_wakeup_disable(kGoPin);

    // Waking normally happens while GO is still held; swallow that press.
    start = millis();
    while (digitalRead(kGoPin) == LOW && millis() - start < 3000) {
        delay(10);
    }
    // Keys pressed during sleep were not delivered. Drain the controller
    // FIFO and ignore anything still held until it is released.
    for (int i = 0; i < 10; ++i) {
        M5Cardputer.Keyboard.updateKeyList();
    }
    M5Cardputer.Keyboard.updateKeysState();
    last_held_keys.clear();
    std::fill(key_state.begin(), key_state.end(), 0);
    keys_need_release = true;
    keys_need_release_since = millis();

    panelWake();
    hal.repaint();
    Serial.printf("WAKE cause=%d\n",
                  static_cast<int>(esp_sleep_get_wakeup_cause()));
}

// Poll the GO button directly (M5.update() is not called from HAL delays).
// A short debounce avoids a spurious edge; the blocking sleep function waits
// for the release, so a single press enters sleep only once.
void pollGoButton() {
    static bool raw_down = false;
    static bool triggered = false;
    static uint32_t down_since = 0;
    const bool down = digitalRead(kGoPin) == LOW;
    if (!down) {
        raw_down = false;
        triggered = false;
        return;
    }
    const uint32_t now = millis();
    if (!raw_down) {
        raw_down = true;
        down_since = now;
        return;
    }
    if (!triggered && now - down_since >= 30) {
        triggered = true;
        enterLightSleep();
    }
}

// Read the keyboard, debounce it and publish the held set to the VM. Called
// from the main loop and, while the game sleeps in a delay syscall, from the
// HAL's delayMs() so dialogs see a key release that happens during their
// 500 ms pre-poll delay.
void pollKeys() {
    pollGoButton();
    // The ADV keyboard is a TCA8418: its driver moves one queued event from
    // the controller FIFO to the key list per updateKeyList() call, and
    // updateKeysState() rebuilds the pressed-key view. M5Cardputer.update()
    // (which does both) only runs between VM step bursts, so without draining
    // here a press and release that happen while the VM sleeps in delay()
    // stay queued until it wakes. The game then observes the key as held for
    // the rest of the sleep and repeats a level-triggered CheckKey().
    M5Cardputer.Keyboard.updateKeyList();
    M5Cardputer.Keyboard.updateKeysState();
    const auto& keys = M5Cardputer.Keyboard.keysState();
    pollBrightnessKeys(keys);
    const bool c_pressed =
        std::find(keys.word.begin(), keys.word.end(), 'c') != keys.word.end() ||
        std::find(keys.word.begin(), keys.word.end(), 'C') != keys.word.end();
    if (keys.ctrl != last_raw_ctrl || keys.opt != last_raw_opt ||
        keys.alt != last_raw_alt) {
        Serial.printf("MOD ctrl=%d opt=%d alt=%d\n", keys.ctrl ? 1 : 0,
                      keys.opt ? 1 : 0, keys.alt ? 1 : 0);
        last_raw_ctrl = keys.ctrl;
        last_raw_opt = keys.opt;
        last_raw_alt = keys.alt;
    }
    // Ctrl+Opt+C is the platform-level forced exit.
    const bool exit_combo = keys.ctrl && keys.opt && c_pressed;
    if (exit_combo) {
        if (!exit_combo_latched) {
            exit_combo_latched = true;
            triggerExitHotkey();
        }
    } else {
        exit_combo_latched = false;
    }
    std::vector<int32_t> raw_keys;
    collectKeyCodes(keys, raw_keys);
    if (!debug_keys.empty() && millis() < debug_key_until) {
        for (const int32_t code : debug_keys) addKeyCode(raw_keys, code);
    }
    std::sort(raw_keys.begin(), raw_keys.end());
    std::vector<int32_t> held_keys;
    if (keys_need_release) {
        // A program switch happened while a key was down: ignore the entire
        // keyboard until every key has been released once (or briefly, so a
        // stale key cannot lock the new program out permanently).
        if (raw_keys.empty() || millis() - keys_need_release_since > 750) {
            keys_need_release = false;
        }
    } else {
        debounceKeys(raw_keys, held_keys);
    }
    if (held_keys != last_held_keys) {
        Serial.print("KEYS");
        for (const int32_t key : held_keys) Serial.printf(" %d", key);
        Serial.print('\n');
        last_held_keys = held_keys;
    }
    vm.setHeldKeys(held_keys);
}

void printProfile() {
#ifdef LAVA_PROFILE
    const uint64_t wall = micros() - prof::start_us;
    uint64_t draw_us = 0;
    for (int i = prof::kWriteBlock; i <= prof::kSetPalette; ++i) {
        draw_us += prof::category_us[i];
    }
    const uint64_t file_us = prof::category_us[prof::kFileRead] +
                             prof::category_us[prof::kFileWrite] +
                             prof::category_us[prof::kFileSeek] +
                             prof::category_us[prof::kFileOpen];
    const uint64_t present_us = prof::category_us[prof::kPresent];
    const uint64_t present_inside_us = present_us > prof::flush_us
                                           ? present_us - prof::flush_us
                                           : 0;
    const uint64_t delay_us = prof::category_us[prof::kDelay];
    const uint64_t accounted =
        draw_us + file_us + present_inside_us + delay_us;
    const uint64_t other_us = prof::vm_us > accounted
                                  ? prof::vm_us - accounted
                                  : 0;
    const auto pct = [wall](uint64_t value) {
        return wall == 0 ? 0.0 : 100.0 * static_cast<double>(value) /
                                      static_cast<double>(wall);
    };
    Serial.printf(
        "PROF wall_ms=%.1f loop_ms=%.1f steps=%u vm_ms=%.1f vm_pct=%.1f "
        "flush_ms=%.1f draw_ms=%.1f file_ms=%.1f delay_ms=%.1f "
        "present_ms=%.1f present_calls=%u present_max_us=%u other_ms=%.1f "
        "step_us=%.2f\n",
        wall / 1000.0, prof::loop_us / 1000.0,
        static_cast<unsigned>(prof::steps), prof::vm_us / 1000.0,
        pct(prof::vm_us), prof::flush_us / 1000.0, draw_us / 1000.0,
        file_us / 1000.0, delay_us / 1000.0, present_us / 1000.0,
        static_cast<unsigned>(prof::category_calls[prof::kPresent]),
        static_cast<unsigned>(prof::category_max_us[prof::kPresent]),
        other_us / 1000.0,
        prof::steps == 0 ? 0.0 : static_cast<double>(other_us) /
                                  static_cast<double>(prof::steps));
    for (int i = 0; i < prof::kCount; ++i) {
        if (prof::category_calls[i] == 0) continue;
        Serial.printf("DRAW %s calls=%u us=%llu max_us=%u\n",
                      prof::kCategoryNames[i],
                      static_cast<unsigned>(prof::category_calls[i]),
                      static_cast<unsigned long long>(prof::category_us[i]),
                      static_cast<unsigned>(prof::category_max_us[i]));
    }
    const std::array<uint32_t, 256>& ops = vm.opcodeCounts();
    std::array<int, 16> top{};
    std::array<uint32_t, 16> top_count{};
    for (int op = 0; op < 256; ++op) {
        const uint32_t count = ops[op];
        for (int slot = 0; slot < 16; ++slot) {
            if (count <= top_count[slot]) continue;
            for (int move = 15; move > slot; --move) {
                top_count[move] = top_count[move - 1];
                top[move] = top[move - 1];
            }
            top_count[slot] = count;
            top[slot] = op;
            break;
        }
    }
    for (int i = 0; i < 16 && top_count[i] != 0; ++i) {
        Serial.printf("OP %02X %u\n", static_cast<unsigned>(top[i]),
                      static_cast<unsigned>(top_count[i]));
    }
    const std::array<uint32_t, 1024>& buckets = vm.eipBucketCounts();
    std::array<int, 8> top_bucket{};
    std::array<uint32_t, 8> top_bucket_count{};
    for (int bucket = 0; bucket < 1024; ++bucket) {
        const uint32_t count = buckets[bucket];
        for (int slot = 0; slot < 8; ++slot) {
            if (count <= top_bucket_count[slot]) continue;
            for (int move = 7; move > slot; --move) {
                top_bucket_count[move] = top_bucket_count[move - 1];
                top_bucket[move] = top_bucket[move - 1];
            }
            top_bucket_count[slot] = count;
            top_bucket[slot] = bucket;
            break;
        }
    }
    for (int i = 0; i < 8 && top_bucket_count[i] != 0; ++i) {
        Serial.printf("EIPB %04X %u\n",
                      static_cast<unsigned>(top_bucket[i] << 8),
                      static_cast<unsigned>(top_bucket_count[i]));
    }
#endif
}

void pollDebugCommands() {
    for (int budget = 0; budget < 32 && Serial.available() > 0; ++budget) {
        const char value = static_cast<char>(Serial.read());
        if (value == '\r') continue;
        if (value == '\n') {
            if (debug_discard_overflow) {
                debug_discard_overflow = false;
            } else if (debug_command_length > 0) {
                debug_command[debug_command_length] = '\0';
                if (std::strcmp(debug_command, "FRAME") == 0) {
                    hal.dumpFrame(Serial);
                } else if (std::strcmp(debug_command, "WFRAME") == 0) {
                    hal.dumpWorkFrame(Serial);
                } else if (std::strcmp(debug_command, "CFRAME") == 0) {
                    hal.dumpColorFrame(Serial);
                } else if (std::strcmp(debug_command, "PFRAME") == 0) {
                    hal.dumpPanelFrame(Serial);
                } else if (std::strcmp(debug_command, "SPLASH") == 0) {
                    hal.showBootSplash();
                    Serial.print("SPLASH\n");
                } else if (std::strcmp(debug_command, "EIP") == 0) {
                    const uint8_t* d = vm.dataMemory();
                    const size_t data_size = vm.dataSize();
                    const uint32_t ebp = vm.framePointer();
                    uint32_t ret = 0;
                    // No program loaded (or a tiny 16-bit image) leaves data_
                    // empty; the old code dereferenced d[ebp] and crashed with
                    // LoadProhibited/EXCVADDR=1 after a reset or bad launch.
                    if (d != nullptr &&
                        static_cast<size_t>(ebp) + 2 < data_size) {
                        ret = static_cast<uint32_t>(d[ebp]) |
                              (static_cast<uint32_t>(d[ebp + 1]) << 8) |
                              (static_cast<uint32_t>(d[ebp + 2]) << 16);
                    }
                    Serial.printf("EIP %u EBP %u STATUS %d DATA %u RET %u\n",
                                  vm.eip(), vm.framePointer(),
                                  static_cast<int>(vm.status()),
                                  static_cast<unsigned>(data_size), ret);
                } else if (std::strcmp(debug_command, "VAR") == 0) {
                    const uint8_t* d = vm.dataMemory();
                    const size_t data_size = vm.dataSize();
                    if (d == nullptr || data_size <= 0x5c2b) {
                        Serial.print("VAR no data\n");
                    } else {
                        auto byte_at = [d](size_t address) { return static_cast<int>(d[address]); };
                        auto word_at = [d](size_t address) {
                            return static_cast<int>(d[address] | (d[address + 1] << 8));
                        };
                        Serial.printf(
                            "VAR key=%d ev=%d pos=%d,%d cam=%d,%d map=%d/%d scroll=%d,%d "
                            "saved=%d,%d faceflag=%d "
                            "ks13=%d ks20=%d ks22=%d ks97=%d kr13=%d kr20=%d "
                            "ck=%d/%d name=%c%c%c%c%c%c\n",
                            word_at(0x2000), byte_at(0x4802), byte_at(0x4930), byte_at(0x4931),
                            byte_at(0x4932), byte_at(0x4933), byte_at(0x493a), byte_at(0x4939),
                            byte_at(0x4934), byte_at(0x4935), byte_at(0x4936), byte_at(0x4937),
                            byte_at(0x5c2a),
                            static_cast<int>(vm.keyState(13)), static_cast<int>(vm.keyState(20)),
                            static_cast<int>(vm.keyState(22)), static_cast<int>(vm.keyState(97)),
                            static_cast<int>(vm.keyReported(13)),
                            static_cast<int>(vm.keyReported(20)),
                            static_cast<int>(vm.lastCheckkeyArg()),
                            static_cast<int>(vm.lastCheckkeyResult()),
                            d[0x4883], d[0x4884], d[0x4885], d[0x4886], d[0x4887], d[0x4888]);
                    }
                } else if (std::strcmp(debug_command, "TLOG") == 0) {
                    text_trace = !text_trace;
                    hal.setTextTrace(text_trace);
                    Serial.printf("TLOG %d\n", text_trace ? 1 : 0);
                } else if (std::strcmp(debug_command, "PSTAT") == 0) {
                    Serial.printf(
                        "PSTAT count=%u calls=%u last_us=%u present_us=%u "
                        "render_us=%u push_us=%u rows=%u\n",
                        static_cast<unsigned>(hal.presentCount()),
                        static_cast<unsigned>(hal.presentStatCount()),
                        static_cast<unsigned>(hal.presentUsLast()),
                        static_cast<unsigned>(hal.presentUsTotal()),
                        static_cast<unsigned>(hal.renderUsTotal()),
                        static_cast<unsigned>(hal.pushUsTotal()),
                        static_cast<unsigned>(hal.presentRowsTotal()));
                } else if (std::strncmp(debug_command, "PBENCH", 6) == 0) {
                    int bench_count = 20;
                    std::sscanf(debug_command + 6, "%d", &bench_count);
                    if (bench_count < 1) bench_count = 1;
                    if (bench_count > 200) bench_count = 200;
                    hal.resetPresentStats();
                    const uint32_t bench_start = micros();
                    for (int i = 0; i < bench_count; ++i) {
                        hal.forceFullPresent();
                        hal.presentNow();
                    }
                    const uint32_t bench_total = micros() - bench_start;
                    const uint32_t bench_calls =
                        hal.presentStatCount() == 0 ? 1 : hal.presentStatCount();
                    Serial.printf(
                        "PBENCH n=%d total_us=%u avg_us=%u present_avg_us=%u "
                        "render_avg_us=%u push_avg_us=%u rows_avg=%u\n",
                        bench_count, static_cast<unsigned>(bench_total),
                        static_cast<unsigned>(bench_total / bench_count),
                        static_cast<unsigned>(hal.presentUsTotal() / bench_calls),
                        static_cast<unsigned>(hal.renderUsTotal() / bench_calls),
                        static_cast<unsigned>(hal.pushUsTotal() / bench_calls),
                        static_cast<unsigned>(hal.presentRowsTotal() / bench_calls));
#ifdef LAVA_CAPTFT
                } else if (std::strncmp(debug_command, "SPICLK", 6) == 0) {
                    int mhz = 0;
                    if (std::sscanf(debug_command + 6, "%d", &mhz) == 1 &&
                        mhz >= 5 && mhz <= 80) {
                        captft::display().setWriteHz(
                            static_cast<uint32_t>(mhz) * 1000000u);
                    }
                    Serial.printf("SPICLK %u\n",
                                  static_cast<unsigned>(captft::display().writeHz()));
                } else if (std::strncmp(debug_command, "PUSHROW", 7) == 0) {
                    int enabled = 0;
                    if (std::sscanf(debug_command + 7, "%d", &enabled) == 1) {
                        hal.setStreamRegions(enabled != 0);
                    }
                    Serial.printf("PUSHROW stream=%d\n",
                                  hal.streamRegions() ? 1 : 0);
                } else if (std::strncmp(debug_command, "SPLITCLK", 8) == 0) {
                    int enabled = 0;
                    if (std::sscanf(debug_command + 8, "%d", &enabled) == 1) {
                        captft::display().setSplitClock(enabled != 0);
                    }
                    Serial.printf("SPLITCLK %d\n",
                                  captft::display().splitClock() ? 1 : 0);
                } else if (std::strncmp(debug_command, "SCALEPCT", 8) == 0) {
                    int percent = 0;
                    if (std::sscanf(debug_command + 8, "%d", &percent) == 1) {
                        hal.setScalePercent(percent);
                    }
                    Serial.printf("SCALEPCT %d\n",
                                  static_cast<int>(hal.scalePercent()));
#endif
                } else if (std::strncmp(debug_command, "FASTRENDER", 10) == 0) {
                    int enabled = 0;
                    if (std::sscanf(debug_command + 10, "%d", &enabled) == 1) {
                        hal.setScaleFast(enabled != 0);
                    }
                    Serial.printf("FASTRENDER %d\n", hal.scaleFast() ? 1 : 0);
                } else if (std::strcmp(debug_command, "SCALECHK") == 0) {
                    hal.checkScalePaths(Serial);
#ifdef LAVA_PROFILE
                } else if (std::strcmp(debug_command, "PROF RESET") == 0) {
                    prof::reset();
                    vm.resetProfile();
                    Serial.print("PROF RESET\n");
                } else if (std::strcmp(debug_command, "PROF") == 0) {
                    printProfile();
#endif
                } else if (std::strncmp(debug_command, "PAGEDATA", 8) == 0) {
                    if (debug_command[8] == ' ') {
                        unsigned long bytes = 0;
                        unsigned long page = 4096;
                        const int n = std::sscanf(debug_command + 9, "%lu %lu",
                                                  &bytes, &page);
                        if (n >= 1 && bytes >= 8192 && bytes <= (4UL << 20) &&
                            page >= 1024 && page <= 16384 &&
                            (page & (page - 1)) == 0) {
                            paged_data_request = static_cast<size_t>(bytes);
                            paged_data_page = static_cast<size_t>(page);
                        } else {
                            Serial.print("ERR pagedata args\n");
                        }
                    }
                    Serial.printf("PAGEDATA request=%u page=%u\n",
                                  static_cast<unsigned>(paged_data_request),
                                  static_cast<unsigned>(paged_data_page));
                } else if (std::strcmp(debug_command, "PDSTAT") == 0) {
                    Serial.printf(
                        "PDSTAT paged=%d bytes=%u page=%u frames=%u auto=%d\n",
                        vm.pagedData() ? 1 : 0,
                        static_cast<unsigned>(vm.dataSize()),
                        static_cast<unsigned>(vm.dataPageSize()),
                        static_cast<unsigned>(vm.dataFrameCount()),
                        vm.autoPaged() ? 1 : 0);
                } else if (std::strcmp(debug_command, "MEMINFO") == 0) {
                    multi_heap_info_t info = {};
                    heap_caps_get_info(&info, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
                    Serial.printf(
                        "MEM cpu=%u heap=%u total=%u max=%u min=%u caps_free=%u "
                        "caps_largest=%u caps_total=%u psram=%u psramfree=%u "
                        "flash=%u sketch=%u free=%u\n",
                        static_cast<unsigned>(ESP.getCpuFreqMHz()),
                        static_cast<unsigned>(ESP.getFreeHeap()),
                        static_cast<unsigned>(ESP.getHeapSize()),
                        static_cast<unsigned>(ESP.getMaxAllocHeap()),
                        static_cast<unsigned>(ESP.getMinFreeHeap()),
                        static_cast<unsigned>(info.total_free_bytes),
                        static_cast<unsigned>(info.largest_free_block),
                        static_cast<unsigned>(heap_caps_get_total_size(
                            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                        static_cast<unsigned>(ESP.getPsramSize()),
                        static_cast<unsigned>(ESP.getFreePsram()),
                        static_cast<unsigned>(ESP.getFlashChipSize()),
                        static_cast<unsigned>(ESP.getSketchSize()),
                        static_cast<unsigned>(ESP.getFreeSketchSpace()));
                } else if (std::strcmp(debug_command, "REMOUNT") == 0) {
                    SD.end();
                    const bool ok = mountSdCard();
                    Serial.printf("REMOUNT %d\n", ok ? 1 : 0);
                } else if (std::strncmp(debug_command, "MKDIR ", 6) == 0) {
                    const bool ok = SD.mkdir(debug_command + 6);
                    Serial.printf("MKDIR %s %d\n", debug_command + 6, ok ? 1 : 0);
                } else if (std::strncmp(debug_command, "DIR ", 4) == 0) {
                    fs::File dir = SD.open(debug_command + 4);
                    if (!dir || !dir.isDirectory()) {
                        Serial.println("DIR ERR");
                    } else {
                        fs::File entry = dir.openNextFile();
                        while (entry) {
                            Serial.printf("DIR %s %u\n", entry.name(),
                                          static_cast<unsigned>(entry.size()));
                            entry.close();
                            entry = dir.openNextFile();
                        }
                        dir.close();
                    }
                } else if (std::strcmp(debug_command, "BAT") == 0) {
                    Serial.printf("BAT level=%d voltage=%d charging=%d\n",
                                  static_cast<int>(M5.Power.getBatteryLevel()),
                                  static_cast<int>(M5.Power.getBatteryVoltage()),
                                  M5.Power.isCharging() ? 1 : 0);
                } else if (std::strncmp(debug_command, "MAP ", 4) == 0) {
                    int map_number = std::atoi(debug_command + 4);
                    // GVM1's map loader clamps map numbers to 1..7 (see 0x0393),
                    // so maps above 7 do not exist. Clamp here too and update the
                    // "map already loaded" byte so the game does not reload the
                    // clamped map underneath us.
                    if (map_number < 1) map_number = 1;
                    if (map_number > 7) map_number = 7;
                    const size_t offset =
                        0x100 + static_cast<size_t>(map_number - 1) * 0x1000;
                    std::vector<uint8_t> buffer(0x1000);
                    fs::File file = SD.open(kGameSourcePath, FILE_READ);
                    bool ok = false;
                    if (file && file.size() >= offset + buffer.size()) {
                        file.seek(offset);
                        ok = file.read(buffer.data(), buffer.size()) == buffer.size();
                    }
                    if (file) file.close();
                    if (ok) {
                        for (size_t i = 0; i < buffer.size(); ++i) {
                            vm.pokeData(0x4beb + i, buffer[i]);
                        }
                        vm.pokeData(0x4939, static_cast<uint8_t>(map_number));
                        vm.pokeData(0x493a, static_cast<uint8_t>(map_number));
                        Serial.printf("MAP %d loaded\n", map_number);
                    } else {
                        Serial.print("ERR map range\n");
                    }
                } else if (std::strncmp(debug_command, "LS", 2) == 0 &&
                           (debug_command[2] == '\0' || debug_command[2] == ' ')) {
                    listSdDir(debug_command[2] == ' ' ? debug_command + 3 : "/");
                } else if (std::strncmp(debug_command, "STAT ", 5) == 0) {
                    statSdFile(debug_command + 5);
                } else if (std::strncmp(debug_command, "HEX ", 4) == 0) {
                    char path[48] = {};
                    unsigned offset = 0;
                    unsigned length = 0;
                    if (std::sscanf(debug_command + 4, "%47s %x %u", path, &offset,
                                    &length) >= 2) {
                        hexSdFile(path, offset, length == 0 ? 32 : length);
                    } else {
                        Serial.print("ERR hex args\n");
                    }
                } else if (std::strncmp(debug_command, "UPLOAD ", 7) == 0) {
                    char path[48] = {};
                    unsigned long size = 0;
                    // The receiver streams into a 4 KiB block buffer, so the
                    // size is bounded only to catch typos: the offline
                    // dictionary's LXD files are tens of megabytes.
                    if (std::sscanf(debug_command + 7, "%47s %lu", path, &size) == 2 &&
                        size <= 64UL * 1024 * 1024) {
                        uploadSdFile(path, static_cast<uint32_t>(size));
                    } else {
                        Serial.print("ERR upload args\n");
                    }
                } else if (std::strncmp(debug_command, "RM ", 3) == 0) {
                    const bool removed = SD.remove(debug_command + 3);
                    Serial.printf("RM %s %s\n", removed ? "OK" : "ERR",
                                  debug_command + 3);
                } else if (std::strncmp(debug_command, "RUN ", 4) == 0) {
                    clearSuspendedFrames();
                    if (!launchProgram(
                            debug_command + 4,
                            std::strcmp(debug_command + 4, kMenuPath) == 0)) {
                        retryMenuAfterLaunchFailure(debug_command + 4);
                    }
                } else if (std::strncmp(debug_command, "RUNH ", 5) == 0) {
                    // Debug-only headless launch: free the screen before the
                    // file read so a large tool image can be loaded.
                    clearSuspendedFrames();
                    vm.setHeadlessLoad(true);
                    hal.setHeadless(true);
                    if (!launchProgram(debug_command + 5, false)) {
                        hal.setHeadless(false);
                        retryMenuAfterLaunchFailure(debug_command + 5);
                    }
                    vm.setHeadlessLoad(false);
                } else if (std::strcmp(debug_command, "MENU") == 0) {
                    clearSuspendedFrames();
                    launchProgram(kMenuPath, true);
                } else if (std::strcmp(debug_command, "EXIT") == 0) {
                    triggerExitHotkey();
                } else if (std::strncmp(debug_command, "SLEEP", 5) == 0) {
                    // Debug: sleep now; without a timer GO is the only wake.
                    uint32_t timer_ms = 0;
                    if (debug_command[5] == ' ') {
                        timer_ms = static_cast<uint32_t>(
                            std::strtoul(debug_command + 6, nullptr, 10));
                    }
                    enterLightSleep(timer_ms);
                } else if (std::strncmp(debug_command, "BRIGHT", 6) == 0) {
                    if (debug_command[6] == ' ') {
                        long value = std::strtol(debug_command + 7, nullptr, 10);
                        if (value < kBrightnessMin) value = kBrightnessMin;
                        if (value > kBrightnessMax) value = kBrightnessMax;
                        applyBrightness(static_cast<uint8_t>(value), true);
                    } else {
                        Serial.printf("BRIGHT %u\n",
                                      static_cast<unsigned>(brightness_level));
                    }
                } else if (std::strcmp(debug_command, "KBSTAT") == 0) {
                    const auto& state = M5Cardputer.Keyboard.keysState();
                    Serial.printf("KB n=%u int=%d ctrl=%d opt=%d alt=%d fn=%d go=%d word=",
                                  static_cast<unsigned>(
                                      M5Cardputer.Keyboard.keyList().size()),
                                  digitalRead(11), state.ctrl ? 1 : 0,
                                  state.opt ? 1 : 0, state.alt ? 1 : 0,
                                  state.fn ? 1 : 0,
                                  digitalRead(kGoPin) == LOW ? 1 : 0);
                    for (const char c : state.word) Serial.print(c);
                    Serial.print('\n');
                } else if (std::strcmp(debug_command, "KRESET") == 0) {
                    // Rebuild the TCA8418 reader if a stale key stopped key
                    // delivery (same recovery as a program switch).
                    rebuildKeyboardReader();
                    last_held_keys.clear();
                    std::fill(key_state.begin(), key_state.end(), 0);
                    keys_need_release = true;
                    keys_need_release_since = millis();
                    Serial.print("KB reset\n");
                } else if (std::strcmp(debug_command, "RESET") == 0) {
                    Serial.print("RESET\n");
                    Serial.flush();
                    delay(50);
                    ESP.restart();
                } else if (std::strncmp(debug_command, "POKE ", 5) == 0) {
                    unsigned address = 0, value = 0;
                    if (std::sscanf(debug_command + 5, "%x %x", &address, &value) == 2 &&
                        address < 70000) {
                        vm.pokeData(address, static_cast<uint8_t>(value & 0xff));
                        Serial.printf("POKE %04x=%02x\n", address, value & 0xff);
                    } else {
                        Serial.print("ERR poke args\n");
                    }
                } else if (std::strncmp(debug_command, "FIND ", 5) == 0) {
                    unsigned bytes[8] = {};
                    unsigned count = 0;
                    const char* cursor = debug_command + 5;
                    while (count < 8 && *cursor) {
                        char* end = nullptr;
                        const unsigned long value = std::strtoul(cursor, &end, 16);
                        if (end == cursor) break;
                        bytes[count++] = value & 0xff;
                        cursor = end;
                        while (*cursor == ' ') ++cursor;
                    }
                    const uint8_t* d = vm.dataMemory();
                    const size_t data_size = vm.dataSize();
                    unsigned found = 0;
                    if (count > 0 && d != nullptr) {
                        for (size_t i = 0; i + count <= data_size && found < 8; ++i) {
                            bool match = true;
                            for (unsigned b = 0; b < count; ++b) {
                                if (d[i + b] != bytes[b]) { match = false; break; }
                            }
                            if (match) {
                                Serial.printf("FIND %04x\n", static_cast<unsigned>(i));
                                ++found;
                            }
                        }
                    }
                    Serial.printf("FIND done %u\n", found);
                } else if (std::strncmp(debug_command, "MEM ", 4) == 0) {
                    unsigned address = 0, length = 0;
                    if (std::sscanf(debug_command + 4, "%x %u", &address, &length) == 2 &&
                        length <= 64) {
                        const uint8_t* d = vm.dataMemory();
                        const size_t data_size = vm.dataSize();
                        if (d == nullptr || address >= data_size) {
                            Serial.print("ERR mem range\n");
                        } else {
                            Serial.printf("MEM %04x:", address);
                            for (unsigned i = 0; i < length && address + i < data_size; ++i) {
                                Serial.printf(" %02x", d[address + i]);
                            }
                            Serial.print('\n');
                        }
                    } else {
                        Serial.print("ERR mem args\n");
                    }
                } else if (std::strncmp(debug_command, "KEY ", 4) == 0) {
                    // "KEY <code>[,<code>...] [ms]" - multiple codes can be
                    // held together (direction + run key) for testing.
                    const char* cursor = debug_command + 4;
                    debug_keys.clear();
                    while (*cursor && *cursor != ' ') {
                        char* end = nullptr;
                        const long code = std::strtol(cursor, &end, 10);
                        if (end == cursor) break;
                        if (code > 0 && code < 128) {
                            debug_keys.push_back(static_cast<int32_t>(code));
                        }
                        cursor = end;
                        if (*cursor == ',') ++cursor;
                    }
                    int hold_ms = (*cursor == ' ') ? std::atoi(cursor + 1) : 1000;
                    if (hold_ms < 20) hold_ms = 20;
                    if (hold_ms > 5000) hold_ms = 5000;
                    debug_key_until = millis() + hold_ms;
                } else {
                    Serial.print("ERR unknown\n");
                }
            }
            debug_command_length = 0;
            continue;
        }
        if (debug_discard_overflow) continue;
        if (debug_command_length < sizeof(debug_command) - 1) {
            debug_command[debug_command_length++] = value;
        } else {
            Serial.print("ERR command too long\n");
            debug_command_length = 0;
            debug_discard_overflow = true;
        }
    }
}

void setup() {
    auto cfg = M5.config();
    // M5Cardputer's built-in TCA8418 reader is interrupt driven and can stop
    // reading events after a lost release/IRQ edge. Install the polling
    // reader instead (see polling_keyboard.h).
    M5Cardputer.begin(cfg, false);
    M5Cardputer.Keyboard.begin(
        std::unique_ptr<KeyboardReader>(new PollingTca8418Reader()));
    // GO is the light-sleep toggle (active low).
    pinMode(kGoPin, INPUT_PULLUP);
#ifdef LAVA_CAPTFT
    // The TERM512 external ILI9341 is the only active display. Switch the
    // internal ST7789V2 off: brightness 0 stops its backlight (GPIO38) and
    // sleep() disables the panel itself.
    M5Cardputer.Display.setBrightness(0);
    M5Cardputer.Display.sleep();
#else
    M5Cardputer.Display.setRotation(0);
#endif
    Serial.begin(115200);
    // The USB CDC RX queue defaults to 256 bytes; keep several 4 KB upload
    // chunks queued while the SD write blocks. 16 KB is plenty for the
    // uploader and leaves enough contiguous heap for a native 320x240
    // launcher window (two 76,800-byte buffers plus the VM data area).
    Serial.setRxBufferSize(16384);
    brightness_level = loadBrightness();
    if (brightness_level < kBrightnessMin) brightness_level = kBrightnessMin;
    if (brightness_level > kBrightnessMax) brightness_level = kBrightnessMax;
#ifndef LAVA_CAPTFT
    M5.Display.setBrightness(brightness_level);
#endif
    Serial.printf("BRIGHT %u\n", static_cast<unsigned>(brightness_level));
    hal.setVmForTrace(&vm);

#ifdef LAVA_PANEL_OFF_TEST
    hal.setPanelEnabled(false);
#endif
    if (!hal.begin()) {
        hal.showStatus("Canvas Error", "init failed");
    } else {
#ifdef LAVA_CAPTFT
        Serial.printf("Display external rotation=%u, size=%dx%d\n",
                      static_cast<unsigned>(captft::display().getRotation()),
                      captft::display().width(), captft::display().height());
#else
        Serial.printf("Display rotation=%u, logical size=%dx%d\n",
                      M5Cardputer.Display.getRotation(),
                      M5Cardputer.Display.width(), M5Cardputer.Display.height());
#endif
        hal.setKeyPump(pollKeys);
        // A game delay can be aborted by the Ctrl+Opt+C exit path; otherwise
        // a five-second delay would postpone the return to the launcher.
        hal.setDelayAbort([] {
            return vm.status() == lava::VmStatus::kFinished ||
                   vm.status() == lava::VmStatus::kError;
        });
        if (!mountSdCard()) {
            Serial.print("SD mount failed\n");
            hal.showStatus("SD Error", "insert FAT32 card");
            return;
        }
        vm.setFileBackend(&sd_files);
        Serial.printf("SD card %llu MB\n",
                      static_cast<unsigned long long>(SD.cardSize() >> 20));
        // A selection left behind by a reset between the launcher's write and
        // the program load must not run a game at boot.
        SD.remove(kRequestPath);
        // Interrupted Exec() checkpoints cannot be resumed after a reboot;
        // remove them so they do not accumulate on the card.
        for (size_t i = 0; i <= kMaxSuspendedPrograms; ++i) {
            SD.remove(snapshotPath(i).c_str());
        }
        if (!SD.exists(kMenuPath)) {
            Serial.printf("Missing LAV %s\n", kMenuPath);
            hal.showStatus("Missing LAV", kMenuPath);
            return;
        }
        hal.playBootSplash();
        launchProgram(kMenuPath, true);
    }
}

void loop() {
#ifdef LAVA_PROFILE
    const uint32_t loop_start_us = micros();
#endif
    // M5Cardputer.update() would drain one keyboard FIFO event and rebuild
    // the key state before pollKeys() runs, so pollKeys()' own drain could
    // consume the matching release and the VM would never see the press.
    // Keep the M5Unified update here and let pollKeys() own the keyboard.
    {
        prof::Scope prof_scope(prof::kM5Update);
        M5.update();
    }
    {
        prof::Scope prof_scope(prof::kKeyPoll);
        pollKeys();
    }

    if (!end_handled && vm.status() == lava::VmStatus::kSuspended) {
        // Exec() from the editor/compiler: checkpoint this VM and hand the
        // RAM to the child program. handleSuspend() resets end_handled when
        // the parent is resumed in place or the child starts.
        end_handled = true;
        handleSuspend();
    }

    if (!end_handled &&
        (vm.status() == lava::VmStatus::kFinished ||
         vm.status() == lava::VmStatus::kError)) {
        end_handled = true;
        handleProgramEnd();
    }

    if (vm.status() == lava::VmStatus::kRunning) {
        // Interactive games get short batches so the panel stays smooth.
        // Headless tools and the editor are event-driven (they return to
        // getchar after a frame), so they can run a large batch: 64 steps +
        // 1 ms was ~64k steps/s, far too slow for a 50M-step compile or a
        // multi-megabyte document import.
        const int batch = (hal.headless() || fast_program) ? 200000 : 64;
#ifdef LAVA_PROFILE
        const uint32_t batch_start_us = micros();
        uint32_t batch_steps = 0;
#endif
        for (int i = 0; i < batch && vm.status() == lava::VmStatus::kRunning; ++i) {
            vm.step();
#ifdef LAVA_PROFILE
            ++batch_steps;
#endif
        }
#ifdef LAVA_PROFILE
        prof::vm_us += micros() - batch_start_us;
        prof::steps += batch_steps;
#endif
        // MyGVM repaints after the drawing has settled (redrawTimeOut); pushing
        // mid-frame would show half-drawn scenes.
        if (hal.needsPresent()) {
#ifdef LAVA_PROFILE
            const uint32_t flush_start_us = micros();
#endif
            hal.flush();
#ifdef LAVA_PROFILE
            prof::flush_us += micros() - flush_start_us;
#endif
        }
    }

    // Drawing only composes the canvas; make sure the final frame of an
    // application that waits without an explicit Refresh is visible.
    if (vm.status() == lava::VmStatus::kWaitingForKey) {
        if (!presented_while_waiting) {
#ifdef LAVA_PROFILE
            const uint32_t flush_start_us = micros();
#endif
            hal.flush();
#ifdef LAVA_PROFILE
            prof::flush_us += micros() - flush_start_us;
#endif
            presented_while_waiting = true;
        }
    } else {
        presented_while_waiting = false;
    }

    if (waiting_for_menu && millis() >= menu_due_ms) {
        waiting_for_menu = false;
        launchProgram(kMenuPath, true);
    }

    {
        prof::Scope prof_scope(prof::kDebugPoll);
        pollDebugCommands();
    }
    // Yield to the scheduler/watchdog every loop; only interactive programs
    // need the 1 ms pacing delay.
    {
        prof::Scope prof_scope(prof::kLoopDelay);
        if (hal.headless()) {
            delay(0);
        } else {
            delay(1);
        }
    }
#ifdef LAVA_PROFILE
    prof::loop_us += micros() - loop_start_us;
#endif
}
