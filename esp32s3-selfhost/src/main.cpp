// Headless ESP32-S3 self-host runner for lavac.
//
// The firmware embeds the host-profile compiler (lavac.lav), its own
// preprocessed source (lavac.i) and gbk.dat in flash, provides an in-memory
// FileBackend for in.c/out.lav/stats.txt/err.txt, and runs the compiler with a
// 2 MB VM data area backed by PSRAM. After the VM finishes it prints
// OUT_BEGIN <size>, the raw out.lav bytes, and OUT_END over USB serial.
// scripts/capture_selfhost.py performs the host-side comparison.

#include <Arduino.h>
#include <esp_heap_caps.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "lava_vm.h"

extern "C" {
extern const uint8_t lavac_lav_start[];
extern const uint8_t lavac_lav_end[];
extern const uint8_t lavac_input_start[];
extern const uint8_t lavac_input_end[];
extern const uint8_t gbk_data_start[];
extern const uint8_t gbk_data_end[];
}

namespace {

const size_t kLavacLavSize = lavac_lav_end - lavac_lav_start;
const size_t kLavacInputSize = lavac_input_end - lavac_input_start;
const size_t kGbkSize = gbk_data_end - gbk_data_start;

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

struct MemFile {
    std::string name;
    const uint8_t* ro = nullptr;
    size_t ro_size = 0;
    std::vector<uint8_t> rw;
    size_t pos = 0;
    bool writable = false;
};

class MemoryBackend final : public lava::FileBackend {
public:
    void addReadOnly(const char* name, const uint8_t* data, size_t size) {
        MemFile file;
        file.name = name;
        file.ro = data;
        file.ro_size = size;
        files_.push_back(std::move(file));
    }

    void addWritable(const char* name) {
        MemFile file;
        file.name = name;
        file.writable = true;
        files_.push_back(std::move(file));
    }

    int32_t open(const std::string& path, const std::string& mode) override {
        const size_t index = indexOf(baseName(path));
        if (index == npos) return 0;
        MemFile& file = files_[index];
        const bool writing = mode.find('w') != std::string::npos ||
                             mode.find('a') != std::string::npos;
        if (writing && !file.writable) return 0;
        if (mode.find('w') != std::string::npos) file.rw.clear();
        file.pos = mode.find('a') != std::string::npos ? file.rw.size() : 0;
        handles_.push_back(index);
        return static_cast<int32_t>(handles_.size());
    }

    int32_t read(int32_t handle, uint8_t* out, size_t count) override {
        MemFile* file = get(handle);
        if (file == nullptr || out == nullptr) return 0;
        if (file->ro != nullptr) {
            if (file->pos >= file->ro_size) return 0;
            const size_t available = file->ro_size - file->pos;
            const size_t n = count < available ? count : available;
            std::memcpy(out, file->ro + file->pos, n);
            file->pos += n;
            return static_cast<int32_t>(n);
        }
        if (file->pos >= file->rw.size()) return 0;
        const size_t available = file->rw.size() - file->pos;
        const size_t n = count < available ? count : available;
        std::memcpy(out, file->rw.data() + file->pos, n);
        file->pos += n;
        return static_cast<int32_t>(n);
    }

    int32_t write(int32_t handle, const uint8_t* in, size_t count) override {
        MemFile* file = get(handle);
        if (file == nullptr || in == nullptr || !file->writable) return 0;
        if (file->pos + count > file->rw.size()) {
            file->rw.resize(file->pos + count);
        }
        std::memcpy(file->rw.data() + file->pos, in, count);
        file->pos += count;
        return static_cast<int32_t>(count);
    }

    int32_t seek(int32_t handle, int32_t offset, int32_t whence) override {
        MemFile* file = get(handle);
        if (file == nullptr) return -1;
        int64_t target = 0;
        if (whence == 0) {
            target = offset;
        } else if (whence == 1) {
            target = static_cast<int64_t>(file->pos) + offset;
        } else if (whence == 2) {
            const size_t size = file->ro != nullptr ? file->ro_size
                                                    : file->rw.size();
            target = static_cast<int64_t>(size) + offset;
        } else {
            return -1;
        }
        if (target < 0) target = 0;
        file->pos = static_cast<size_t>(target);
        return static_cast<int32_t>(file->pos);
    }

    int32_t tell(int32_t handle) override {
        const MemFile* file = get(handle);
        return file == nullptr ? -1 : static_cast<int32_t>(file->pos);
    }

    bool eof(int32_t handle) override {
        const MemFile* file = get(handle);
        if (file == nullptr) return true;
        if (file->ro != nullptr) return file->pos >= file->ro_size;
        return false;
    }

    void close(int32_t) override {}

    const std::vector<uint8_t>& output() const {
        for (const MemFile& file : files_) {
            if (file.name == "out.lav") return file.rw;
        }
        static const std::vector<uint8_t> empty;
        return empty;
    }

private:
    static constexpr size_t npos = static_cast<size_t>(-1);

    static std::string baseName(const std::string& path) {
        const size_t slash = path.find_last_of('/');
        return slash == std::string::npos ? path : path.substr(slash + 1);
    }

    size_t indexOf(const std::string& name) const {
        for (size_t i = 0; i < files_.size(); ++i) {
            if (files_[i].name == name) return i;
        }
        return npos;
    }

    MemFile* get(int32_t handle) {
        if (handle <= 0 || static_cast<size_t>(handle) > handles_.size()) {
            return nullptr;
        }
        return &files_[handles_[static_cast<size_t>(handle - 1)]];
    }

    std::vector<MemFile> files_;
    std::vector<size_t> handles_;
};

void runSelfHost()
{
    Serial.println();
    Serial.println("=== ESP32-S3 LavaX self-host ===");
    Serial.printf("flash=%uMB psram=%uMB psram_free=%uB psram_largest=%uB\n",
                  static_cast<unsigned>(ESP.getFlashChipSize() / (1024 * 1024)),
                  static_cast<unsigned>(ESP.getPsramSize() / (1024 * 1024)),
                  static_cast<unsigned>(ESP.getFreePsram()),
                  static_cast<unsigned>(
                      heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)));
    Serial.printf("lavac=%uB input=%uB gbk=%uB\n",
                  static_cast<unsigned>(kLavacLavSize),
                  static_cast<unsigned>(kLavacInputSize),
                  static_cast<unsigned>(kGbkSize));

    void* allocation = std::malloc(2u * 1024u * 1024u);
    Serial.printf("malloc(2MB)=%p\n", allocation);
    if (allocation != nullptr) std::free(allocation);

    MemoryBackend files;
    files.addReadOnly("in.c", lavac_input_start, kLavacInputSize);
    files.addReadOnly("gbk.dat", gbk_data_start, kGbkSize);
    files.addWritable("out.lav");
    files.addWritable("stats.txt");
    files.addWritable("err.txt");

    HeadlessHal hal;
    lava::Vm vm(hal);
    vm.setFileBackend(&files);
    vm.setWorkingDirectory("/");
    vm.setHeadlessLoad(true);
    if (!vm.load(lavac_lav_start, kLavacLavSize)) {
        Serial.printf("LOAD FAILED: %s\n", vm.error().c_str());
        return;
    }
    Serial.printf("loaded: code=%u data=%u ram=%u\n",
                  static_cast<unsigned>(vm.codeCapacity()),
                  static_cast<unsigned>(vm.dataSize()),
                  static_cast<unsigned>(vm.ramBits()));

    uint64_t steps = 0;
    uint64_t next_report = 0;
    while (vm.status() == lava::VmStatus::kRunning) {
        for (int i = 0; i < 200000 && vm.status() == lava::VmStatus::kRunning;
             ++i) {
            vm.step();
            ++steps;
        }
        if (steps >= next_report) {
            Serial.printf("steps=%llu eip=%u\n",
                          static_cast<unsigned long long>(steps), vm.eip());
            next_report += 10000000ULL;
        }
        delay(0);
    }

    Serial.printf("done: status=%d exit=%d steps=%llu err=%s\n",
                  static_cast<int>(vm.status()), static_cast<int>(vm.exitCode()),
                  static_cast<unsigned long long>(steps), vm.error().c_str());

    const std::vector<uint8_t>& out = files.output();
    Serial.printf("OUT_BEGIN %u\n", static_cast<unsigned>(out.size()));
    Serial.flush();
    if (!out.empty()) Serial.write(out.data(), out.size());
    Serial.flush();
    Serial.printf("\nOUT_END\n");
}

} // namespace

void setup()
{
    Serial.begin(115200);
    delay(1500);
    runSelfHost();
}

void loop()
{
    delay(1000);
}
