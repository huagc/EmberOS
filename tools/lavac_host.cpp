// Host runner for LavaX programs used by the self-hosted compiler tests.
//
//   lavac_host <program.lav> <workdir> [max-steps]
//
// Runs the program with a POSIX file backend rooted at <workdir> and a HAL
// that reports enough free memory for the VM's 2 MiB wide data area. This is
// development tooling only; it is never linked into the firmware.

#include "lava_vm.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

struct NullHal final : lava::Hal {
    void clearScreen() override {}
    void textOut(int32_t, int32_t, const char*, int32_t) override {}
    void line(int32_t, int32_t, int32_t, int32_t, int32_t) override {}
    void fillRect(int32_t, int32_t, int32_t, int32_t, int32_t) override {}
    void rect(int32_t, int32_t, int32_t, int32_t, int32_t) override {}
    void refresh() override {}
    bool setScreenSize(int32_t, int32_t) override { return true; }
    size_t freeMemory() const override {
        const char* cap = std::getenv("LAVAC_FREEMEM");
        if (cap != nullptr) {
            char* end = nullptr;
            const unsigned long long v = std::strtoull(cap, &end, 0);
            if (end != cap) return static_cast<size_t>(v);
        }
        return 8u * 1024u * 1024u;
    }
};

// File backend over stdio. FileBackend handles are small positive integers;
// the VM uses its own table on top, so a simple slot list suffices.
struct StdioBackend final : lava::FileBackend {
    std::vector<FILE*> files{nullptr};
    std::vector<std::string> paths{std::string()};

    static std::string normalize(const std::string& mode) {
        std::string out;
        for (char c : mode) {
            if (c != 'b') out.push_back(c);
        }
        if (out.empty()) out = "r";
        return out;
    }

    int32_t open(const std::string& path, const std::string& mode) override {
        FILE* file = std::fopen(path.c_str(), normalize(mode).c_str());
        if (file == nullptr) return 0;
        files.push_back(file);
        paths.push_back(path);
        return static_cast<int32_t>(files.size() - 1);
    }
    int32_t read(int32_t handle, uint8_t* out, size_t count) override {
        if (handle <= 0 || static_cast<size_t>(handle) >= files.size() ||
            files[handle] == nullptr) {
            return 0;
        }
        return static_cast<int32_t>(
            std::fread(out, 1, count, files[handle]));
    }
    int32_t write(int32_t handle, const uint8_t* in, size_t count) override {
        if (handle <= 0 || static_cast<size_t>(handle) >= files.size() ||
            files[handle] == nullptr) {
            return 0;
        }
        return static_cast<int32_t>(
            std::fwrite(in, 1, count, files[handle]));
    }
    int32_t seek(int32_t handle, int32_t offset, int32_t whence) override {
        if (handle <= 0 || static_cast<size_t>(handle) >= files.size() ||
            files[handle] == nullptr) {
            return -1;
        }
        const int origin = whence == 0 ? SEEK_SET : whence == 1 ? SEEK_CUR : SEEK_END;
        if (std::fseek(files[handle], offset, origin) != 0) return -1;
        return static_cast<int32_t>(std::ftell(files[handle]));
    }
    int32_t tell(int32_t handle) override {
        if (handle <= 0 || static_cast<size_t>(handle) >= files.size() ||
            files[handle] == nullptr) {
            return -1;
        }
        return static_cast<int32_t>(std::ftell(files[handle]));
    }
    bool eof(int32_t handle) override {
        if (handle <= 0 || static_cast<size_t>(handle) >= files.size() ||
            files[handle] == nullptr) {
            return false;
        }
        return std::feof(files[handle]) != 0;
    }
    void close(int32_t handle) override {
        if (handle <= 0 || static_cast<size_t>(handle) >= files.size() ||
            files[handle] == nullptr) {
            return;
        }
        std::fclose(files[handle]);
        files[handle] = nullptr;
    }
    bool statPath(const std::string& path, bool& directory, uint32_t& size) override {
        // Only used by FindFile-style syscalls; the compiler does not call
        // them, but keep the backend honest for probes.
        FILE* file = std::fopen(path.c_str(), "rb");
        if (file == nullptr) return false;
        directory = false;
        std::fseek(file, 0, SEEK_END);
        size = static_cast<uint32_t>(std::ftell(file));
        std::fclose(file);
        return true;
    }
};

std::vector<uint8_t> readBinary(const char* path) {
    std::ifstream input(path, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(input), {});
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <program.lav> <workdir> [max-steps]\n", argv[0]);
        return 2;
    }
    std::vector<uint8_t> program = readBinary(argv[1]);
    if (program.empty()) {
        std::fprintf(stderr, "cannot read %s\n", argv[1]);
        return 2;
    }
    long long max_steps = 200000000LL;
    if (argc >= 4) max_steps = std::atoll(argv[3]);

    NullHal hal;
    lava::Vm vm(hal);
    // Emulate the firmware's headless tool load (the on-device compiler) so
    // LAVAC_FREEMEM can reproduce the Cardputer's 112 KB data window.
    if (std::getenv("LAVAC_HEADLESS") != nullptr) {
        vm.setHeadlessLoad(true);
    }
    if (!vm.load(std::move(program))) {
        std::fprintf(stderr, "load failed: %s\n", vm.error().c_str());
        return 1;
    }
    StdioBackend backend;
    vm.setFileBackend(&backend);
    vm.setWorkingDirectory(argv[2]);

    std::array<uint64_t, 256> opcode_counts{};
    std::array<uint64_t, 1024> bucket_counts{};
    const bool profile = std::getenv("LAVAC_PROFILE") != nullptr;
    if (profile) {
        vm.setStepHook([&opcode_counts, &bucket_counts](uint32_t eip, uint8_t opcode) {
            ++opcode_counts[opcode];
            ++bucket_counts[(eip >> 8) & 1023u];
        });
    }

    const auto start = std::chrono::steady_clock::now();
    long long steps = 0;
    while (vm.status() == lava::VmStatus::kRunning && steps < max_steps) {
        vm.step();
        ++steps;
    }
    if (vm.status() == lava::VmStatus::kWaitingForKey) {
        std::fprintf(stderr, "program is waiting for a key after %lld steps\n", steps);
        return 1;
    }
    if (vm.status() == lava::VmStatus::kRunning) {
        std::fprintf(stderr, "step limit %lld reached\n", max_steps);
        return 1;
    }
    if (vm.status() == lava::VmStatus::kError) {
        std::fprintf(stderr, "VM error after %lld steps: %s\n", steps, vm.error().c_str());
        return 1;
    }
    const auto end = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(end - start).count();
    std::fprintf(stderr, "finished: %lld steps, exit %d, %.3fs\n", steps,
                 vm.exitCode(), seconds);
    if (profile) {
        std::vector<std::pair<uint64_t, int>> ranked;
        for (int i = 0; i < 256; ++i) {
            if (opcode_counts[i] != 0) ranked.emplace_back(opcode_counts[i], i);
        }
        std::sort(ranked.begin(), ranked.end(),
                  [](const auto& a, const auto& b) { return a.first > b.first; });
        for (const auto& entry : ranked) {
            std::fprintf(stderr, "OP %02X %llu\n",
                         static_cast<unsigned>(entry.second),
                         static_cast<unsigned long long>(entry.first));
        }
        std::vector<std::pair<uint64_t, int>> buckets;
        for (int i = 0; i < 1024; ++i) {
            if (bucket_counts[i] != 0) buckets.emplace_back(bucket_counts[i], i);
        }
        std::sort(buckets.begin(), buckets.end(),
                  [](const auto& a, const auto& b) { return a.first > b.first; });
        for (size_t i = 0; i < buckets.size() && i < 24; ++i) {
            std::fprintf(stderr, "BUCKET %03X %llu\n",
                         static_cast<unsigned>(buckets[i].second),
                         static_cast<unsigned long long>(buckets[i].first));
        }
    }
    return vm.exitCode() == 0 ? 0 : 1;
}
