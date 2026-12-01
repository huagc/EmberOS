// TF-card batch bench for the LavaX compiler.
//
// Firmware for an ESP32-S3 board with PSRAM and a TF card. It mounts the
// card (正点原子 DNESP32S3 SPI wiring by default), loads /lava/lavac.lav
// from the card, and compiles every /tests/<name>/in.c in one boot. Serial
// commands let the host upload files and read the resulting out.lav without
// resetting the board between sources.

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SD_MMC.h>
#include <SPI.h>
#include <esp_heap_caps.h>
#include <esp_task_wdt.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "lava_vm.h"

namespace {

fs::FS* card = nullptr;
const char* card_pins = "none";

class HeadlessHal final : public lava::Hal {
public:
    void clearScreen() override {}
    void textOut(int32_t, int32_t, const char*, int32_t) override {}
    void line(int32_t, int32_t, int32_t, int32_t, int32_t) override {}
    void fillRect(int32_t, int32_t, int32_t, int32_t, int32_t) override {}
    void rect(int32_t, int32_t, int32_t, int32_t, int32_t) override {}
    void refresh() override {}
    bool setHeadless(bool) override { return true; }
    size_t freeMemory() const override {
        return heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
    }
    uint32_t millis() const override { return static_cast<uint32_t>(::millis()); }
    void delayMs(int32_t ms) override { ::delay(ms); }
};

class SdFileBackend final : public lava::FileBackend {
public:
    explicit SdFileBackend(fs::FS& filesystem) : card_(filesystem) {}
    ~SdFileBackend() override {
        for (Slot& slot : slots_) {
            if (slot.active && slot.file) slot.file.close();
            slot.active = false;
        }
    }

    int32_t open(const std::string& path, const std::string& mode) override {
        for (size_t i = 0; i < slots_.size(); ++i) {
            if (slots_[i].active) continue;
            fs::File file = card_.open(path.c_str(), mode.c_str());
            if (!file && baseName(path) == "gbk.dat") {
                // The compiler opens gbk.dat relative to its working
                // directory; keep one copy under /lava and fall back to it.
                file = card_.open("/lava/gbk.dat", mode.c_str());
            }
            if (!file) return 0;
            slots_[i].active = true;
            slots_[i].file = file;
            return static_cast<int32_t>(i) + 1;
        }
        return 0;
    }

    int32_t read(int32_t handle, uint8_t* out, size_t count) override {
        Slot& slot = at(handle);
        if (!slot.active) return -1;
        size_t done = 0;
        while (done < count) {
            const size_t want = std::min<size_t>(1024, count - done);
            const int n = slot.file.read(out + done, want);
            if (n <= 0) break;
            done += static_cast<size_t>(n);
            delay(0);
        }
        return static_cast<int32_t>(done);
    }

    int32_t write(int32_t handle, const uint8_t* in, size_t count) override {
        Slot& slot = at(handle);
        if (!slot.active) return -1;
        size_t done = 0;
        while (done < count) {
            const size_t want = std::min<size_t>(1024, count - done);
            const size_t n = slot.file.write(in + done, want);
            if (n == 0) break;
            done += n;
            delay(0);
        }
        return static_cast<int32_t>(done);
    }

    int32_t seek(int32_t handle, int32_t offset, int32_t whence) override {
        Slot& slot = at(handle);
        if (!slot.active || whence < 0 || whence > 2) return -1;
        if (!slot.file.seek(offset, static_cast<SeekMode>(whence))) return -1;
        return static_cast<int32_t>(slot.file.position());
    }

    int32_t tell(int32_t handle) override {
        const Slot& slot = at(handle);
        return slot.active ? static_cast<int32_t>(slot.file.position()) : -1;
    }

    bool eof(int32_t handle) override {
        const Slot& slot = at(handle);
        if (!slot.active) return true;
        return !slot.file || slot.file.position() >= slot.file.size();
    }

    void close(int32_t handle) override {
        Slot& slot = at(handle);
        if (!slot.active) return;
        if (slot.file) slot.file.close();
        slot.file = fs::File();
        slot.active = false;
    }

    bool listDir(const std::string& path,
                 std::vector<FileBackend::DirEntry>& out) override {
        fs::File dir = card_.open(path.c_str());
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
        fs::File file = card_.open(path.c_str());
        if (!file) return false;
        directory = file.isDirectory();
        size = static_cast<uint32_t>(file.size());
        file.close();
        return true;
    }

    bool makeDir(const std::string& path) override {
        return card_.mkdir(path.c_str());
    }

    bool removeFile(const std::string& path) override {
        if (card_.remove(path.c_str())) return true;
        return card_.rmdir(path.c_str());
    }

private:
    struct Slot {
        fs::File file;
        bool active = false;
    };
    static std::string baseName(const std::string& path) {
        const size_t slash = path.find_last_of('/');
        return slash == std::string::npos ? path : path.substr(slash + 1);
    }
    Slot& at(int32_t handle) {
        static Slot invalid;
        if (handle <= 0 || handle > static_cast<int32_t>(slots_.size())) {
            return invalid;
        }
        return slots_[static_cast<size_t>(handle - 1)];
    }
    fs::FS& card_;
    std::array<Slot, 8> slots_;
};

bool readWhole(const char* path, std::vector<uint8_t>& out)
{
    fs::File file = card->open(path, "r");
    if (!file || file.isDirectory()) {
        if (file) file.close();
        return false;
    }
    const size_t size = file.size();
    out.resize(size);
    size_t got = 0;
    while (got < size) {
        const size_t want = std::min<size_t>(1024, size - got);
        const int n = file.read(out.data() + got, want);
        if (n <= 0) break;
        got += static_cast<size_t>(n);
        if (got % 16384 < 1024) {
            Serial.printf("READ %u/%u\n", static_cast<unsigned>(got),
                          static_cast<unsigned>(size));
        }
        delay(0);
    }
    file.close();
    out.resize(got);
    return got == size;
}

std::string baseName(const std::string& path)
{
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

void mountCard()
{
    // 正点原子 DNESP32S3: SD uses SPI (CS=2, SCK=12, MOSI=11, MISO=13).
    SPI.begin(12, 13, 11, 2);
    if (SD.begin(2, SPI, 1000000)) {
        card = &SD;
        card_pins = "spi cs=2 sck=12 mosi=11 miso=13";
        return;
    }
    SD.end();
    SPI.end();

    // Some ESP32-S3 boards wire the slot to SDMMC instead.
    if (SD_MMC.setPins(43, 44, 39, 40, 41, 42) &&
        SD_MMC.begin("/sdcard", false, false, 4000000)) {
        card = &SD_MMC;
        card_pins = "sdmmc 4-bit clk=43 cmd=44 d0=39";
        return;
    }
    SD_MMC.end();
    if (SD_MMC.setPins(43, 44, 39) &&
        SD_MMC.begin("/sdcard", true, false, 4000000)) {
        card = &SD_MMC;
        card_pins = "sdmmc 1-bit clk=43 cmd=44 d0=39";
        return;
    }
    SD_MMC.end();
}

void printCardInfo()
{
    Serial.printf("CARD %s\n", card_pins);
}

void runAll()
{
    Serial.println("BATCH PREP");
    Serial.println("READ COMPILER");
    std::vector<uint8_t> compiler;
    if (!readWhole("/lava/lavac.lav", compiler) || compiler.empty()) {
        Serial.println("COMPILER missing /lava/lavac.lav");
        return;
    }
    Serial.printf("COMPILER %u bytes\n", static_cast<unsigned>(compiler.size()));

    fs::File root = card->open("/tests");
    if (!root || !root.isDirectory()) {
        if (root) root.close();
        Serial.println("TESTS missing /tests");
        return;
    }

    std::vector<std::string> names;
    fs::File entry = root.openNextFile();
    while (entry) {
        if (entry.isDirectory()) {
            std::string name = baseName(entry.name());
            if (!name.empty()) names.push_back(name);
        }
        entry.close();
        entry = root.openNextFile();
    }
    root.close();
    std::sort(names.begin(), names.end());
    Serial.printf("BATCH START tests=%u\n", static_cast<unsigned>(names.size()));

    HeadlessHal hal;
    for (const std::string& name : names) {
        const std::string dir = "/tests/" + name;
        Serial.printf("TEST %s START\n", name.c_str());
        SdFileBackend files(*card);
        lava::Vm vm(hal);
        vm.setFileBackend(&files);
        vm.setWorkingDirectory(dir);
        vm.setHeadlessLoad(true);
        if (!vm.load(compiler.data(), compiler.size())) {
            Serial.printf("TEST %s LOADFAIL %s\n", name.c_str(),
                          vm.error().c_str());
            continue;
        }
        uint64_t steps = 0;
        while (vm.status() == lava::VmStatus::kRunning) {
            for (int i = 0; i < 200000 && vm.status() == lava::VmStatus::kRunning;
                 ++i) {
                vm.step();
                ++steps;
            }
            delay(0);
        }
        uint32_t out_size = 0;
        fs::File out = card->open((dir + "/out.lav").c_str(), "r");
        if (out) {
            out_size = static_cast<uint32_t>(out.size());
            out.close();
        }
        Serial.printf("TEST %s DONE status=%d exit=%d steps=%llu out=%u err=%s\n",
                      name.c_str(), static_cast<int>(vm.status()),
                      static_cast<int>(vm.exitCode()),
                      static_cast<unsigned long long>(steps),
                      static_cast<unsigned>(out_size), vm.error().c_str());
        vm.unload();
    }
    Serial.println("BATCH DONE");
}

bool parsePut(const std::string& command, std::string& path, uint32_t& size)
{
    char p[96] = {};
    unsigned long n = 0;
    if (std::sscanf(command.c_str(), "PUT %95s %lu", p, &n) != 2) return false;
    path = p;
    size = static_cast<uint32_t>(n);
    return true;
}

void putFile(const std::string& path, uint32_t size)
{
    fs::File file = card->open(path.c_str(), FILE_WRITE);
    if (!file) {
        Serial.println("PUT ERR open");
        return;
    }
    Serial.println("READY");
    Serial.flush();
    Serial.setTimeout(10000);
    uint8_t buffer[4096];
    uint32_t received = 0;
    while (received < size) {
        const size_t want = size - received < sizeof(buffer)
                                ? size - received
                                : sizeof(buffer);
        const size_t got = Serial.readBytes(buffer, want);
        if (got == 0) {
            file.close();
            Serial.printf("PUT ERR timeout at %u\n",
                          static_cast<unsigned>(received));
            return;
        }
        Serial.printf("CHUNK %u\n", static_cast<unsigned>(got));
        Serial.flush();
        const size_t written = file.write(buffer, got);
        if (written != got) {
            file.close();
            Serial.printf("PUT ERR write %u/%u\n",
                          static_cast<unsigned>(written),
                          static_cast<unsigned>(got));
            return;
        }
        received += static_cast<uint32_t>(got);
        // One ACK per chunk keeps the USB CDC RX path from overflowing.
        Serial.printf("ACK %u\n", static_cast<unsigned>(received));
        Serial.flush();
        delay(0);
    }
    file.close();
    Serial.printf("PUT OK %s %u\n", path.c_str(), static_cast<unsigned>(size));
}

bool parseGet(const std::string& command, std::string& path, uint32_t& offset,
              uint32_t& length)
{
    char p[96] = {};
    unsigned long off = 0;
    unsigned long len = 0;
    if (std::sscanf(command.c_str(), "GET %95s %lu %lu", p, &off, &len) != 3) {
        return false;
    }
    path = p;
    offset = static_cast<uint32_t>(off);
    length = static_cast<uint32_t>(len);
    return true;
}

void getFile(const std::string& path, uint32_t offset, uint32_t length)
{
    fs::File file = card->open(path.c_str(), "r");
    if (!file || file.isDirectory()) {
        if (file) file.close();
        Serial.println("GET ERR open");
        return;
    }
    if (offset > file.size()) offset = file.size();
    if (length > file.size() - offset) length = file.size() - offset;
    if (!file.seek(offset)) {
        file.close();
        Serial.println("GET ERR seek");
        return;
    }
    Serial.printf("DATA %u\n", static_cast<unsigned>(length));
    Serial.flush();
    uint8_t buffer[1024];
    uint32_t left = length;
    while (left > 0) {
        const size_t want = left < sizeof(buffer) ? left : sizeof(buffer);
        const int got = file.read(buffer, want);
        if (got <= 0) break;
        Serial.write(buffer, static_cast<size_t>(got));
        left -= static_cast<uint32_t>(got);
        delay(0);
    }
    file.close();
    Serial.flush();
    Serial.print("\nGET OK\n");
}

void listPath(const std::string& path)
{
    fs::File dir = card->open(path.c_str());
    if (!dir || !dir.isDirectory()) {
        if (dir) dir.close();
        Serial.println("LS ERR");
        return;
    }
    fs::File entry = dir.openNextFile();
    while (entry) {
        Serial.printf("LS %s %s %u\n", entry.isDirectory() ? "D" : "F",
                      entry.name(), static_cast<unsigned>(entry.size()));
        entry.close();
        entry = dir.openNextFile();
    }
    dir.close();
    Serial.println("LS DONE");
}

void handleCommand(std::string command)
{
    if (!command.empty() && command.back() == '\r') command.pop_back();
    if (command == "INFO") {
        printCardInfo();
        Serial.printf("PSRAM %u free=%u\n",
                      static_cast<unsigned>(ESP.getPsramSize()),
                      static_cast<unsigned>(ESP.getFreePsram()));
        return;
    }
    if (command == "RUNALL") {
        runAll();
        return;
    }
    if (command.rfind("MKDIR ", 0) == 0) {
        const std::string path = command.substr(6);
        Serial.printf("MKDIR %s %d\n", path.c_str(),
                      card->mkdir(path.c_str()) ? 1 : 0);
        return;
    }
    if (command.rfind("LS", 0) == 0) {
        listPath(command.size() > 3 ? command.substr(3) : "/");
        return;
    }
    if (command.rfind("PUT ", 0) == 0) {
        std::string path;
        uint32_t size = 0;
        if (!parsePut(command, path, size)) {
            Serial.println("PUT ERR args");
            return;
        }
        putFile(path, size);
        return;
    }
    if (command.rfind("GET ", 0) == 0) {
        std::string path;
        uint32_t offset = 0, length = 0;
        if (!parseGet(command, path, offset, length)) {
            Serial.println("GET ERR args");
            return;
        }
        getFile(path, offset, length);
        return;
    }
    if (command.rfind("RM ", 0) == 0) {
        const std::string path = command.substr(3);
        Serial.printf("RM %s %d\n", path.c_str(),
                      (card->remove(path.c_str()) ||
                       card->rmdir(path.c_str())) ? 1 : 0);
        return;
    }
    if (!command.empty()) Serial.printf("UNKNOWN %s\n", command.c_str());
}

} // namespace

void setup()
{
    Serial.begin(115200);
    delay(1000);
    esp_task_wdt_deinit();
    Serial.println("\n=== ESP32-S3 TF batch bench ===");
    mountCard();
    if (card == nullptr) {
        Serial.printf("CARD FAIL none of the pin maps mounted (psram=%u)\n",
                      static_cast<unsigned>(ESP.getPsramSize()));
        return;
    }
    printCardInfo();
    Serial.printf("PSRAM %u free=%u largest=%u\n",
                  static_cast<unsigned>(ESP.getPsramSize()),
                  static_cast<unsigned>(ESP.getFreePsram()),
                  static_cast<unsigned>(
                      heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)));
    Serial.println("READY FOR COMMANDS");
}

void loop()
{
    static std::string line;
    while (Serial.available() > 0) {
        const int ch = Serial.read();
        if (ch < 0) break;
        if (ch == '\n') {
            handleCommand(line);
            line.clear();
        } else if (ch != '\r') {
            if (line.size() < 200) line.push_back(static_cast<char>(ch));
        }
    }
    delay(1);
}
