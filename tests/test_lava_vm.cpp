#include "lava_vm.h"
#include "gb2312.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct RenderEvent {
    std::string kind;
    int32_t a = 0, b = 0, c = 0, d = 0;
    int32_t mode = 0;
    std::string text;
};

struct RecordingHal final : lava::Hal {
    std::vector<RenderEvent> events;

    void clearScreen() override {
        RenderEvent event;
        event.kind = "clear";
        events.push_back(event);
    }
    void textOut(int32_t x, int32_t y, const char* text, int32_t mode) override {
        RenderEvent event{"text", x, y, 0, 0, mode, text};
        events.push_back(event);
    }
    void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t mode) override {
        events.push_back({"line", x0, y0, x1, y1, mode, ""});
    }
    void fillRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t mode) override {
        events.push_back({"fill", x1, y1, x2, y2, mode, ""});
    }
    void rect(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t mode) override {
        events.push_back({"rect", x1, y1, x2, y2, mode, ""});
    }
    void ellipse(int32_t x, int32_t y, int32_t rx, int32_t ry, int32_t fill,
                 int32_t mode) override {
        events.push_back({"ellipse", x, y, rx, ry, mode, ""});
        events.back().d = ry;
        events.back().text = std::to_string(fill);    }
    void point(int32_t x, int32_t y, int32_t mode) override {
        events.push_back({"point", x, y, 0, 0, mode, ""});
    }
    int32_t point_value = 0;
    int32_t getPoint(int32_t, int32_t) override { return point_value; }
    void refresh() override {
        RenderEvent event;
        event.kind = "refresh";
        events.push_back(event);
    }
    void getBlock(int32_t x, int32_t y, int32_t w, int32_t h, int32_t mode, uint8_t* out) override {
        RenderEvent event{"getblock", x, y, w, h, mode, ""};
        const size_t bytes = static_cast<size_t>(w / 8) * h;
        for (size_t i = 0; i < bytes; ++i) event.text.push_back(static_cast<char>(0xAA));
        events.push_back(event);
        if (out != nullptr) std::memcpy(out, event.text.data(), bytes);
    }
    void writeBlock(int32_t x, int32_t y, int32_t w, int32_t h, int32_t mode, const uint8_t* in) override {
        RenderEvent event{"writeblock", x, y, w, h, mode, ""};
        const size_t bytes = static_cast<size_t>(w / 8) * h;
        event.text.assign(reinterpret_cast<const char*>(in), bytes);
        events.push_back(event);
    }
    uint32_t millis() const override { return now_ms; }
    void delayMs(int32_t ms) override { events.push_back({"delay", ms, 0, 0, 0, 0, ""}); }
    void xdraw(int32_t mode) override { events.push_back({"xdraw", mode, 0, 0, 0, 0, ""}); }
    void textLayerCell(int32_t x, int32_t y, int32_t cell_w, int32_t cell_h,
                       bool gb, uint16_t code) override {
        RenderEvent event{"textcell", x, y, cell_w, cell_h,
                          static_cast<int32_t>(code), ""};
        if (gb) event.kind = "textcellgb";
        events.push_back(event);
    }
    bool refuse_screen_size = false;
    bool setScreenSize(int32_t, int32_t) override { return !refuse_screen_size; }
    size_t free_memory = 0; // 0 = "unknown", the VM uses its host default
    size_t total_free_memory = 0; // 0 = "unknown", automatic paging disabled
    size_t freeMemory() const override { return free_memory; }
    size_t totalFreeMemory() const override { return total_free_memory; }
    uint32_t now_ms = 0;
};

std::vector<uint8_t> readBinary(const char* path) {
    std::ifstream input(path, std::ios::binary);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(input), {});
}

std::vector<uint8_t> fileWithCode(const std::vector<uint8_t>& code) {
    std::vector<uint8_t> data(16, 0);
    data[0] = 'L'; data[1] = 'A'; data[2] = 'V'; data[3] = 0x12;
    // LavaXVM header: byte8 flags, byte9 width>>4, byte10 height>>4.
    data[9] = 0x0a;  // 160
    data[10] = 0x05; // 80
    data.insert(data.end(), code.begin(), code.end());
    return data;
}

void setTarget(std::vector<uint8_t>& code, size_t operand, uint32_t absolute) {
    code[operand] = absolute & 0xff;
    code[operand + 1] = (absolute >> 8) & 0xff;
    code[operand + 2] = (absolute >> 16) & 0xff;
}

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void runUntilStopped(lava::Vm& vm, int limit = 2000) {
    for (int i = 0; i < limit && vm.status() == lava::VmStatus::kRunning; ++i) vm.step();
    expect(vm.status() != lava::VmStatus::kRunning, "instruction limit exceeded");
}

void testLoadNopAndEnd() {
    RecordingHal hal;
    lava::Vm vm(hal);
    auto data = fileWithCode({0, 64});
    expect(vm.load(data.data(), data.size()), "valid file rejected");
    expect(vm.step() == lava::VmStatus::kRunning, "NOP did not continue");
    expect(vm.step() == lava::VmStatus::kFinished, "END did not finish");
    expect(vm.step() == lava::VmStatus::kFinished, "finished VM resumed");
}

// A borrowed image (the embedded lavac in flash) must run without copying.
void testLoadView() {
    RecordingHal hal;
    lava::Vm vm(hal);
    auto image = fileWithCode({1, 42, 64});
    expect(vm.loadView(image.data(), image.size()), "loadView rejected the image");
    expect(vm.codeCapacity() == 0, "loadView copied the image");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "loadView program did not finish: " + vm.error());

    RecordingHal nullHal;
    lava::Vm nullVm(nullHal);
    expect(!nullVm.loadView(nullptr, image.size()), "null view accepted");
}

// The embedded compiler gets a fixed data area; otherwise the 110 KB code
// image freed by loadView is immediately handed back to the data area.
void testLavacDataProfile() {
    auto data = fileWithCode({1, 0, 64});
    data[8] = 0x80; // 24-bit RAM
    RecordingHal smallHal;
    smallHal.free_memory = 100000;
    lava::Vm small(smallHal);
    small.setLavacLoad(true);
    expect(!small.load(data.data(), data.size()),
           "lavac profile accepted a 100 KB heap");

    RecordingHal hal;
    hal.free_memory = 120000;
    lava::Vm vm(hal);
    vm.setLavacLoad(true);
    expect(vm.load(data.data(), data.size()), "lavac profile rejected a 120 KB heap");
    expect(vm.dataSize() == 112628, "lavac data area is not the fixed size");
}

void testJnzAfterDiscard() {
    std::vector<uint8_t> code = {2, 0xff, 0xff, 56, 58, 0, 0, 0, 0x7f, 64};
    setTarget(code, 5, 16 + 9);
    auto data = fileWithCode(code);
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "JNZ fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "JNZ did not use discarded nonzero value");
}

void testJzAfterDiscard() {
    std::vector<uint8_t> code = {1, 0, 56, 57, 0, 0, 0, 0x7f, 64};
    setTarget(code, 4, 16 + 8);
    auto data = fileWithCode(code);
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "JZ fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "JZ did not use discarded zero value");
}

void testJzNonzeroFallsThrough() {
    std::vector<uint8_t> code = {1, 1, 56, 57, 0, 0, 0, 0x7f, 64};
    setTarget(code, 4, 16 + 8);
    auto data = fileWithCode(code);
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "JZ fallthrough fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kError, "JZ incorrectly jumped on nonzero");
}

void testGoto() {
    std::vector<uint8_t> code = {59, 0, 0, 0, 0x7f, 64};
    setTarget(code, 1, 16 + 5);
    auto data = fileWithCode(code);
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "GOTO fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "GOTO did not reach target");
}

void testInvalidFiles() {
    RecordingHal hal;
    std::vector<std::vector<uint8_t>> invalid;
    invalid.push_back(std::vector<uint8_t>(15, 0));
    auto badSignature = fileWithCode({64}); badSignature[0] = 'X'; invalid.push_back(badSignature);
    for (const auto& data : invalid) {
        lava::Vm vm(hal);
        expect(!vm.load(data.data(), data.size()), "invalid file accepted");
        expect(vm.status() == lava::VmStatus::kError, "invalid file did not set Error");
        expect(!vm.error().empty(), "invalid file has no error message");
    }
    lava::Vm nullVm(hal);
    expect(!nullVm.load(nullptr, 16), "null input accepted");
}

void testWideLoad() {
    RecordingHal hal;
    auto data32 = fileWithCode({0, 64});
    data32[8] = 0x10;
    lava::Vm vm32(hal);
    expect(vm32.load(data32.data(), data32.size()), "32-bit RAM file rejected");
    expect(vm32.ramBits() == 32, "ramBits not 32");
    expect(vm32.dataSize() > 0x10000, "wide data area too small");
    runUntilStopped(vm32);
    expect(vm32.status() == lava::VmStatus::kFinished, "wide program did not finish");

    // lc's #bigram sets both flags; the reference reads 0x10 first (32-bit).
    auto data90 = fileWithCode({64});
    data90[8] = 0x90;
    lava::Vm vm90(hal);
    expect(vm90.load(data90.data(), data90.size()), "0x90 file rejected");
    expect(vm90.ramBits() == 32, "0x90 header not treated as 32-bit");

    auto data24 = fileWithCode({64});
    data24[8] = 0x80;
    lava::Vm vm24(hal);
    expect(vm24.load(data24.data(), data24.size()), "24-bit RAM file rejected");
    expect(vm24.ramBits() == 24, "ramBits not 24");

    auto data16 = fileWithCode({64});
    lava::Vm vm16(hal);
    expect(vm16.load(data16.data(), data16.size()), "16-bit file rejected");
    expect(vm16.ramBits() == 16, "ramBits not 16");
    expect(vm16.dataSize() == 73728, "16-bit data area changed");
}

void testWideAddressBeyond64K() {
    RecordingHal hal;
    // Store 42 through a byte-tagged 24-bit address above 64 KiB, read it
    // back with the 3-byte variable-load operand, then copy it down to 0x3000.
    std::vector<uint8_t> code = {
        3, 0x20, 0x00, 0x01, 0x00, // push4b 0x00010020
        55,                        // add byte-size tag
        1, 42,                     // push1b 42
        53,                        // store (LavaXVM c_let)
        3, 0x00, 0x30, 0x00, 0x00, // push4b 0x00003000
        4, 0x20, 0x00, 0x01,       // push1b variable at 0x010020
        53,                        // store dword at 0x3000
        64
    };
    auto data = fileWithCode(code);
    data[8] = 0x10;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "wide address fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "wide address program did not finish");
    expect(vm.dataMemory()[0x10020] == 42, "wide byte store did not land above 64K");
    expect(vm.dataMemory()[0x3000] == 42, "wide variable load returned the wrong value");
}

void testWideFrameArguments() {
    // main: push1b 42; call func; exit. func: add_bp, store the argument to
    // 0x4000 through a 3-byte local address, return. 32-bit RAM copies the
    // argument to bp+8 (lc #bigram layout); 24-bit RAM to bp+6.
    struct Case {
        uint8_t flags;
        uint8_t arg_offset;
    } cases[] = {{0x10, 8}, {0x80, 6}};
    for (const Case& c : cases) {
        std::vector<uint8_t> code = {1, 42, 61, 0, 0, 0, 64};
        setTarget(code, 3, 0x17);
        const std::vector<uint8_t> func = {
            62, 0x10, 0x00, 0x00, 0x01, // add_bp frame=0x10 argc=1
            3, 0x00, 0x40, 0x00, 0x00,  // push4b 0x00004000
            15, c.arg_offset, 0x00, 0x00, // push2b local bp+arg_offset
            53,                         // store
            63                          // return
        };
        code.insert(code.end(), func.begin(), func.end());
        auto data = fileWithCode(code);
        data[8] = c.flags;
        RecordingHal hal;
        lava::Vm vm(hal);
        expect(vm.load(data.data(), data.size()), "wide frame fixture rejected");
        runUntilStopped(vm);
        expect(vm.status() == lava::VmStatus::kFinished, "wide frame program did not finish");
        expect(vm.dataMemory()[0x4000] == 42,
               "argument not copied at bp+" + std::to_string(c.arg_offset));
    }
}

void testIdxPostIncrement() {
    // LavaXVM cal_idx(): post-increment pushes the old value but must store
    // the incremented one; pre-increment pushes and stores the new value.
    struct Case {
        uint8_t flags;
        uint8_t tag;
        int32_t pushed;
    } cases[] = {{0x00, 0x42, 0}, {0x00, 0x02, 1}, {0x10, 0x42, 0}, {0x10, 0x02, 1}};
    for (const Case& c : cases) {
        std::vector<uint8_t> code = {
            2, 0x10, 0x20, // push_int 0x2010 (destination for the result)
            2, 0x00, 0x20, // push_int 0x2000 (cal_idx target)
            112, c.tag,    // cal_idx word, post/pre increment
            53,            // store the pushed value at 0x2010
            64
        };
        auto data = fileWithCode(code);
        data[8] = c.flags;
        RecordingHal hal;
        lava::Vm vm(hal);
        expect(vm.load(data.data(), data.size()), "idx fixture rejected");
        runUntilStopped(vm);
        expect(vm.status() == lava::VmStatus::kFinished, "idx program did not finish");
        expect(vm.dataMemory()[0x2000] == 1, "cal_idx did not store the incremented value");
        expect(vm.dataMemory()[0x2010] == c.pushed, "cal_idx pushed the wrong value");
    }
}

void testWideMemoryLimit() {
    RecordingHal hal;
    auto data = fileWithCode({64});
    data[8] = 0x10;
    hal.free_memory = 40000; // leaves less than kMinDataSizeWide after reserve
    lava::Vm vm(hal);
    expect(!vm.load(data.data(), data.size()), "wide load accepted with tiny memory");
    expect(vm.status() == lava::VmStatus::kError, "wide memory failure not reported");

    hal.free_memory = 200000;
    lava::Vm vm2(hal);
    expect(vm2.load(data.data(), data.size()), "wide load rejected with enough memory");
    expect(vm2.dataSize() == 200000 - 32768, "wide data size not derived from free memory");

    // The launcher uses a fixed small data area, so the large-screen
    // 320x240 menu can still load after repeated game transitions have
    // fragmented the heap below the normal wide reserve.
    hal.free_memory = 40000;
    lava::Vm vmMenu(hal);
    vmMenu.setMenuLoad(true);
    expect(vmMenu.load(data.data(), data.size()), "menu profile rejected with 40K free");
    expect(vmMenu.dataSize() == 24576, "menu data area should be fixed at 24K");

    hal.free_memory = 20000;
    lava::Vm vmMenu2(hal);
    vmMenu2.setMenuLoad(true);
    expect(!vmMenu2.load(data.data(), data.size()), "menu profile accepted with tiny memory");

    hal.free_memory = 1000;
    auto data16 = fileWithCode({64});
    lava::Vm vm3(hal);
    expect(!vm3.load(data16.data(), data16.size()), "16-bit load accepted with tiny memory");
    expect(vm3.status() == lava::VmStatus::kError, "16-bit memory failure not reported");
}

void testFlmDecodeWide() {
    // FLM stream above 64K. Type 1 (delta/RLE): 3 zero bytes, 2 repeats of
    // 0x11, one literal 0x22.
    std::vector<uint8_t> code = {
        0x41, 0x00, 0x00, 0x01, 0x07, 0x00, // init dest 0x010000 len 7
        0x07, 0x20, 0x03, 0xC2, 0x11, 0x81, 0x22, // type 1 stream
        3, 0xC0, 0x00, 0x01, 0x00, // push4b result destination 0x0100C0
        3, 0x00, 0x00, 0x01, 0x00, // push4b source 0x010000
        3, 0x80, 0x00, 0x01, 0x00, // push4b object 0x010080
        2, 15, 0,                  // push_int 15 (FlmDecode)
        211,                       // system
        53,                        // store result (source address)
        64
    };
    auto data = fileWithCode(code);
    data[8] = 0x10;
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "wide flm fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "wide flm program did not finish");
    const uint8_t expected[] = {0x00, 0x00, 0x00, 0x11, 0x11, 0x22};
    for (size_t i = 0; i < sizeof expected; ++i) {
        expect(vm.dataMemory()[0x10080 + i] == expected[i], "flm type 1 byte mismatch");
    }
    expect(vm.dataMemory()[0x100C0] == 0x00 && vm.dataMemory()[0x100C1] == 0x00 &&
               vm.dataMemory()[0x100C2] == 0x01 && vm.dataMemory()[0x100C3] == 0x00,
           "flm result is not the 24-bit source address");

    // Type 0 raw copy: header 0x0005, three literal bytes.
    std::vector<uint8_t> raw = {
        0x41, 0x00, 0x00, 0x01, 0x05, 0x00,
        0x05, 0x00, 0xAA, 0xBB, 0xCC,
        3, 0x00, 0x00, 0x01, 0x00,
        3, 0x90, 0x00, 0x01, 0x00,
        2, 15, 0, 211, 64
    };
    auto rawData = fileWithCode(raw);
    rawData[8] = 0x80;
    RecordingHal rawHal;
    lava::Vm rawVm(rawHal);
    expect(rawVm.load(rawData.data(), rawData.size()), "wide flm raw fixture rejected");
    runUntilStopped(rawVm);
    expect(rawVm.status() == lava::VmStatus::kFinished, "wide flm raw did not finish");
    expect(rawVm.dataMemory()[0x10090] == 0xAA && rawVm.dataMemory()[0x10091] == 0xBB &&
               rawVm.dataMemory()[0x10092] == 0xCC,
           "flm type 0 copy mismatch");
}

void testPy2gbWide() {
    // "a" -> seven GB2312 candidates; the output buffer and result live above
    // 64K. Sum for "a" is 7, so result = 7 | (7 << 16).
    std::vector<uint8_t> code = {
        0x41, 0x40, 0x00, 0x01, 0x02, 0x00, 'a', 0x00, // init "a" at 0x010040
        3, 0xC0, 0x00, 0x01, 0x00, // result destination
        2, 0x00, 0x00,             // position 0
        3, 0x40, 0x00, 0x01, 0x00, // source
        3, 0x80, 0x00, 0x01, 0x00, // object
        2, 20, 0,                  // PY2GB
        211, 53, 64
    };
    auto data = fileWithCode(code);
    data[8] = 0x10;
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "wide py2gb fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "wide py2gb program did not finish");
    const uint8_t expected[] = {0xb0, 0xa2, 0xb0, 0xa1, 0xeb, 0xe7, 0xef,
                                0xb9, 0xdf, 0xb9, 0xe0, 0xc4, 0xba, 0xc7};
    for (size_t i = 0; i < sizeof expected; ++i) {
        expect(vm.dataMemory()[0x10080 + i] == expected[i], "py2gb candidate mismatch");
    }
    expect(vm.dataMemory()[0x10080 + sizeof expected] == 0, "py2gb output not terminated");
    expect(vm.dataMemory()[0x100C0] == 0x07 && vm.dataMemory()[0x100C1] == 0x00 &&
               vm.dataMemory()[0x100C2] == 0x07 && vm.dataMemory()[0x100C3] == 0x00,
           "py2gb result word mismatch");

    // Unknown pinyin: 0xFFFFFFFF and the destination stays untouched.
    std::vector<uint8_t> bad = {
        0x41, 0x40, 0x00, 0x01, 0x07, 0x00, 'z', 'z', 'z', 'z', 'z', 'z', 0x00,
        0x41, 0x80, 0x00, 0x01, 0x02, 0x00, 0xAA, 0xAA, // prefill output
        3, 0xC0, 0x00, 0x01, 0x00,
        2, 0x00, 0x00,
        3, 0x40, 0x00, 0x01, 0x00,
        3, 0x80, 0x00, 0x01, 0x00,
        2, 20, 0, 211, 53, 64
    };
    auto badData = fileWithCode(bad);
    badData[8] = 0x80;
    RecordingHal badHal;
    lava::Vm badVm(badHal);
    expect(badVm.load(badData.data(), badData.size()), "wide py2gb bad fixture rejected");
    runUntilStopped(badVm);
    expect(badVm.status() == lava::VmStatus::kFinished, "wide py2gb bad did not finish");
    expect(badVm.dataMemory()[0x10080] == 0xAA && badVm.dataMemory()[0x10081] == 0xAA,
           "py2gb touched the output for an unknown pinyin");
    expect(badVm.dataMemory()[0x100C0] == 0xFF && badVm.dataMemory()[0x100C1] == 0xFF &&
               badVm.dataMemory()[0x100C2] == 0xFF && badVm.dataMemory()[0x100C3] == 0xFF,
           "py2gb did not return the invalid marker");
}

void testExecWide() {
    // A wide top-level task may spawn a nested program; the child here is a
    // wide build that exits with code 7.
    auto child = fileWithCode({1, 7, 141});
    child[8] = 0x10;
    std::vector<uint8_t> code = {
        3, 0xC0, 0x00, 0x01, 0x00, // destination for the exit code
        13, 'c', 'h', 'i', 'l', 'd', '.', 'l', 'a', 'v', 0, // filename
        1, 0, // command line pointer 0 (empty)
        1, 0, // attributes 0
        208,  // exec
        53,   // store exit code
        64
    };
    auto data = fileWithCode(code);
    data[8] = 0x10;
    RecordingHal hal;
    lava::Vm vm(hal);
    vm.addFile("/child.lav", child);
    expect(vm.load(data.data(), data.size()), "wide exec fixture rejected");
    runUntilStopped(vm, 20000);
    expect(vm.status() == lava::VmStatus::kFinished, "wide exec program did not finish");
    expect(vm.dataMemory()[0x100C0] == 7 && vm.dataMemory()[0x100C1] == 0,
           "exec did not return the child exit code");

    // A 16-bit top-level task is refused (LavaXVM rule): exec returns -1 and
    // the child never runs.
    std::vector<uint8_t> small = {
        2, 0x00, 0x30, // destination 0x3000
        13, 'c', 'h', 'i', 'l', 'd', '.', 'l', 'a', 'v', 0,
        1, 0, 1, 0, 208, 53, 64
    };
    auto smallData = fileWithCode(small);
    RecordingHal smallHal;
    lava::Vm smallVm(smallHal);
    smallVm.addFile("/child.lav", child);
    expect(smallVm.load(smallData.data(), smallData.size()), "16-bit exec fixture rejected");
    runUntilStopped(smallVm, 20000);
    expect(smallVm.status() == lava::VmStatus::kFinished, "16-bit exec program did not finish");
    expect(smallVm.dataMemory()[0x3000] == 0xFF && smallVm.dataMemory()[0x3001] == 0xFF,
           "16-bit top-level exec was not refused");
}

void testHostExecSnapshot() {
    // Shell-backed Exec(): the VM suspends instead of spawning an in-VM
    // child. Checkpoint it, unload it (the firmware reuses the RAM), reload
    // the program, restore the state and resume with the child's exit code.
    std::vector<uint8_t> code = {
        3, 0xC0, 0x00, 0x01, 0x00, // destination for the exit code
        13, 'c', 'h', 'i', 'l', 'd', '.', 'l', 'a', 'v', 0,
        1, 0, // command line pointer 0 (empty)
        1, 0, // attributes 0
        208,  // exec
        53,   // store exit code
        64
    };
    auto data = fileWithCode(code);
    data[8] = 0x10; // 32-bit RAM (wide)
    RecordingHal hal;
    lava::Vm vm(hal);
    vm.setHostExec(true);
    expect(vm.load(data.data(), data.size()), "host exec fixture rejected");
    for (int i = 0; i < 100 && vm.status() == lava::VmStatus::kRunning; ++i) {
        vm.step();
    }
    expect(vm.status() == lava::VmStatus::kSuspended,
           "host exec did not suspend the VM");
    expect(vm.hostExecPath() == "/child.lav", "host exec path mismatch");
    expect(vm.hostExecArgs().empty(), "host exec arguments mismatch");

    std::vector<uint8_t> snapshot;
    auto write = [&](const uint8_t* bytes, size_t count) {
        snapshot.insert(snapshot.end(), bytes, bytes + count);
        return true;
    };
    expect(vm.saveState(write), "state checkpoint failed");
    vm.unload();
    expect(vm.load(data.data(), data.size()), "program reload rejected");
    vm.setHostExec(true);
    size_t position = 0;
    auto read = [&](uint8_t* bytes, size_t count) {
        if (position + count > snapshot.size()) return false;
        std::memcpy(bytes, snapshot.data() + position, count);
        position += count;
        return true;
    };
    expect(vm.restoreState(read), "state restore failed");
    expect(vm.resumeHostExec(7), "host exec resume failed");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "restored host exec program did not finish");
    expect(vm.dataMemory()[0x100C0] == 7 && vm.dataMemory()[0x100C1] == 0,
           "host exec resume did not return the child exit code");

    // A snapshot written for a different data-area width is rejected instead
    // of corrupting memory.
    auto narrow = fileWithCode(code); // 16-bit data area (72 KiB window)
    lava::Vm wrong(hal);
    wrong.setHostExec(true);
    expect(wrong.load(narrow.data(), narrow.size()), "wrong-width program rejected");
    size_t wrong_position = 0;
    auto wrong_read = [&](uint8_t* bytes, size_t count) {
        if (wrong_position + count > snapshot.size()) return false;
        std::memcpy(bytes, snapshot.data() + wrong_position, count);
        wrong_position += count;
        return true;
    };
    expect(!wrong.restoreState(wrong_read), "mismatched snapshot was accepted");
    expect(wrong.status() == lava::VmStatus::kError,
           "mismatched snapshot did not stop the VM");
}

void testWideStringArena() {
    RecordingHal hal;
    // TextOut(0, 0, "Wide", 1): the string literal must land in the wide
    // system arena at 0x1c00..0x2000.
    std::vector<uint8_t> code = {1, 0, 1, 0, 13, 'W', 'i', 'd', 'e', 0, 1, 1, 138, 64};
    auto data = fileWithCode(code);
    data[8] = 0x80;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "wide string fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "wide string program did not finish");
    expect(vm.lastStringValue() >= 0x1c00 && vm.lastStringValue() < 0x2000,
           "wide string arena is not at 0x1c00");
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
               hal.events[0].text == "Wide",
           "wide TextOut text mismatch");
}


void testPagedDataStore() {
    // A logically contiguous 32 KiB data area backed by 32 separate 1 KiB
    // frames. The wide string fixture exercises literal copies, TextOut's
    // bounce buffer and reads from multiple pages.
    RecordingHal hal;
    std::vector<uint8_t> code = {1, 0, 1, 0, 13, 'W', 'i', 'd', 'e', 0, 1, 1, 138, 64};
    auto data = fileWithCode(code);
    data[8] = 0x80;
    lava::Vm vm(hal);
    vm.setPagedData(32768, 1024);
    expect(vm.load(data.data(), data.size()), "paged data fixture rejected");
    expect(vm.pagedData(), "paged data mode not active");
    expect(vm.dataSize() == 32768, "paged data size wrong");
    expect(vm.peekData(0x7000) == 0, "paged data did not start zeroed");
    vm.pokeData(0x7000, 0x5a);
    expect(vm.peekData(0x7000) == 0x5a, "paged data write/read failed");
    std::vector<uint8_t> snapshot;
    const auto put = [&](const uint8_t* bytes, size_t count) {
        snapshot.insert(snapshot.end(), bytes, bytes + count);
        return true;
    };
    expect(vm.saveState(put), "paged snapshot save failed");
    vm.unload();
    vm.setPagedData(32768, 1024);
    expect(vm.load(data.data(), data.size()), "paged reload failed");
    size_t position = 0;
    const auto get = [&](uint8_t* bytes, size_t count) {
        if (position + count > snapshot.size()) return false;
        std::memcpy(bytes, snapshot.data() + position, count);
        position += count;
        return true;
    };
    expect(vm.restoreState(get), "paged snapshot restore failed");
    expect(vm.peekData(0x7000) == 0x5a, "paged snapshot lost data byte");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "paged data program did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
               hal.events[0].text == "Wide",
           "paged data TextOut mismatch");
}

void testAutomaticPaging() {
    // The editor profile asks for 36,000 B. A 27,000 B largest block cannot
    // hold it, but 80,000 B total free heap can back nine 4 KiB frames.
    auto wide = fileWithCode({64});
    wide[8] = 0x80;
    RecordingHal hal;
    hal.free_memory = 27000;
    hal.total_free_memory = 80000;
    lava::Vm vm(hal);
    vm.setEditorLoad(true);
    expect(vm.load(wide.data(), wide.size()),
           "editor auto-page rejected: " + vm.error());
    expect(vm.pagedData(), "editor auto-page not active");
    expect(vm.autoPaged(), "editor auto-page flag not set");
    expect(vm.dataSize() == 36000, "editor auto-page size wrong");
    expect(vm.dataPageSize() == 4096, "editor auto-page page size wrong");

    // If the largest block is sufficient, keep the established contiguous
    // allocation and do not page.
    RecordingHal roomy;
    roomy.free_memory = 50000;
    roomy.total_free_memory = 100000;
    lava::Vm contiguous(roomy);
    contiguous.setEditorLoad(true);
    expect(contiguous.load(wide.data(), wide.size()),
           "editor contiguous load rejected");
    expect(!contiguous.pagedData(), "editor paged despite enough contiguous room");

    // Total free heap below data + reserve: preserve the profile failure.
    RecordingHal tight;
    tight.free_memory = 27000;
    tight.total_free_memory = 50000;
    lava::Vm failed(tight);
    failed.setEditorLoad(true);
    expect(!failed.load(wide.data(), wide.size()),
           "editor auto-page accepted with too little total free heap");
    expect(failed.error().find("editor data") != std::string::npos,
           "editor auto-page failure lost the profile message");

    // Generic wide programs use total free heap minus the runtime reserve as
    // the logical budget: 200,000 - 32,768 = 167,232 B, paged because the
    // largest block is only 50,000 B.
    RecordingHal generic;
    generic.free_memory = 50000;
    generic.total_free_memory = 200000;
    lava::Vm genericVm(generic);
    expect(genericVm.load(wide.data(), wide.size()),
           "generic auto-page rejected: " + genericVm.error());
    expect(genericVm.pagedData(), "generic auto-page not active");
    expect(genericVm.autoPaged(), "generic auto-page flag not set");
    expect(genericVm.dataSize() == 200000 - 32768,
           "generic auto-page size wrong");

    // 16-bit programs keep the 72 KiB window and can also page it when the
    // largest block is fragmented.
    auto narrow = fileWithCode({64});
    RecordingHal narrowHal;
    narrowHal.free_memory = 50000;
    narrowHal.total_free_memory = 200000;
    lava::Vm narrowVm(narrowHal);
    expect(narrowVm.load(narrow.data(), narrow.size()),
           "16-bit auto-page rejected: " + narrowVm.error());
    expect(narrowVm.pagedData(), "16-bit auto-page not active");
    expect(narrowVm.dataSize() == 73728, "16-bit auto-page size wrong");

    // The dictionary has a fixed 48 KiB data area. It uses the same
    // contiguous-first / automatic-paging policy without changing the other
    // application profiles.
    RecordingHal dictHal;
    dictHal.free_memory = 40000;
    dictHal.total_free_memory = 100000;
    lava::Vm dictVm(dictHal);
    dictVm.setDictionaryLoad(true);
    expect(dictVm.load(wide.data(), wide.size()),
           "dictionary auto-page rejected: " + dictVm.error());
    expect(dictVm.pagedData(), "dictionary auto-page not active");
    expect(dictVm.autoPaged(), "dictionary auto-page flag not set");
    expect(dictVm.dataSize() == 49152, "dictionary data size wrong");

    RecordingHal dictRoom;
    dictRoom.free_memory = 60000;
    dictRoom.total_free_memory = 100000;
    lava::Vm dictContiguous(dictRoom);
    dictContiguous.setDictionaryLoad(true);
    expect(dictContiguous.load(wide.data(), wide.size()),
           "dictionary contiguous load rejected");
    expect(!dictContiguous.pagedData(), "dictionary paged despite enough room");
    expect(dictContiguous.dataSize() == 49152,
           "dictionary contiguous data size wrong");
}

void testWindowSizes() {
    // LavaXVM Adjust_Window accepts every 160..320 x 80..240 window and
    // setscreen() derives the grid from it (reference formulas).
    struct WindowCase {
        int32_t width;
        int32_t height;
        size_t large_cells;
        size_t small_cells;
        int32_t small_x;
        int32_t small_y;
    };
    const WindowCase cases[] = {
        {160, 80, 100, 156, 2, 1},
        {160, 128, 160, 234, 2, 6},
        {176, 96, 132, 196, 4, 3},
        {320, 240, 600, 936, 4, 3},
    };
    for (const WindowCase& window : cases) {
        for (int32_t mode = 0; mode <= 1; ++mode) {
            auto data = fileWithCode({1, static_cast<uint8_t>(mode), 133,
                                      1, 0, 134, 64});
            data[9] = static_cast<uint8_t>(window.width >> 4);
            data[10] = static_cast<uint8_t>(window.height >> 4);
            RecordingHal hal;
            lava::Vm vm(hal);
            expect(vm.load(data.data(), data.size()),
                   "window " + std::to_string(window.width) + "x" +
                       std::to_string(window.height) + " rejected: " + vm.error());
            runUntilStopped(vm);
            expect(vm.status() == lava::VmStatus::kFinished,
                   "window fixture did not finish: " + vm.error());
            size_t cells = 0;
            int32_t first_x = -1;
            int32_t first_y = -1;
            for (const auto& event : hal.events) {
                if (event.kind != "textcell") continue;
                if (cells == 0) {
                    first_x = event.a;
                    first_y = event.b;
                }
                ++cells;
            }
            const size_t expected = mode ? window.small_cells : window.large_cells;
            expect(cells == expected,
                   "window " + std::to_string(window.width) + "x" +
                       std::to_string(window.height) + " mode " +
                       std::to_string(mode) + " drew " + std::to_string(cells) +
                       " cells, expected " + std::to_string(expected));
            const int32_t expected_x = mode ? window.small_x : 0;
            const int32_t expected_y = mode ? window.small_y : 0;
            expect(first_x == expected_x && first_y == expected_y,
                   "window cell origin mismatch for mode " + std::to_string(mode));
        }
    }
}

void testScreenSizeAllocationFailureRejectsLoad() {
    // A HAL that cannot allocate the window must fail load() cleanly instead
    // of running with mismatched buffers.
    RecordingHal hal;
    hal.refuse_screen_size = true;
    auto data = fileWithCode({64});
    lava::Vm vm(hal);
    expect(!vm.load(data.data(), data.size()),
           "load accepted a window the HAL cannot allocate");
    expect(vm.status() == lava::VmStatus::kError,
           "allocation failure did not set Error");
    expect(vm.error().find("screen buffer") != std::string::npos,
           "allocation failure error text missing");
}

void testOutOfRangeBranch() {
    auto data = fileWithCode({59, 0xff, 0xff, 0xff});
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "branch fixture rejected");
    expect(vm.step() == lava::VmStatus::kError, "out-of-range branch accepted");
}

void testStackUnderflow() {
    auto data = fileWithCode({56, 64});
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "underflow fixture rejected");
    expect(vm.step() == lava::VmStatus::kError, "stack underflow accepted");
}

void testStackOverflow() {
    std::vector<uint8_t> code;
    for (int i = 0; i < 1025; ++i) { code.push_back(1); code.push_back(1); }
    code.push_back(64);
    auto data = fileWithCode(code);
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "overflow fixture rejected");
    runUntilStopped(vm, 3000);
    expect(vm.status() == lava::VmStatus::kError, "stack overflow accepted");
}

void testTruncatedImmediateAndUnknownOpcode() {
    auto truncated = fileWithCode({3, 1, 2});
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(truncated.data(), truncated.size()), "truncated fixture rejected");
    expect(vm.step() == lava::VmStatus::kError, "truncated immediate accepted");

    auto unknown = fileWithCode({0x7f});
    lava::Vm unknownVm(hal);
    expect(unknownVm.load(unknown.data(), unknown.size()), "unknown fixture rejected");
    expect(unknownVm.step() == lava::VmStatus::kError, "unknown opcode accepted");
    expect(unknownVm.step() == lava::VmStatus::kError, "Error state resumed");
}

void testHelloProgram() {
    auto data = readBinary("examples/hello.lav");
    expect(data.size() > 16, "hello.lav could not be read");
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "hello.lav rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kWaitingForKey, "hello did not wait for input");
    expect(hal.events.size() == 5, "hello emitted wrong render call count");
    expect(hal.events[0].kind == "text" && hal.events[0].a == 18 && hal.events[0].b == 8 &&
           hal.events[0].text == "LAVA VM" && hal.events[0].mode == 1,
           "first TextOut arguments mismatch");
    expect(hal.events[1].kind == "text" && hal.events[1].a == 18 && hal.events[1].b == 24 &&
           hal.events[1].text == "Cardputer ADV" && hal.events[1].mode == 1,
           "second TextOut arguments mismatch");
    expect(hal.events[2].kind == "line" && hal.events[2].a == 0 && hal.events[2].b == 0 &&
           hal.events[2].c == 159 && hal.events[2].d == 79 && hal.events[2].mode == 65,
           "first Line arguments mismatch");
    expect(hal.events[3].kind == "line" && hal.events[3].a == 0 && hal.events[3].b == 79 &&
           hal.events[3].c == 159 && hal.events[3].d == 0 && hal.events[3].mode == 65,
           "second Line arguments mismatch");
    expect(hal.events[4].kind == "refresh", "Refresh missing");
    expect(vm.injectKey(27), "waiting VM rejected key");
    expect(vm.status() == lava::VmStatus::kRunning, "key did not resume VM");
    expect(vm.step() == lava::VmStatus::kFinished, "Exit did not finish after key");
    expect(!vm.injectKey(27), "finished VM accepted another key");
}

void testUnterminatedString() {
    auto data = fileWithCode({13, 'A'});
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "string fixture rejected");
    expect(vm.step() == lava::VmStatus::kError, "unterminated string accepted");
    expect(vm.error().find("string") != std::string::npos, "wrong unterminated string error");
}

void testStrcpyDestinationOverflow() {
    // 9000-byte string copied to 0xFFFF overflows the 0x12000-byte data area.
    std::vector<uint8_t> code = {0x41, 0x00, 0x02, 0x28, 0x23}; // dest 0x0200, len 9000
    code.insert(code.end(), 8999, 'A');
    code.push_back(0);
    code.insert(code.end(), {2, 0xff, 0xff, 2, 0x00, 0x02, 131, 64});
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "strcpy overflow fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kError, "strcpy overflow accepted");
    expect(vm.error().find("strcpy") != std::string::npos, "wrong strcpy overflow error");
}

void testSystemCallStackUnderflow() {
    auto data = fileWithCode({138});
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "system call fixture rejected");
    expect(vm.step() == lava::VmStatus::kError, "TextOut stack underflow accepted");
    expect(vm.error().find("stack") != std::string::npos, "wrong system call stack error");
}

void testInjectKeyRequiresWaiting() {
    auto data = fileWithCode({64});
    RecordingHal hal; lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "key state fixture rejected");
    expect(!vm.injectKey(1), "running VM accepted key before Getchar");
}

void testLargeCoordinatesPreserved() {
    // TextOut(65536, 0, "A", 1)
    auto text = fileWithCode({3, 0x00, 0x00, 0x01, 0x00, 1, 0, 13, 'A', 0, 1, 1, 138, 64});
    RecordingHal textHal;
    lava::Vm textVm(textHal);
    expect(textVm.load(text.data(), text.size()), "large TextOut fixture rejected");
    runUntilStopped(textVm);
    expect(textVm.status() == lava::VmStatus::kFinished, "large TextOut did not finish");
    expect(textHal.events.size() == 1 && textHal.events[0].kind == "text",
           "large TextOut emitted no text");
    expect(textHal.events[0].a == 65536 && textHal.events[0].b == 0,
           "large TextOut coordinate was narrowed");

    // Line(65536, 0, 1, 1, 1)
    auto line = fileWithCode({3, 0x00, 0x00, 0x01, 0x00, 1, 0, 1, 1, 1, 1, 1, 1, 150, 64});
    RecordingHal lineHal;
    lava::Vm lineVm(lineHal);
    expect(lineVm.load(line.data(), line.size()), "large Line fixture rejected");
    runUntilStopped(lineVm);
    expect(lineVm.status() == lava::VmStatus::kFinished,
           "large Line did not finish: " + lineVm.error());
    expect(lineHal.events.size() == 1 && lineHal.events[0].kind == "line",
           "large Line emitted no line");
    expect(lineHal.events[0].a == 65536 && lineHal.events[0].c == 1,
           "large Line coordinate was narrowed");
}

void testDrawingModeBits() {
    // Mode low bits: 0 background, 1 foreground, 2 invert. LavaXVM's
    // point/line/circle/ellipse family flips bit 64, so the HAL receives
    // mode ^ 64 (set = visible buffer).
    for (const int mode : {2, 65}) {
        auto data = fileWithCode({1, 0, 1, 0, 1, 1, 1, 1, 1, static_cast<uint8_t>(mode), 150, 64});
        RecordingHal hal;
        lava::Vm vm(hal);
        expect(vm.load(data.data(), data.size()), "line mode fixture rejected");
        runUntilStopped(vm);
        expect(vm.status() == lava::VmStatus::kFinished,
               "line mode " + std::to_string(mode) + " rejected: " + vm.error());
        expect(hal.events.size() == 1 && hal.events[0].kind == "line" &&
               hal.events[0].mode == (mode ^ 64),
               "line mode not passed through");
    }

    auto textMode0 = fileWithCode({1, 0, 1, 0, 13, 'A', 0, 1, 0, 138, 64});
    RecordingHal textHal;
    lava::Vm textVm(textHal);
    expect(textVm.load(textMode0.data(), textMode0.size()), "text mode fixture rejected");
    runUntilStopped(textVm);
    expect(textVm.status() == lava::VmStatus::kFinished,
           "TextOut mode 0 rejected: " + textVm.error());
    expect(textHal.events.size() == 1 && textHal.events[0].kind == "text" &&
           textHal.events[0].text == "A",
           "TextOut mode 0 did not draw");
}

void testZeroHeaderDefaults() {
    std::vector<uint8_t> data(16, 0);
    data[0] = 'L'; data[1] = 'A'; data[2] = 'V'; data[3] = 0x12;
    data.push_back(64);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "zero header rejected");
    expect(vm.step() == lava::VmStatus::kFinished, "zero header did not run");
}

void testInitBlockCopiesData() {
    // 0x41 dest=0x0100 len=4 "ABC\0", then TextOut(0,0,0x0100,1)
    std::vector<uint8_t> code = {
        0x41, 0x00, 0x01, 0x04, 0x00, 'A', 'B', 'C', 0,
        1, 0, 1, 0, 2, 0x00, 0x01, 1, 1, 138, 64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "init fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "init fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].text == "ABC",
           "init block did not copy data");
}

void testFunctionCallAndReturn() {
    std::vector<uint8_t> code = {
        60, 0x00, 0x01,        // base 0x0100
        61, 0x18, 0x00, 0x00,  // call 0x18
        64,                    // end
        62, 0x00, 0x00, 0x00,  // function, no args
        63,                    // return
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "function fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "function did not return: " + vm.error());
}

void testStrcpyAndTaggedPointer() {
    std::vector<uint8_t> code = {
        0x41, 0x00, 0x02, 0x04, 0x00, 'A', 'B', 'C', 0,
        2, 0x00, 0x03,       // push dest 0x0300
        2, 0x00, 0x02,       // push src 0x0200
        131,                  // strcpy
        1, 0, 1, 0,          // TextOut x=0,y=0
        2, 0x00, 0x03,       // pointer 0x0300
        1, 1, 138, 64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "strcpy fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "strcpy did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].text == "ABC", "strcpy result mismatch");
}

void testVariableReads() {
    std::vector<uint8_t> code = {
        0x41, 0x00, 0x02, 0x02, 0x00, 0x34, 0x12,
        5, 0x00, 0x02,        // push2 global var 0x0200 -> 0x1234
        1, 0,                 // y=0
        13, 'A', 0,
        1, 1, 138, 64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "variable fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished, "variable fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].a == 0x1234, "global variable read failed");
}

void testArithmeticAndComparison() {
    auto add = fileWithCode({1, 5, 1, 3, 33, 1, 0, 13, 'A', 0, 1, 1, 138, 64});
    RecordingHal addHal;
    lava::Vm addVm(addHal);
    expect(addVm.load(add.data(), add.size()), "add fixture rejected");
    runUntilStopped(addVm);
    expect(addVm.status() == lava::VmStatus::kFinished, "add did not finish: " + addVm.error());
    expect(addHal.events.size() == 1 && addHal.events[0].a == 8, "add result wrong");

    auto compare = fileWithCode({1, 5, 76, 5, 0, 1, 0, 13, 'A', 0, 1, 1, 138, 64});
    RecordingHal compareHal;
    lava::Vm compareVm(compareHal);
    expect(compareVm.load(compare.data(), compare.size()), "compare fixture rejected");
    runUntilStopped(compareVm);
    expect(compareVm.status() == lava::VmStatus::kFinished,
           "compare did not finish: " + compareVm.error());
    expect(compareHal.events.size() == 1 && compareHal.events[0].a == -1,
           "immediate compare result wrong");
}

void testRectangleSyscalls() {
    auto data = fileWithCode({
        1, 1, 1, 2, 1, 3, 1, 4, 1, 1, 139,
        1, 1, 1, 2, 1, 3, 1, 4, 1, 1, 140,
        1, 65, 198,
        142, 64,
    });
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "rectangle fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "rectangle fixture did not finish: " + vm.error());
    expect(hal.events.size() == 3, "rectangle fixture emitted wrong calls");
    expect(hal.events[0].kind == "fill" && hal.events[0].a == 1 &&
           hal.events[0].b == 2 && hal.events[0].c == 3 && hal.events[0].d == 4,
           "block arguments wrong");
    expect(hal.events[1].kind == "rect" && hal.events[1].a == 1 &&
           hal.events[1].b == 2 && hal.events[1].c == 3 && hal.events[1].d == 4,
           "rectangle arguments wrong");
    expect(hal.events[2].kind == "clear", "clearscreen missing");
}

void testLeaAndStore() {
    std::vector<uint8_t> code = {
        1, 0,                 // offset 0
        10, 0x00, 0x02,       // lea byte address 0x0200
        1, 65,                // value 'A'
        53,                   // store byte
        56,                   // discard stored value
        1, 0, 1, 0,           // TextOut x=0,y=0
        2, 0x00, 0x02,        // pointer 0x0200
        1, 1, 138, 64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "lea fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "lea fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].text == "A",
           "lea/store result wrong");
}

void testHeldKeySatisfiesGetchar() {
    // Getchar; compare with 'A'; TextOut(x=result, y=0, "A", 1); End.
    // The x coordinate proves the value delivered was exactly 65.
    std::vector<uint8_t> code = {
        129,              // Getchar
        76, 65, 0,        // compare == 65
        1, 0,             // y = 0
        13, 'A', 0,       // string "A"
        1, 1, 138,        // mode 1, TextOut
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "held key fixture rejected");
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "held key did not satisfy Getchar: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
           hal.events[0].a == -1,
           "Getchar did not deliver the held key");
}

void testUnreadPendingKeyIsNotOverwritten() {
    // LavaXVM's host loop latches lav_key only while it is < 0x80
    // (`if (lav_key<128)`), so a second key-down while the first event is
    // still unread does not replace it. Getchar must deliver 65, not 66.
    std::vector<uint8_t> code = {
        129,              // Getchar
        76, 65, 0,        // compare == 65
        1, 0,             // y = 0
        13, 'A', 0,       // string "A"
        1, 1, 138,        // mode 1, TextOut
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "pending overwrite fixture rejected");
    vm.setHeldKeys({65});
    vm.setHeldKeys({65, 66}); // second press while 65 is still unread
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "pending overwrite fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
           hal.events[0].a == -1,
           "an unread pending key was overwritten by a later press");
}

void testReleasedKeyStillDeliversPending() {
    // LavaXVM keeps lav_key until it is consumed (or ReleaseKey clears it);
    // a key-up event alone does not discard the pending key.
    std::vector<uint8_t> code = {129, 64};
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "released key fixture rejected");
    vm.setHeldKeys({65});
    vm.setHeldKeys({});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "pressed-then-released key should remain pending");
}

void testConsumedKeyIsNotDeliveredTwice() {
    std::vector<uint8_t> code = {129, 129, 64};
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "consumed key fixture rejected");
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "held key satisfied a second Getchar without releasekey");
}

void testReleaseKeyRearmsHeldKey() {
    // LavaXVM releasekey clears lav_key and cur_keyb. The next input poll
    // compares that cleared state with the physical keyboard, so a key that
    // is still held is latched again as a fresh key-down. This is what makes
    // programs with two Getchar calls per screen (biorhythm's date editor)
    // accept one press per digit.
    std::vector<uint8_t> code = {
        129,              // first Getchar consumes 'A'
        1, 0x80, 198,     // releasekey(0x80)
        129,              // second Getchar
        76, 65, 0,        // compare == 65
        1, 0,             // y = 0
        13, 'A', 0,       // string "A"
        1, 1, 138,        // mode 1, TextOut
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "releasekey fixture rejected");
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "releasekey fixture did not reach the second Getchar");
    // The same physical key is still held; the next poll re-latches it.
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "re-latched held key did not satisfy Getchar: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
           hal.events[0].a == -1,
           "re-latched Getchar delivered the wrong key");
    expect(vm.keyState(65) == 2, "re-latched key was not consumed");
}

void testFileSyscallsWithoutStorage() {
    // fopen("/x","r") with no filesystem returns 0; compare to 0 and render.
    std::vector<uint8_t> code = {
        13, '/', 'x', 0,      // filename
        13, 'r', 0,           // mode
        174,                  // fopen
        76, 0, 0,             // compare with 0
        1, 0,                 // y = 0
        13, 'A', 0,           // string
        1, 1, 138,            // TextOut
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "fopen fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "fopen fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
           hal.events[0].a == -1,
           "fopen did not return 0");
}

void testFileCloseReadWriteStubs() {
    // fclose(0); fread(addr,count,0); fwrite(addr,count,0) all return/tolerate 0.
    std::vector<uint8_t> code = {
        1, 0, 175,            // fclose(0)
        2, 0x00, 0x02,        // buffer address
        1, 1,                 // element size (ignored)
        1, 4,                 // count
        1, 0,                 // file id
        176,                  // fread -> 0
        76, 0, 0,             // compare with 0
        1, 0, 13, 'A', 0, 1, 1, 138,
        2, 0x00, 0x02, 1, 1, 1, 4, 1, 0, 177, // fwrite -> 0
        76, 0, 0,
        1, 0, 13, 'B', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "file stub fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "file stub fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2 && hal.events[0].a == -1 && hal.events[1].a == -1,
           "file stubs did not return 0");
}

void testFileSeekTellAndByteIo() {
    // fseek/ftell/feof/rewind/getc/putc with no filesystem; LavaXVM returns
    // -1 for an invalid handle from every one of them.
    std::vector<uint8_t> code = {
        1, 0, 1, 4, 1, 0, 178,        // fseek(id=0, offset=4, base=0) -> -1
        76, 0xff, 0xff, 1, 0, 13, 'A', 0, 1, 1, 138,
        1, 0, 179,                    // ftell(0) -> -1
        76, 0xff, 0xff, 1, 0, 13, 'B', 0, 1, 1, 138,
        1, 0, 180,                    // feof(0) -> -1
        76, 0xff, 0xff, 1, 0, 13, 'C', 0, 1, 1, 138,
        1, 0, 181,                    // rewind(0)
        1, 0, 182,                    // getc(0) -> -1
        76, 0xff, 0xff, 1, 0, 13, 'D', 0, 1, 1, 138,
        1, 'A', 1, 0, 183,            // putc('A', 0) -> -1
        76, 0xff, 0xff, 1, 0, 13, 'E', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "file seek fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "file seek fixture did not finish: " + vm.error());
    expect(hal.events.size() == 5, "file seek fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "file seek result not -1");
    }
}

void testReleaseKeyKeepsOpenFiles() {
    // releasekey(0x80) in MyGVM clears only the key table. An open file must
    // stay usable: Shenzhou keeps GameSource.dat open across menu screens.
    std::vector<uint8_t> code = {
        3, 0xf0, 0x03, 0x01, 0x00,          // tagged byte address 0x03F0
        13, '/', 'd', 'a', 't', 'a', 0,
        13, 'r', 0, 174, 53, 56,            // fopen, store handle
        2, 0x00, 0x03, 1, 1, 1, 3, 4, 0xf0, 0x03, 176,  // fread 3 bytes
        76, 3, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        1, 0x80, 198,                       // releasekey(0x80)
        4, 0xf0, 0x03, 1, 0, 1, 0, 178,     // fseek(handle, 0, 0) -> 0 (new pos)
        76, 0, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        2, 0x10, 0x03, 1, 1, 1, 1, 4, 0xf0, 0x03, 176,  // fread 1 byte
        76, 1, 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        4, 0x10, 0x03, 76, 65, 0, 1, 0, 13, 'D', 0, 1, 1, 138,
        4, 0xf0, 0x03, 175,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    const uint8_t payload[] = {'A', 2, 3};
    vm.addReadOnlyFile("/data", payload, sizeof payload);
    expect(vm.load(data.data(), data.size()), "releasekey file fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "releasekey file fixture did not finish: " + vm.error());
    expect(hal.events.size() == 4, "releasekey file fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "releasekey closed an open file");
    }
}

void testFileBackendWritesRealFiles() {
    // With a FileBackend installed, the file syscalls go to the backend (the
    // SD card on the device) instead of the in-memory virtual filesystem.
    struct MemoryBackend final : lava::FileBackend {
        struct OpenFile {
            std::string path;
            size_t position = 0;
            bool readable = false;
            bool writable = false;
            bool active = false;
        };
        std::map<std::string, std::vector<uint8_t>> files;
        std::array<OpenFile, 4> open_files{};
        OpenFile& at(int32_t handle) {
            static OpenFile invalid;
            if (handle <= 0 || handle > 4) return invalid;
            return open_files[static_cast<size_t>(handle - 1)];
        }
        int32_t open(const std::string& path, const std::string& mode) override {
            const char first = mode.empty() ? 'r' : mode[0];
            const bool plus = mode.find('+') != std::string::npos;
            const bool readable = first == 'r' || plus;
            const bool writable = first == 'w' || first == 'a' || plus;
            if (first == 'r' && files.find(path) == files.end()) return 0;
            for (size_t i = 0; i < open_files.size(); ++i) {
                if (open_files[i].active) continue;
                if (first == 'w') files[path].clear();
                open_files[i].path = path;
                open_files[i].position = first == 'a' ? files[path].size() : 0;
                open_files[i].readable = readable;
                open_files[i].writable = writable;
                open_files[i].active = true;
                return static_cast<int32_t>(i) + 1;
            }
            return 0;
        }
        int32_t read(int32_t handle, uint8_t* out, size_t count) override {
            OpenFile& file = at(handle);
            auto found = files.find(file.path);
            if (!file.active || !file.readable || found == files.end()) return -1;
            const size_t available = found->second.size() - file.position;
            const size_t amount = count < available ? count : available;
            std::memcpy(out, found->second.data() + file.position, amount);
            file.position += amount;
            return static_cast<int32_t>(amount);
        }
        int32_t write(int32_t handle, const uint8_t* in, size_t count) override {
            OpenFile& file = at(handle);
            if (!file.active || !file.writable) return -1;
            std::vector<uint8_t>& data = files[file.path];
            if (file.position + count > data.size()) data.resize(file.position + count);
            std::memcpy(data.data() + file.position, in, count);
            file.position += count;
            return static_cast<int32_t>(count);
        }
        int32_t seek(int32_t handle, int32_t offset, int32_t whence) override {
            OpenFile& file = at(handle);
            if (!file.active || whence < 0 || whence > 2) return -1;
            const int32_t size = static_cast<int32_t>(files[file.path].size());
            int64_t target = offset;
            if (whence == 1) target += static_cast<int64_t>(file.position);
            else if (whence == 2) target += size;
            if (target < 0 || target > size) return -1;
            file.position = static_cast<size_t>(target);
            return static_cast<int32_t>(target);
        }
        int32_t tell(int32_t handle) override {
            OpenFile& file = at(handle);
            return file.active ? static_cast<int32_t>(file.position) : -1;
        }
        bool eof(int32_t handle) override {
            OpenFile& file = at(handle);
            return !file.active || file.position >= files[file.path].size();
        }
        void close(int32_t handle) override { at(handle).active = false; }
    };
    std::vector<uint8_t> code = {
        3, 0x00, 0x03, 0x01, 0x00,          // tagged byte address 0x0300
        13, '/', 'x', 0,
        13, 'w', 'b', 0,
        174, 53, 56,                        // fopen("wb"), store handle
        13, 'A', 0,                         // fwrite("A", 1, 1, handle)
        1, 1, 1, 1,
        4, 0x00, 0x03, 177, 56,
        4, 0x00, 0x03, 175,                 // fclose
        3, 0x00, 0x03, 0x01, 0x00,
        13, '/', 'x', 0,
        13, 'r', 'b', 0,
        174, 53, 56,                        // fopen("rb")
        2, 0x20, 0x03, 1, 1, 1, 1, 4, 0x00, 0x03, 176, // fread(0x0320,1,1)
        4, 0x20, 0x03, 76, 'A', 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        4, 0x00, 0x03, 175,                 // fclose
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    MemoryBackend backend;
    vm.setFileBackend(&backend);
    expect(vm.load(data.data(), data.size()), "backend fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "backend fixture did not finish: " + vm.error());
    expect(backend.files.count("/x") == 1 && backend.files["/x"].size() == 1 &&
               backend.files["/x"][0] == 'A',
           "backend did not receive the fwrite data");
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
               hal.events[0].a == -1,
           "backend fread did not return the written byte");
}

void testSeekReturnsNewPosition() {
    // LavaXVM c_fseek returns the new position and rejects positions past EOF.
    std::vector<uint8_t> code = {
        3, 0x00, 0x04, 0x01, 0x00,          // tagged byte 0x0400
        13, '/', 's', 'e', 'e', 'k', 0,
        13, 'r', 0, 174, 53, 56,            // fopen, store handle
        4, 0x00, 0x04, 1, 2, 1, 0, 178,     // fseek(SET 2) -> 2
        76, 2, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        4, 0x00, 0x04, 1, 0, 1, 1, 178,     // fseek(CUR 0) -> 2
        76, 2, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        4, 0x00, 0x04, 1, 5, 1, 2, 178,     // fseek(END +5) -> -1
        76, 0xff, 0xff, 1, 0, 13, 'C', 0, 1, 1, 138,
        4, 0x00, 0x04, 179,                 // ftell -> 2
        76, 2, 0, 1, 0, 13, 'D', 0, 1, 1, 138,
        4, 0x00, 0x04, 1, 4, 1, 0, 178,     // fseek(SET 4) -> 4 (EOF)
        76, 4, 0, 1, 0, 13, 'E', 0, 1, 1, 138,
        4, 0x00, 0x04, 180,                 // feof -> -1
        76, 0xff, 0xff, 1, 0, 13, 'F', 0, 1, 1, 138,
        2, 0x00, 0x03, 1, 1, 1, 1, 4, 0x00, 0x04, 176,  // fread at EOF -> 0
        76, 0, 0, 1, 0, 13, 'G', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    const uint8_t payload[] = {1, 2, 3, 4};
    vm.addReadOnlyFile("/seek", payload, sizeof payload);
    expect(vm.load(data.data(), data.size()), "fseek fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "fseek fixture did not finish: " + vm.error());
    expect(hal.events.size() == 7, "fseek fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1,
               std::string("fseek expectation failed for ") + event.text);
    }
}

void testVirtualFileLargeRead() {
    // Shenzhou's load path: fopen, fseek(0), fread(0x441B, 1, 2000).
    std::vector<uint8_t> code = {
        3, 0x00, 0x03, 0x01, 0x00,          // tagged byte 0x0300
        13, '/', 'b', 'i', 'g', 0,
        13, 'r', 0, 174, 53, 56,            // fopen, store handle, discard
        2, 0x1b, 0x44, 1, 1, 2, 0xd0, 0x07, // fread(dest=0x441B, 1, 2000, id)
        4, 0x00, 0x03,
        176,                                // fread
        76, 0xd0, 0x07, 1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    std::vector<uint8_t> payload(4000);
    for (size_t i = 0; i < payload.size(); ++i) payload[i] = static_cast<uint8_t>(i & 0xff);
    vm.addFile("/big", payload);
    expect(vm.load(data.data(), data.size()), "large read fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "large read fixture did not finish: " + vm.error());
    std::cout << "DEBUG events=" << hal.events.size();
    for (auto& e : hal.events) std::cout << " [" << e.kind << " a=" << e.a << "]";
    std::cout << " status=" << (int)vm.status() << " err=" << vm.error() << std::endl;
    expect(hal.events.size() == 1 && hal.events[0].a == -1,
           "fread of 2000 bytes did not return 2000");
    const uint8_t* memory = vm.dataMemory();
    for (size_t i = 0; i < 2000; ++i) {
        expect(memory[0x441b + i] == static_cast<uint8_t>(i & 0xff),
               "fread did not copy the file into 0x441B");
    }
}

void testRepeatedHelperCallArguments() {
    // Two calls to the same text helper must each receive their own string
    // argument (Shenzhou draws the player name and the message this way).
    // Main: helper(5,5,"AAA",1); helper(11,5,"BBB",1); End.
    std::vector<uint8_t> code = {
        1, 5, 1, 5, 13, 'A', 'A', 'A', 0, 1, 1,
        61, 0, 0, 0,                       // CALL helper at code index 11
        1, 11, 1, 5, 13, 'B', 'B', 'B', 0, 1, 1,
        61, 0, 0, 0,                       // CALL helper at code index 26
        64,
        // helper at file offset 47: FUNC frame 0x20, 4 args;
        // TextOut(local5, local9, local0D, local11).
        62, 0x20, 0x00, 4,
        15, 5, 0, 15, 9, 0, 15, 0x0D, 0, 15, 0x11, 0,
        138,
        63,
    };
    const uint32_t helper_address = 47;
    setTarget(code, 12, helper_address);
    setTarget(code, 27, helper_address);
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "helper fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "helper fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2, "helper fixture emitted wrong calls");
    expect(hal.events[0].kind == "text" && hal.events[0].text == "AAA" &&
           hal.events[0].a == 5 && hal.events[0].b == 5,
           "first helper call arguments wrong");
    expect(hal.events[1].kind == "text" && hal.events[1].text == "BBB" &&
           hal.events[1].a == 11 && hal.events[1].b == 5,
           "second helper call kept stale arguments");
}

void testWordLocalStringPointer() {
    // Shenzhou stores the STRING pointer (string buffer is at 0xEA60+) in a
    // 2-byte local and reads it back with PUSH2LV. The signed 16-bit load
    // sign-extends it to 0xFFFFxxxx; that must stay a plain pointer instead of
    // being treated as a frame-local tag (which produced garbage messages).
    std::vector<uint8_t> code = {
        3, 0x10, 0x00, 0x82, 0x00,   // tagged word local 0x10 (address)
        13, 'A', 'B', 0,             // STRING pushes the buffer pointer
        53, 56,                      // store pointer into local 0x10
        1, 5, 1, 5,
        15, 0x10, 0x00,              // PUSH2LV 0x10 (sign-extended pointer)
        1, 1,
        138,                         // TextOut(5, 5, ptr, 1)
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "word-local pointer fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "word-local pointer fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
           hal.events[0].text == "AB" && hal.events[0].a == 5 &&
           hal.events[0].b == 5,
           "sign-extended word-local pointer was misresolved");
}

void testTextLayerPutcharPrintfUpdate() {
    // SetScreen(0) -> clear; putchar('A'); printf("%d%s", 42, "AB");
    // updatelcd(0) redraws the whole grid from TBUF.
    std::vector<uint8_t> code = {
        1, 0, 133,                          // SetScreen(0)
        1, 'A', 128,                        // putchar('A')
        13, '%', 'd', '%', 's', 0,
        1, 42,
        13, 'A', 'B', 0,
        1, 3, 130,                          // printf(fmt, 42, "AB")
        1, 0, 134,                          // updatelcd(0)
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "text layer fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "text layer fixture did not finish: " + vm.error());
    const uint8_t* memory = vm.dataMemory();
    const char expected[] = {'A', '4', '2', 'A', 'B', 0};
    for (size_t i = 0; i < sizeof expected; ++i) {
        expect(memory[64000 + i] == static_cast<uint8_t>(expected[i]),
               "TBUF content mismatch at " + std::to_string(i));
    }
    // LavaXVM update_lcd_* redraws every cell of the 20x5 console, blanks
    // included; SetScreen itself does not clear the screen.
    size_t cells = 0;
    bool saw_clear = false;
    for (const auto& event : hal.events) {
        if (event.kind == "clear") saw_clear = true;
        if (event.kind == "textcell") ++cells;
    }
    expect(!saw_clear, "SetScreen must not clear the screen (LavaXVM)");
    expect(cells == 300, "unexpected text-layer cell redraws: " + std::to_string(cells));
    expect(hal.events.back().kind == "textcell" && hal.events.back().mode == 0x20,
           "updatelcd did not redraw the blank last cell");
}

void testTextLayerGb2312Cells() {
    // printf("使用") writes a GB2312 pair and renders a double-width cell.
    std::vector<uint8_t> code = {
        1, 0, 133,
        13, 0xCA, 0xB9, 0xD3, 0xC3, 0,
        1, 1, 130,
        1, 0, 134,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "text gb fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "text gb fixture did not finish: " + vm.error());
    const uint8_t* memory = vm.dataMemory();
    expect(memory[64000] == 0xCA && memory[64001] == 0xB9 &&
           memory[64002] == 0xD3 && memory[64003] == 0xC3,
           "TBUF did not keep the GB2312 pair");
    size_t gb_cells = 0;
    size_t redraw_gb = 0;
    for (const auto& event : hal.events) {
        if (event.kind == "textcellgb") {
            ++gb_cells;
            // The HAL receives the raw GB2312 pair packed as (lead<<8)|low.
            if (event.mode == static_cast<int32_t>(0xCAB9) ||
                event.mode == static_cast<int32_t>(0xD3C3)) ++redraw_gb;
        }
    }
    expect(gb_cells == 4 && redraw_gb == 4,
           "GB2312 text-layer cells not rendered twice each");
}

void testAddressArithmeticOpcodes() {
    // 23: global 16-bit address add; 24: local add; 25: push local address.
    std::vector<uint8_t> code = {
        1, 16, 23, 0x80, 0x00,      // (16 + 0x80) & 0xffff = 144
        76, 0x90, 0x00,             // compare == 144
        1, 0, 13, 'A', 0, 1, 1, 138,
        60, 0x00, 0x01,             // base 0x100
        1, 16, 24, 0x20, 0x00,      // 0x100 + 0x20 + 16 = 0x130
        76, 0x30, 0x01,
        1, 0, 13, 'B', 0, 1, 1, 138,
        60, 0x00, 0x01,
        25, 0x20, 0x00,             // push 0x100 + 0x20 = 0x120
        76, 0x20, 0x01,
        1, 0, 13, 'C', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "address arithmetic fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "address arithmetic did not finish: " + vm.error());
    expect(hal.events.size() == 3, "address arithmetic emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "address arithmetic result wrong");
    }
}

void testSprintfFormats() {
    // sprintf(dest, "%d-%s%c%%", 42, "AB", 'Z') -> "42-ABZ%"
    std::vector<uint8_t> code = {
        2, 0x00, 0x02,                          // destination 0x0200
        13, '%', 'd', '-', '%', 's', '%', 'c', '%', '%', 0,
        1, 42,                                  // %d argument
        13, 'A', 'B', 0,                        // %s argument
        1, 'Z',                                 // %c argument
        1, 5,                                   // dest + format + 3 args
        184,                                    // sprintf
        1, 0, 1, 0,                             // TextOut(0, 0, dest, 1)
        2, 0x00, 0x02,
        1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "sprintf fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "sprintf fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
           hal.events[0].text == "42-ABZ%",
           "sprintf output mismatch");
}

void testPrintfConsumesArguments() {
    // printf("%d %s", 7, "OK") must consume its stack and leave the VM usable.
    std::vector<uint8_t> code = {
        13, '%', 'd', ' ', '%', 's', 0,
        1, 7,
        13, 'O', 'K', 0,
        1, 3,                                   // format + 2 args
        130,                                    // printf
        1, 0, 1, 0,
        13, 'X', 0,
        1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "printf fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "printf fixture did not finish: " + vm.error());
    // printf renders "7 OK" into the console and redraws all 20x5 cells;
    // the following TextOut("X") must still see an intact stack.
    size_t cells = 0;
    const RenderEvent* last_text = nullptr;
    for (const auto& event : hal.events) {
        if (event.kind == "textcell") ++cells;
        if (event.kind == "text") last_text = &event;
    }
    expect(cells == 100, "printf text layer did not redraw the 20x5 console: " +
                           std::to_string(cells));
    expect(last_text != nullptr && last_text->text == "X",
           "printf disturbed the stack");
}

void testRandDeterministic() {
    // Seed 0: first rand is 0, second is 346; srand(1) then rand is 346.
    // The reset seed is time-based (rdtsc|1 analogue), so seed explicitly.
    std::vector<uint8_t> code = {
        1, 0, 145,
        144, 76, 0, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        144, 76, 0x5a, 0x01, 1, 0, 13, 'B', 0, 1, 1, 138,
        1, 1, 145,
        144, 76, 0x5a, 0x01, 1, 0, 13, 'C', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "rand fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "rand fixture did not finish: " + vm.error());
    expect(hal.events.size() == 3, "rand fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "rand sequence mismatch");
    }
}

void testCheckKeyStates() {
    // LavaXVM semantics: checkkey(code) returns TRUE (-1) while the key is
    // held (Getchar consumption does not clear the held state);
    // checkkey(0x80) returns the first held key's code.
    std::vector<uint8_t> code = {
        1, 65, 188, 76, 0xff, 0xff, 1, 0, 13, 'A', 0, 1, 1, 138,
        129, 56,                                    // getchar consumes 65
        1, 65, 188, 76, 0xff, 0xff, 1, 0, 13, 'B', 0, 1, 1, 138,
        1, 0x80, 188, 76, 65, 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "checkkey fixture rejected");
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "checkkey fixture did not finish: " + vm.error());
    expect(hal.events.size() == 3, "checkkey fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "checkkey state mismatch");
    }
}

void testCheckKeyReleased() {
    std::vector<uint8_t> code = {1, 65, 188, 76, 0, 0, 1, 0, 13, 'A', 0, 1, 1, 138, 64};
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "checkkey release fixture rejected");
    vm.setHeldKeys({65});
    vm.setHeldKeys({});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "checkkey release fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].a == -1, "released key reported down");
}

void testCheckKeyLevelTriggered() {
    // A held key keeps returning LTRUE on every checkkey call (LavaXVM is
    // level-triggered). Shenzhou's field loop reads checkkey(0x80) each frame
    // to walk continuously while the player holds a direction.
    std::vector<uint8_t> code = {
        1, 65, 188, 76, 0xff, 0xff, 1, 0, 13, 'A', 0, 1, 1, 138,
        1, 65, 188, 76, 0xff, 0xff, 1, 0, 13, 'B', 0, 1, 1, 138,
        1, 0x80, 188, 76, 65, 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        1, 0x80, 188, 76, 65, 0, 1, 0, 13, 'D', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "checkkey level fixture rejected");
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "checkkey level fixture did not finish: " + vm.error());
    expect(hal.events.size() == 4, "checkkey level fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1,
               "held key was not reported level-triggered");
    }
}

void testReleaseKeyDiscardsPendingInkey() {
    // Inkey consumes the pending event; ReleaseKey(0x80) then clears the
    // pending slot before the next Inkey, which therefore returns 0. A fresh
    // poll of the still-held key would re-arm it (see releasekey_rearms).
    std::vector<uint8_t> code = {
        147, 76, 65, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        1, 0x80, 198,
        147, 76, 0, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "inkey repeat fixture rejected");
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "inkey repeat fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2 && hal.events[0].a == -1 && hal.events[1].a == -1,
           "releasekey repeated a held inkey key");
}

void testInkeyConsumesPendingKey() {
    std::vector<uint8_t> code = {
        147, 76, 65, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        147, 76, 0, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "inkey fixture rejected");
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "inkey fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2 && hal.events[0].a == -1 && hal.events[1].a == -1,
           "inkey did not consume the pending key exactly once");
}

void testDelayAndUpdateLcd() {
    // delay(ms) and updatelcd(mode) consume their argument and keep running.
    std::vector<uint8_t> code = {
        1, 100, 135,          // delay(100)
        1, 1, 134,            // updatelcd(1)
        1, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "delay fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "delay fixture did not finish: " + vm.error());
    bool saw_delay = false;
    bool saw_text = false;
    for (const auto& event : hal.events) {
        if (event.kind == "delay" && event.a == 97) saw_delay = true;
        if (event.kind == "text" && event.text == "A") saw_text = true;
    }
    expect(saw_delay, "delay did not reach the HAL");
    expect(saw_text, "delay disturbed the stack");
}

void testGetTimeLayout() {
    // gettime(0x0200) writes year LE (2026) then month/day/hour/min/sec/dow.
    std::vector<uint8_t> code = {
        2, 0x00, 0x02, 194,
        4, 0x00, 0x02, 76, 0xea, 0x00, 1, 0, 13, 'A', 0, 1, 1, 138,
        4, 0x01, 0x02, 76, 0x07, 0x00, 1, 0, 13, 'B', 0, 1, 1, 138,
        4, 0x02, 0x02, 76, 11, 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        4, 0x03, 0x02, 76, 27, 0, 1, 0, 13, 'D', 0, 1, 1, 138,
        4, 0x07, 0x02, 76, 5, 0, 1, 0, 13, 'E', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "gettime fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "gettime fixture did not finish: " + vm.error());
    expect(hal.events.size() == 5, "gettime fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "gettime layout mismatch");
    }
}

void testVirtualFileRead() {
    std::vector<uint8_t> code = {
        3, 0xf0, 0x03, 0x01, 0x00,          // tagged byte address 0x03F0 (handle slot)
        13, '/', 'd', 'a', 't', 'a', 0,
        13, 'r', 0, 174, 53, 56,            // fopen, store handle
        2, 0x00, 0x03, 1, 1, 1, 3, 4, 0xf0, 0x03, 176,
        76, 3, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        4, 0x00, 0x03, 76, 1, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        4, 0xf0, 0x03, 175,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    const uint8_t payload[] = {1, 2, 3};
    vm.addReadOnlyFile("/data", payload, sizeof payload);
    expect(vm.load(data.data(), data.size()), "file read fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "file read fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2 && hal.events[0].a == -1 && hal.events[1].a == -1,
           "file read result wrong");
}

void testVirtualFileWriteAndSeek() {
    std::vector<uint8_t> code = {
        3, 0xf0, 0x03, 0x01, 0x00,
        13, '/', 's', 'a', 'v', 'e', 0,
        13, 'w', '+', 0, 174, 53, 56,
        0x41, 0x00, 0x03, 0x03, 0x00, 'A', 'B', 0,
        2, 0x00, 0x03, 1, 1, 1, 2, 4, 0xf0, 0x03, 177,
        76, 2, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        4, 0xf0, 0x03, 181,                 // rewind
        2, 0x10, 0x03, 1, 1, 1, 2, 4, 0xf0, 0x03, 176,
        76, 2, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        4, 0x10, 0x03, 76, 'A', 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        4, 0xf0, 0x03, 175,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "file write fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "file write fixture did not finish: " + vm.error());
    expect(hal.events.size() == 3 && hal.events[0].a == -1 && hal.events[1].a == -1 &&
           hal.events[2].a == -1, "file write/readback result wrong");
}

void testMissingVirtualFileReturnsZero() {
    std::vector<uint8_t> code = {
        13, '/', 'n', 'o', 'p', 'e', 0,
        13, 'r', 0, 174,
        76, 0, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "missing file fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "missing file fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].a == -1,
           "missing file did not return 0");
}

void testUntaggedStoreAndIncrement() {
    std::vector<uint8_t> code = {
        2, 0x00, 0x03, 1, 5, 53,                    // store 5 to untagged 0x300 (dword)
        76, 5, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        4, 0x00, 0x03, 76, 5, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        2, 0x00, 0x04, 29,                          // ++int at 0x400 (no tag -> 4 bytes)
        76, 1, 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "untagged fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "untagged fixture did not finish: " + vm.error());
    expect(hal.events.size() == 3, "untagged fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "untagged store/inc result wrong");
    }
}

void testBoxSyscall() {
    // box(x1,y1,x2,y2,fill,mode): fill flag chooses fillRect vs rect.
    std::vector<uint8_t> code = {
        1, 1, 1, 2, 1, 3, 1, 4, 1, 1, 1, 1, 151,
        1, 1, 1, 2, 1, 3, 1, 4, 1, 0, 1, 1, 151,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "box fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "box fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2, "box fixture emitted wrong calls");
    expect(hal.events[0].kind == "fill" && hal.events[0].a == 1 &&
           hal.events[0].b == 2 && hal.events[0].c == 3 && hal.events[0].d == 4,
           "box fill arguments wrong");
    expect(hal.events[1].kind == "rect" && hal.events[1].a == 1 &&
           hal.events[1].c == 3, "box frame arguments wrong");
}

void testCircleEllipseSyscall() {
    // circle(x,y,r,fill,mode) = 5 pushes + 152; ellipse = 6 pushes + 153;
    // beep(mode) = 1 push + 154.
    std::vector<uint8_t> code = {
        1, 10, 1, 20, 1, 5, 1, 1, 1, 1, 152,
        1, 3, 1, 4, 1, 5, 1, 6, 1, 0, 1, 1, 153,
        1, 1, 154,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "circle fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "circle fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2, "circle fixture emitted wrong calls");
    expect(hal.events[0].kind == "ellipse" && hal.events[0].a == 10 &&
           hal.events[0].b == 20 && hal.events[0].c == 5 && hal.events[0].d == 5 &&
           hal.events[0].mode == 65 && hal.events[0].text == "1",
           "circle arguments wrong");
    expect(hal.events[1].kind == "ellipse" && hal.events[1].a == 3 &&
           hal.events[1].b == 4 && hal.events[1].c == 5 && hal.events[1].d == 6 &&
           hal.events[1].mode == 65 && hal.events[1].text == "0",
           "ellipse arguments wrong");
}

void testPointSyscall() {
    // point(x,y,mode): 3 pushes + 148. mode & 3: 0 background / 1 foreground
    // / 2 invert; the VM flips bit 64 before the HAL call.
    std::vector<uint8_t> code = {
        1, 7, 1, 9, 1, 2, 148,
        1, 3, 1, 4, 1, 65, 148,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "point fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "point fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2, "point fixture emitted wrong calls");
    expect(hal.events[0].kind == "point" && hal.events[0].a == 7 &&
           hal.events[0].b == 9 && hal.events[0].mode == 66,
           "point arguments wrong");
    expect(hal.events[1].kind == "point" && hal.events[1].mode == 1,
           "point mode not passed through");
}

void testMemoryAndStringSyscalls() {
    std::vector<uint8_t> code = {
        2, 0x00, 0x03, 1, 0xAA, 1, 16, 172,         // memset(0x300, 0xAA, 16)
        4, 0x00, 0x03, 76, 0xAA, 0x00, 1, 0, 13, 'A', 0, 1, 1, 138,
        0x41, 0x00, 0x04, 0x04, 0x00, 'X', 'Y', 'Z', 0,
        2, 0x00, 0x03, 2, 0x00, 0x04, 1, 4, 173,    // memcpy(0x300, 0x400, 4)
        1, 0, 1, 0, 2, 0x00, 0x03, 1, 1, 138,       // TextOut "XYZ"
        0x41, 0x20, 0x04, 0x03, 0x00, 'A', 'B', 0,
        0x41, 0x30, 0x04, 0x03, 0x00, 'C', 'D', 0,
        2, 0x20, 0x04, 2, 0x30, 0x04, 166,          // strcat("AB","CD")
        1, 0, 1, 0, 2, 0x20, 0x04, 1, 1, 138,       // TextOut "ABCD"
        13, 'A', 'B', 'C', 0, 1, 'B', 167,          // strchr("ABC",'B')
        13, 'B', 'C', 0, 168,                       // strcmp(result,"BC") == 0
        76, 0, 0, 1, 0, 13, 'G', 0, 1, 1, 138,
        13, 'A', 'B', 0, 13, 'A', 'B', 0, 168,      // strcmp("AB","AB")
        76, 0, 0, 1, 0, 13, 'D', 0, 1, 1, 138,
        1, 'A', 170, 76, 97, 0, 1, 0, 13, 'E', 0, 1, 1, 138,
        1, 'a', 171, 76, 65, 0, 1, 0, 13, 'F', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "memory fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "memory fixture did not finish: " + vm.error());
    expect(hal.events.size() == 7, "memory fixture emitted wrong calls");
    expect(hal.events[0].a == -1, "memset result wrong");
    expect(hal.events[1].text == "XYZ", "memcpy result wrong");
    expect(hal.events[2].text == "ABCD", "strcat result wrong");
    expect(hal.events[3].a == -1, "strchr result wrong");
    expect(hal.events[4].a == -1, "strcmp result wrong");
    expect(hal.events[5].a == -1, "tolower result wrong");
    expect(hal.events[6].a == -1, "toupper result wrong");
}

void testXdrawPassThrough() {
    std::vector<uint8_t> code = {1, 4, 197, 1, 0, 1, 0, 13, 'A', 0, 1, 1, 138, 64};
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "xdraw fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "xdraw fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2 && hal.events[0].kind == "xdraw" &&
           hal.events[0].a == 4, "xdraw mode not passed through");
}

void testGetMsScalesMilliseconds() {
    // getms pushes ((milliseconds << 8) / 1000): 500 ms -> 128.
    std::vector<uint8_t> code = {
        187, 76, 128, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    hal.now_ms = 500;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "getms fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "getms fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].a == -1, "getms scaling wrong");
}

void testBlockTransfer() {
    // writeblock(0,0,8,1,1,0x0300) sends 0x55,0xAA; getblock(...,0x0310) fills 0xAA.
    std::vector<uint8_t> code = {
        0x41, 0x00, 0x03, 0x02, 0x00, 0x55, 0xAA,
        1, 0, 1, 0, 1, 8, 1, 1, 1, 1, 2, 0x00, 0x03, 136,
        1, 0, 1, 0, 1, 8, 1, 1, 1, 1, 2, 0x10, 0x03, 199,
        4, 0x10, 0x03, 76, 0xaa, 0x00, 1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "block fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "block fixture did not finish: " + vm.error());
    expect(hal.events.size() == 3, "block fixture emitted wrong calls");
    expect(hal.events[0].kind == "writeblock" && hal.events[0].c == 8 &&
           hal.events[0].d == 1 && hal.events[0].text.size() == 1 &&
           static_cast<uint8_t>(hal.events[0].text[0]) == 0x55,
           "writeblock arguments or data wrong");
    expect(hal.events[1].kind == "getblock" && hal.events[1].a == 0 &&
           hal.events[1].c == 8 && hal.events[1].d == 1,
           "getblock arguments wrong");
    expect(hal.events[2].kind == "text" && hal.events[2].a == -1,
           "getblock did not write into VM memory");
}

void testWriteBlockKeepsUnalignedX() {
    // The VM passes the raw x to the HAL for both calls; the HAL applies
    // LavaXVM's write_comm clipping and c_getblock() x alignment internally.
    std::vector<uint8_t> code = {
        0x41, 0x00, 0x03, 0x02, 0x00, 0x55, 0xAA,
        1, 148, 1, 0, 1, 16, 1, 1, 1, 1, 2, 0x00, 0x03, 136,   // writeblock x=148
        1, 148, 1, 0, 1, 16, 1, 1, 1, 1, 2, 0x10, 0x03, 199,   // getblock  x=148
        4, 0x10, 0x03, 76, 0xaa, 0x00, 1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "unaligned block fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "unaligned block fixture did not finish: " + vm.error());
    expect(hal.events.size() == 3, "unaligned block fixture emitted wrong calls");
    expect(hal.events[0].kind == "writeblock" && hal.events[0].a == 148 &&
           hal.events[0].c == 16, "writeblock must not align x to 8");
    expect(hal.events[1].kind == "getblock" && hal.events[1].a == 148 &&
           hal.events[1].c == 16, "getblock arguments must pass x through");
}

void testStrlenSyscall() {
    std::vector<uint8_t> code = {
        13, 'A', 'B', 'C', 0,
        132, 76, 3, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "strlen fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "strlen fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].a == -1, "strlen result wrong");
}

void testGetWordDiscardsArgument() {
    std::vector<uint8_t> code = {
        1, 123, 196, 76, 65, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "getword fixture rejected");
    vm.setHeldKeys({65});
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "getword fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].a == -1,
           "getword did not return the held key");
}

void testGetWordWaitsWithoutKey() {
    std::vector<uint8_t> code = {1, 123, 196, 64};
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "getword wait fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "getword did not wait for a key");
}

void testCharacterClasses() {
    std::vector<uint8_t> code = {
        1, 'A', 161, 1, 0, 13, 'A', 0, 1, 1, 138,   // isprint('A')
        1, 10, 161, 1, 0, 13, 'B', 0, 1, 1, 138,     // isprint('\n')
        1, '5', 158, 1, 0, 13, 'C', 0, 1, 1, 138,    // isdigit('5')
        1, 'a', 156, 1, 0, 13, 'D', 0, 1, 1, 138,    // isalpha('a')
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "ctype fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "ctype fixture did not finish: " + vm.error());
    expect(hal.events.size() == 4, "ctype fixture emitted wrong calls");
    expect(hal.events[0].a != 0, "isprint('A') false");
    expect(hal.events[1].a == 0, "isprint(newline) true");
    expect(hal.events[2].a != 0, "isdigit('5') false");
    expect(hal.events[3].a != 0, "isalpha('a') false");
}

void testIndexedLoadNegativeIndex() {
    // LavaXVM get_gaddr() adds the low 16 bits of the index without signed
    // interpretation: 0x4BEB + 0xFDD3 = 0x149BE and 0x4BEB + 0x8000 = 0xCBEB.
    // Addresses outside the 64 KiB program window read the zero-initialised
    // RAM area, so both stores below see zero.
    std::vector<uint8_t> code = {
        65, 0xBE, 0x49, 0x01, 0x00, 0x5A,            // INIT gd[0x49BE] = 'Z'
        3, 0x00, 0x02, 0x01, 0x00,                   // PUSH4 0x00010200
        2, 0xD3, 0xFD,                               // PUSH2 -557
        7, 0xEB, 0x4B,                               // PUSH1VI 0x4BEB
        53,                                          // STORE gd[0x200]
        3, 0x01, 0x02, 0x01, 0x00,                   // PUSH4 0x00010201
        2, 0x00, 0x80,                               // PUSH2 -32768
        7, 0xEB, 0x4B,                               // PUSH1VI 0x4BEB
        53,                                          // STORE gd[0x201]
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "indexed load fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "negative indexed load aborted the VM: " + vm.error());
    const uint8_t* memory = vm.dataMemory();
    expect(memory[0x200] == 0, "unsigned 16-bit index read wrong value");
    expect(memory[0x201] == 0, "out-of-range indexed read was not zero");
}

void testAbsSyscall() {
    std::vector<uint8_t> code = {
        2, 0xfb, 0xff,                              // PUSH2 -5
        143,                                        // abs
        76, 5, 0,                                   // compare == 5
        1, 0, 13, 'A', 0, 1, 1, 138,
        1, 7, 143,                                  // abs(7)
        76, 7, 0,
        1, 0, 13, 'B', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "abs fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "abs fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2, "abs fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "abs result mismatch");
    }
}

void testCrc16KnownValue() {
    // LavaXVM c_crc16("123456789", 9) == 0x31C3 (CRC-16/CCITT, init 0).
    std::vector<uint8_t> code = {
        13, '1', '2', '3', '4', '5', '6', '7', '8', '9', 0,
        1, 9,
        190,                                        // crc16
        76, 0xc3, 0x31,                              // compare == 12739
        1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "crc16 fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "crc16 fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
           hal.events[0].a == -1,
           "crc16 result mismatch");
}

void testSecretObfuscation() {
    // LavaXVM c_jiami: "ABCD" XOR key "k" == "*)(/"
    std::vector<uint8_t> code = {
        2, 0x00, 0x02,                              // destination 0x0200
        1, 4,                                       // length
        13, 'k', 0,                                 // key
        191,                                        // Secret
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "secret fixture rejected");
    vm.pokeData(0x0200, 'A');
    vm.pokeData(0x0201, 'B');
    vm.pokeData(0x0202, 'C');
    vm.pokeData(0x0203, 'D');
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "secret fixture did not finish: " + vm.error());
    const uint8_t* memory = vm.dataMemory();
    expect(memory[0x0200] == '*' && memory[0x0201] == ')' &&
               memory[0x0202] == '(' && memory[0x0203] == '/',
           "secret XOR output mismatch");
}

void testMakeDirAndDeleteFile() {
    std::vector<uint8_t> code = {
        13, '/', 'L', 'a', 'v', 'a', 'D', 'a', 't', 'a', 0,
        185,                                        // makedir: TRUE
        76, 0xff, 0xff,
        1, 0, 13, 'A', 0, 1, 1, 138,
        13, '/', 'L', 'a', 'v', 'a', 'D', 'a', 't', 'a', 0,
        185,                                        // already exists: FALSE
        76, 0, 0,
        1, 0, 13, 'B', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "makedir fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "makedir fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2, "makedir fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "makedir result mismatch");
    }

    std::vector<uint8_t> del = {
        13, '/', 'L', 'a', 'v', 'a', 'D', 'a', 't', 'a', '/',
        'n', 'o', 't', 'e', 's', '.', 't', 'x', 't', 0,
        186,                                        // deletefile
        76, 0xff, 0xff,
        1, 0, 13, 'C', 0, 1, 1, 138,
        64,
    };
    auto delData = fileWithCode(del);
    RecordingHal delHal;
    lava::Vm delVm(delHal);
    expect(delVm.load(delData.data(), delData.size()), "deletefile fixture rejected");
    delVm.addFile("/LavaData/notes.txt", std::vector<uint8_t>{'h', 'i'});
    runUntilStopped(delVm);
    expect(delVm.status() == lava::VmStatus::kFinished,
           "deletefile fixture did not finish: " + delVm.error());
    expect(delHal.events.size() == 1 && delHal.events[0].kind == "text" &&
               delHal.events[0].a == -1,
           "deletefile result mismatch");
    std::vector<uint8_t> out;
    expect(!delVm.readVirtualFile("/LavaData/notes.txt", out),
           "deleted file is still readable");
}

void testChDirResolvesRelativeFopen() {
    static const uint8_t kFileData[] = {'h', 'i'};
    std::vector<uint8_t> code = {
        13, '/', 'd', 'i', 'r', 0,
        192,                                        // chdir: TRUE
        76, 0xff, 0xff,
        1, 0, 13, 'A', 0, 1, 1, 138,
        13, 'a', '.', 't', 'x', 't', 0,
        13, 'r', 0,
        174,                                        // fopen("a.txt")
        76, 0, 0,                                   // handle != 0
        1, 0, 13, 'B', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "chdir fixture rejected");
    vm.addReadOnlyFile("/dir/a.txt", kFileData, sizeof kFileData);
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "chdir fixture did not finish: " + vm.error());
    expect(hal.events.size() == 2, "chdir fixture emitted wrong calls");
    expect(hal.events[0].kind == "text" && hal.events[0].a == -1,
           "chdir did not report success");
    // The fopen comparison is "handle == 0"; a non-zero handle renders x = 0.
    expect(hal.events[1].kind == "text" && hal.events[1].a == 0,
           "chdir did not resolve the relative fopen path");
}

void testWorkingDirectoryResolvesRelativeFile() {
    static const uint8_t kFileData[] = {'h', 'i'};
    std::vector<uint8_t> code = {
        13, 'a', '.', 't', 'x', 't', 0,
        13, 'r', 0,
        174,                                        // fopen("a.txt")
        76, 0, 0,                                   // handle != 0
        1, 0, 13, 'B', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "working-directory fixture rejected");
    vm.addReadOnlyFile("/dir/a.txt", kFileData, sizeof kFileData);
    vm.setWorkingDirectory("/dir");
    expect(vm.currentDirectory() == "/dir/",
           "setWorkingDirectory did not normalize the trailing slash");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "working-directory fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
               hal.events[0].a == 0,
           "relative fopen did not resolve against the working directory");
    vm.setWorkingDirectory("");
    expect(vm.currentDirectory() == "/", "empty working directory is not root");
}

void testGetPointReadsPixel() {
    std::vector<uint8_t> code = {
        1, 3,                                       // x
        1, 4,                                       // y
        149,                                        // getpoint
        76, 1, 0,                                   // compare == 1
        1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    hal.point_value = 1;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "getpoint fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "getpoint fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
               hal.events[0].a == -1,
           "getpoint did not return the pixel value");

    RecordingHal emptyHal;
    lava::Vm emptyVm(emptyHal);
    expect(emptyVm.load(data.data(), data.size()), "getpoint empty fixture rejected");
    runUntilStopped(emptyVm);
    expect(emptyHal.events.size() == 1 && emptyHal.events[0].kind == "text" &&
               emptyHal.events[0].a == 0,
           "getpoint reported ink for an empty pixel");
}

void testSinCosSyscall() {
    // LavaXVM c_sin/c_cos: degrees, fixed point 1024, sin90[] table.
    std::vector<uint8_t> code = {
        1, 0, 200, 76, 0, 0, 1, 0, 13, 'A', 0, 1, 1, 138,
        1, 90, 200, 76, 0x00, 0x04, 1, 0, 13, 'B', 0, 1, 1, 138,
        1, 180, 200, 76, 0, 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        3, 0x0e, 0x01, 0x00, 0x00,                  // 270
        200, 76, 0x00, 0xfc, 1, 0, 13, 'D', 0, 1, 1, 138,
        1, 0, 201, 76, 0x00, 0x04, 1, 0, 13, 'E', 0, 1, 1, 138,
        1, 90, 201, 76, 0, 0, 1, 0, 13, 'F', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "sin/cos fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "sin/cos fixture did not finish: " + vm.error());
    expect(hal.events.size() == 6, "sin/cos fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1,
               std::string("sin/cos mismatch for ") + event.text);
    }
}

void testFindFileAndGetFileNum() {
    std::vector<uint8_t> code = {
        13, '/', 'd', 'i', 'r', 0,
        185,                                        // MakeDir("/dir") -> FALSE
        76, 0, 0,                                   // (files already imply the dir)
        1, 0, 13, 'A', 0, 1, 1, 138,
        13, '/', 'd', 'i', 'r', 0,
        192,                                        // ChDir("/dir")
        76, 0xff, 0xff,
        1, 0, 13, 'B', 0, 1, 1, 138,
        1, 0,                                       // index
        1, 3,                                       // num
        2, 0x00, 0x02,                              // name buffer 0x0200
        209,                                        // FindFile -> 3
        76, 3, 0,
        1, 0, 13, 'C', 0, 1, 1, 138,
        13, '/', 'd', 'i', 'r', 0,
        210,                                        // GetFileNum -> 2
        76, 2, 0,
        1, 0, 13, 'D', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    vm.addFile("/dir/a.txt", std::vector<uint8_t>{'x'});
    vm.addFile("/dir/b.dat", std::vector<uint8_t>{'y'});
    expect(vm.load(data.data(), data.size()), "findfile fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "findfile fixture did not finish: " + vm.error());
    expect(hal.events.size() == 4, "findfile fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1,
               std::string("findfile result mismatch for ") + event.text);
    }
    const uint8_t* memory = vm.dataMemory();
    expect(std::strcmp(reinterpret_cast<const char*>(memory + 0x200), "..") == 0 &&
               std::strcmp(reinterpret_cast<const char*>(memory + 0x210), "a.txt") == 0 &&
               std::strcmp(reinterpret_cast<const char*>(memory + 0x220), "b.dat") == 0,
           "findfile name buffer mismatch");
}

void testBeepTakesNoArgument() {
    // LavaXVM c_beep (and MyGVM case 154) consume no stack value; Beep() must
    // not pop, otherwise an empty stack stalls the VM.
    std::vector<uint8_t> code = {154, 1, 1, 1, 0, 13, 'A', 0, 1, 1, 138, 64};
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "beep fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "beep fixture did not finish: " + vm.error());
    expect(hal.events.size() == 1 && hal.events[0].kind == "text" &&
               hal.events[0].text == "A",
           "beep disturbed the stack");
}

void testVirtualClock() {
    // GetTime advances with HAL uptime: 65 s -> 00:01:05 on the fixed date.
    std::vector<uint8_t> code = {2, 0x00, 0x02, 194, 64};
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "gettime fixture rejected");
    hal.now_ms = 65000;
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "gettime fixture did not finish: " + vm.error());
    const uint8_t* memory = vm.dataMemory();
    expect(memory[0x200] == 0xea && memory[0x201] == 0x07,
           "gettime year mismatch");
    expect(memory[0x204] == 0 && memory[0x205] == 1 && memory[0x206] == 5,
           "gettime did not advance with uptime");

    // SetTime(01:02:03) then GetTime reads it back.
    std::vector<uint8_t> setCode = {
        13, 0xea, 0x07, 11, 27, 1, 2, 3, 5, 0,   // year, month, day, h, m, s, dow
        195,                                      // SetTime
        2, 0x00, 0x02, 194,                       // GetTime(0x0200)
        64,
    };
    auto setData = fileWithCode(setCode);
    RecordingHal setHal;
    lava::Vm setVm(setHal);
    expect(setVm.load(setData.data(), setData.size()), "settime fixture rejected");
    runUntilStopped(setVm);
    expect(setVm.status() == lava::VmStatus::kFinished,
           "settime fixture did not finish: " + setVm.error());
    const uint8_t* setMemory = setVm.dataMemory();
    expect(setMemory[0x204] == 1 && setMemory[0x205] == 2 && setMemory[0x206] == 3,
           "settime did not set the virtual clock");
}

void testFileListSelector() {
    // FileList(address): initial cursor is "..", DOWN moves to a.lav, DOWN
    // again to b.lav; Enter returns (curr+1)|(first<<16) and writes the name.
    std::vector<uint8_t> code = {
        2, 0x00, 0x02,               // name buffer 0x0200
        193,                         // FileList
        76, 3, 0,                    // result == 3 (b.lav)
        1, 0, 13, 'A', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    vm.addFile("/a.lav", std::vector<uint8_t>{'x'});
    vm.addFile("/b.lav", std::vector<uint8_t>{'y'});
    expect(vm.load(data.data(), data.size()), "filelist fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "FileList did not wait for a key");
    vm.setHeldKeys({0x15});  // down -> a.lav
    vm.setHeldKeys({});
    vm.setHeldKeys({0x15});  // down -> b.lav
    vm.setHeldKeys({});
    vm.setHeldKeys({0x0d});  // enter
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "filelist fixture did not finish: " + vm.error());
    const uint8_t* memory = vm.dataMemory();
    expect(std::strcmp(reinterpret_cast<const char*>(memory + 0x200), "b.lav") == 0,
           "FileList wrote the wrong name");
    bool saw_text = false;
    for (const auto& event : hal.events) {
        if (event.kind == "text" && event.a == -1) saw_text = true;
    }
    expect(saw_text, "FileList result mismatch");
}

void testStrcmpNormalized() {
    // LavaXVM c_strcmp returns -1/0/1, not the raw memcmp difference.
    std::vector<uint8_t> code = {
        13, 'a', 0, 13, 'z', 0, 168, 76, 0xff, 0xff, 1, 0, 13, 'A', 0, 1, 1, 138,
        13, 'z', 0, 13, 'a', 0, 168, 76, 1, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        13, 'a', 0, 13, 'a', 0, 168, 76, 0, 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "strcmp fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "strcmp fixture did not finish: " + vm.error());
    expect(hal.events.size() == 3, "strcmp fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "strcmp normalization mismatch");
    }
}

void testShiftOutOfRange() {
    // LavaXVM shifts: stack negative count -> 0; counts >= 32 wrap (x86 &31);
    // immediate shifts have no negative check (also &31).
    std::vector<uint8_t> code = {
        1, 1, 1, 40, 45, 76, 0x00, 0x01, 1, 0, 13, 'A', 0, 1, 1, 138,
        1, 1, 1, 40, 46, 76, 0, 0, 1, 0, 13, 'B', 0, 1, 1, 138,
        1, 1, 2, 0xff, 0xff, 45, 76, 0, 0, 1, 0, 13, 'C', 0, 1, 1, 138,
        1, 1, 74, 40, 0, 76, 0x00, 0x01, 1, 0, 13, 'D', 0, 1, 1, 138,
        1, 1, 75, 40, 0, 76, 0, 0, 1, 0, 13, 'E', 0, 1, 1, 138,
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    expect(vm.load(data.data(), data.size()), "shift fixture rejected");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "shift fixture did not finish: " + vm.error());
    expect(hal.events.size() == 5, "shift fixture emitted wrong calls");
    for (const auto& event : hal.events) {
        expect(event.kind == "text" && event.a == -1, "shift result mismatch");
    }
}

void testMoveLoadTransfersProgramBuffer() {
    RecordingHal hal;
    lava::Vm vm(hal);
    auto data = fileWithCode({0, 64});
    const size_t capacity = data.capacity();
    expect(vm.load(std::move(data)), "move load rejected");
    expect(data.empty(), "move load copied instead of taking ownership");
    expect(vm.codeCapacity() == capacity, "program buffer was copied");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "move-load fixture did not finish: " + vm.error());
}

void testUnloadReleasesProgramImage() {
    RecordingHal hal;
    lava::Vm vm(hal);
    auto big = fileWithCode(std::vector<uint8_t>(4096, 0));
    expect(vm.load(std::move(big)), "large fixture rejected");
    expect(vm.codeCapacity() >= 4096, "large program image not resident");
    vm.unload();
    expect(vm.codeCapacity() == 0, "unload kept the program image");
    expect(vm.status() == lava::VmStatus::kFinished && vm.error().empty(),
           "unload left the VM in a terminal error");
    auto small = fileWithCode({0, 64});
    const size_t capacity = small.capacity();
    expect(vm.load(std::move(small)), "load after unload rejected");
    expect(vm.codeCapacity() == capacity, "load reused the old program buffer");
    runUntilStopped(vm);
    expect(vm.status() == lava::VmStatus::kFinished,
           "program after unload did not finish: " + vm.error());
}

struct CloseCountingBackend final : lava::FileBackend {
    bool active = false;
    int close_calls = 0;
    int32_t open(const std::string&, const std::string&) override {
        active = true;
        return 1;
    }
    int32_t read(int32_t, uint8_t*, size_t) override { return 0; }
    int32_t write(int32_t, const uint8_t*, size_t) override { return 0; }
    int32_t seek(int32_t, int32_t, int32_t) override { return 0; }
    int32_t tell(int32_t) override { return 0; }
    bool eof(int32_t) override { return true; }
    void close(int32_t) override {
        if (active) {
            active = false;
            ++close_calls;
        }
    }
};

void testUnloadClosesBackendFiles() {
    // Open a file and wait in Getchar so the handle is still open when the
    // shell switches programs.
    std::vector<uint8_t> code = {
        3, 0x00, 0x03, 0x01, 0x00, // tagged byte address 0x0300
        13, '/', 'x', 0,
        13, 'w', 'b', 0,
        174, 53, 56,               // fopen("wb"), store handle
        129,                       // getchar: wait for a key
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    CloseCountingBackend backend;
    vm.setFileBackend(&backend);
    expect(vm.load(std::move(data)), "unload fixture rejected");
    for (int i = 0; i < 50 && vm.status() == lava::VmStatus::kRunning; ++i) {
        vm.step();
    }
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "unload fixture did not reach getchar: " + vm.error());
    expect(backend.active, "fopen did not reach the backend");
    vm.unload();
    expect(!backend.active && backend.close_calls == 1,
           "unload left a backend file handle open");
    expect(vm.codeCapacity() == 0, "unload kept the program image");
}

void testRequestExitClosesFiles() {
    // The Ctrl+Opt+C hotkey path: stop a waiting program like Exit(0) does.
    std::vector<uint8_t> code = {
        3, 0x00, 0x03, 0x01, 0x00, // tagged byte address 0x0300
        13, '/', 'x', 0,
        13, 'w', 'b', 0,
        174, 53, 56,               // fopen("wb"), store handle
        129,                       // getchar: wait for a key
        64,
    };
    auto data = fileWithCode(code);
    RecordingHal hal;
    lava::Vm vm(hal);
    CloseCountingBackend backend;
    vm.setFileBackend(&backend);
    expect(vm.load(std::move(data)), "requestExit fixture rejected");
    for (int i = 0; i < 50 && vm.status() == lava::VmStatus::kRunning; ++i) {
        vm.step();
    }
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "requestExit fixture did not reach getchar: " + vm.error());
    expect(backend.active, "fopen did not reach the backend");
    vm.requestExit(0);
    expect(vm.status() == lava::VmStatus::kFinished,
           "requestExit did not finish the program");
    expect(vm.error().empty(), "requestExit reported an error");
    expect(vm.exitCode() == 0, "requestExit stored the wrong exit code");
    expect(!backend.active && backend.close_calls == 1,
           "requestExit left a backend file handle open");
    // A later request must not disturb a finished program.
    vm.requestExit(1);
    expect(vm.exitCode() == 0, "a second requestExit changed the exit code");
}

void testLauncherSelectsAndRequestsProgram() {
    // End-to-end check of the on-card launcher: it lists the .lav files in
    // /lava and /LAVA2, skips menu itself and non-.lav entries, sorts the
    // combined list, and writes the selected absolute path to
    // /lava/menu.run before exit(0).
    struct LauncherBackend final : lava::FileBackend {
        struct OpenFile {
            std::string path;
            size_t position = 0;
            bool writable = false;
            bool active = false;
        };
        std::map<std::string, std::vector<uint8_t>> files;
        std::array<OpenFile, 4> open_files{};
        OpenFile& at(int32_t handle) {
            static OpenFile invalid;
            if (handle <= 0 || handle > 4) return invalid;
            return open_files[static_cast<size_t>(handle - 1)];
        }
        int32_t open(const std::string& path, const std::string& mode) override {
            const char first = mode.empty() ? 'r' : mode[0];
            const bool writable = first == 'w' || first == 'a';
            if (first == 'r' && files.find(path) == files.end()) return 0;
            for (size_t i = 0; i < open_files.size(); ++i) {
                if (open_files[i].active) continue;
                if (writable) files[path].clear();
                open_files[i].path = path;
                open_files[i].position = 0;
                open_files[i].writable = writable;
                open_files[i].active = true;
                return static_cast<int32_t>(i) + 1;
            }
            return 0;
        }
        int32_t read(int32_t handle, uint8_t* out, size_t count) override {
            OpenFile& file = at(handle);
            const auto found = files.find(file.path);
            if (!file.active || found == files.end()) return -1;
            const size_t available = found->second.size() - file.position;
            const size_t amount = count < available ? count : available;
            std::memcpy(out, found->second.data() + file.position, amount);
            file.position += amount;
            return static_cast<int32_t>(amount);
        }
        int32_t write(int32_t handle, const uint8_t* in, size_t count) override {
            OpenFile& file = at(handle);
            if (!file.active || !file.writable) return -1;
            std::vector<uint8_t>& data = files[file.path];
            if (file.position + count > data.size()) data.resize(file.position + count);
            std::memcpy(data.data() + file.position, in, count);
            file.position += count;
            return static_cast<int32_t>(count);
        }
        int32_t seek(int32_t handle, int32_t offset, int32_t whence) override {
            OpenFile& file = at(handle);
            if (!file.active || whence != 0 || offset < 0 ||
                static_cast<size_t>(offset) > files[file.path].size()) {
                return -1;
            }
            file.position = static_cast<size_t>(offset);
            return offset;
        }
        int32_t tell(int32_t handle) override {
            OpenFile& file = at(handle);
            return file.active ? static_cast<int32_t>(file.position) : -1;
        }
        bool eof(int32_t handle) override {
            OpenFile& file = at(handle);
            return !file.active || file.position >= files[file.path].size();
        }
        void close(int32_t handle) override { at(handle).active = false; }
        bool statPath(const std::string& path, bool& directory,
                      uint32_t& size) override {
            std::string clean = path;
            while (clean.size() > 1 && clean.back() == '/') clean.pop_back();
            if (clean == "/" || clean == "/lava" || clean == "/LAVA2") {
                directory = true;
                size = 0;
                return true;
            }
            const auto found = files.find(clean);
            if (found != files.end()) {
                directory = false;
                size = static_cast<uint32_t>(found->second.size());
                return true;
            }
            for (const auto& item : files) {
                if (item.first.compare(0, clean.size() + 1, clean + "/") == 0) {
                    directory = true;
                    size = 0;
                    return true;
                }
            }
            return false;
        }
        bool listDir(const std::string& path,
                     std::vector<DirEntry>& out) override {
            std::string clean = path;
            while (clean.size() > 1 && clean.back() == '/') clean.pop_back();
            std::string prefix;
            if (clean == "/lava") {
                prefix = "/lava/";
            } else if (clean == "/LAVA2") {
                prefix = "/LAVA2/";
            } else {
                return false;
            }
            for (const auto& item : files) {
                if (item.first.compare(0, prefix.size(), prefix) != 0) continue;
                const std::string name = item.first.substr(prefix.size());
                if (name.find('/') != std::string::npos) continue;
                DirEntry entry;
                entry.name = name;
                entry.size = static_cast<uint32_t>(item.second.size());
                out.push_back(entry);
            }
            return true;
        }
    };
    LauncherBackend backend;
    backend.files["/lava/notes.txt"] = {'n'};
    backend.files["/lava/bongo.lav"] = {'b'};
    backend.files["/lava/shenzhou.lav"] = {'s'};
    backend.files["/LAVA2/compile.lav"] = {'c'};
    backend.files["/sys/battery"] = {'7', '7', '+', '\n'};
    backend.files["/sys/brightness"] = {'2', '5', '5', '\n'};
    // Tag bongo so "其它" holds only compile+shenzhou: restoring the saved
    // tab then changes what Up selects, which the tab test below relies on.
    const std::string tags_gbk =
        std::string("tag=") + "\xcf\xb5\xcd\xb3\xd3\xa6\xd3\xc3" + "|6\n" +
        "app=bongo.lav|" + "\xcf\xb5\xcd\xb3\xd3\xa6\xd3\xc3" + "\n";
    backend.files["/lava/tags.cfg"] =
        std::vector<uint8_t>(tags_gbk.begin(), tags_gbk.end());
    // Simulate a card that already completed the first-run language chooser;
    // otherwise the launcher opens the chooser instead of its list.
    backend.files["/lava/lang.cfg"] = {'l', 'a', 'n', 'g', '=', 'z', 'h', '\n'};
    auto menu = readBinary("menu/menu.lav");
    expect(!menu.empty(), "menu/menu.lav is missing (run tools/build_menu.sh)");
    RecordingHal hal;
    lava::Vm vm(hal);
    vm.setFileBackend(&backend);
    expect(vm.load(std::move(menu)), "launcher rejected: " + vm.error());
    for (int i = 0; i < 500000 && vm.status() == lava::VmStatus::kRunning; ++i) {
        vm.step();
    }
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "launcher did not wait for a selection: " + vm.error());
    bool saw_title = false;
    for (const auto& event : hal.events) {
        // The launcher topbar is the EmberOS wordmark followed by the Chinese
        // page title. The old "LAVA" brand moved to the editor only.
        if (event.kind == "text" && event.text.compare(0, 7, "EmberOS") == 0) {
            saw_title = true;
        }
    }
    expect(saw_title, "launcher did not draw its EmberOS title");
    bool saw_battery = false;
    for (const auto& event : hal.events) {
        if (event.kind == "text" && event.text.find("77") != std::string::npos) {
            saw_battery = true;
        }
    }
    expect(saw_battery, "launcher did not display the battery level");
    bool saw_brightness = false;
    for (const auto& event : hal.events) {
        if (event.kind == "text" && event.text.find("100%") != std::string::npos) {
            saw_brightness = true;
        }
    }
    expect(saw_brightness, "launcher did not display the brightness level");
    vm.injectKey(25); // Fn+5: key help dialog
    for (int i = 0; i < 500000 && vm.status() == lava::VmStatus::kRunning; ++i) {
        vm.step();
    }
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "launcher did not open the help dialog: " + vm.error());
    bool saw_help = false;
    for (const auto& event : hal.events) {
        if (event.kind == "text" && event.text.find("Fn+-/=") != std::string::npos) {
            saw_help = true;
        }
    }
    expect(saw_help, "launcher help dialog is missing the brightness hint");
    vm.injectKey(13); // any key dismisses the help dialog
    for (int i = 0; i < 500000 && vm.status() == lava::VmStatus::kRunning; ++i) {
        vm.step();
    }
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "launcher did not return from the help dialog: " + vm.error());
    vm.injectKey(21); // down: bongo.lav -> compile.lav (/LAVA2)
    for (int i = 0; i < 500000 && vm.status() == lava::VmStatus::kRunning; ++i) {
        vm.step();
    }
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "launcher did not redraw after the first down key: " + vm.error());
    vm.injectKey(21); // down: compile.lav -> shenzhou.lav
    for (int i = 0; i < 500000 && vm.status() == lava::VmStatus::kRunning; ++i) {
        vm.step();
    }
    expect(vm.status() == lava::VmStatus::kWaitingForKey,
           "launcher did not redraw after the second down key: " + vm.error());
    vm.injectKey(13); // enter
    runUntilStopped(vm, 500000);
    expect(vm.status() == lava::VmStatus::kFinished,
           "launcher did not exit after enter: " + vm.error());
    const auto request = backend.files.find("/lava/menu.run");
    expect(request != backend.files.end(), "launcher did not write menu.run");
    const std::string path(request->second.begin(), request->second.end());
    expect(path == "/lava/shenzhou.lav",
           "launcher requested '" + path + "' instead of shenzhou.lav");
    const auto saved = backend.files.find("/lava/menu.pos");
    expect(saved != backend.files.end(), "launcher did not save its position");
    expect(std::string(saved->second.begin(), saved->second.end()) ==
               "kind=all\napp=shenzhou.lav\n",
           "launcher saved the wrong position/tab");

    // Relaunching the launcher after the game exits must restore the last
    // selection, even though the list is rescanned and re-sorted.
    RecordingHal hal2;
    lava::Vm vm2(hal2);
    vm2.setFileBackend(&backend);
    auto menu2 = readBinary("menu/menu.lav");
    expect(vm2.load(std::move(menu2)), "launcher relaunch rejected: " + vm2.error());
    for (int i = 0; i < 500000 && vm2.status() == lava::VmStatus::kRunning; ++i) {
        vm2.step();
    }
    expect(vm2.status() == lava::VmStatus::kWaitingForKey,
           "relaunched launcher did not wait for a key: " + vm2.error());
    vm2.injectKey(20); // up: restored shenzhou.lav -> compile.lav
    for (int i = 0; i < 500000 && vm2.status() == lava::VmStatus::kRunning; ++i) {
        vm2.step();
    }
    expect(vm2.status() == lava::VmStatus::kWaitingForKey,
           "relaunched launcher did not redraw after up: " + vm2.error());
    vm2.injectKey(13); // enter on compile.lav
    runUntilStopped(vm2, 500000);
    expect(vm2.status() == lava::VmStatus::kFinished,
           "relaunched launcher did not exit: " + vm2.error());
    const auto request2 = backend.files.find("/lava/menu.run");
    expect(request2 != backend.files.end(), "relaunched launcher wrote no request");
    const std::string path2(request2->second.begin(), request2->second.end());
    expect(path2 == "/LAVA2/compile.lav",
           "relaunched launcher requested '" + path2 +
               "' instead of /LAVA2/compile.lav");
    const auto saved2 = backend.files.find("/lava/menu.pos");
    expect(saved2 != backend.files.end(), "launcher did not save compile.lav");
    expect(std::string(saved2->second.begin(), saved2->second.end()) ==
               "kind=all\napp=compile.lav\n",
           "launcher saved the wrong position after selecting compile.lav");

    // Switching to 其它 must persist the tab identity, not just the app.
    RecordingHal hal3;
    lava::Vm vm3(hal3);
    vm3.setFileBackend(&backend);
    auto menu3 = readBinary("menu/menu.lav");
    expect(vm3.load(std::move(menu3)), "tab-restore launcher rejected: " + vm3.error());
    for (int i = 0; i < 500000 && vm3.status() == lava::VmStatus::kRunning; ++i) {
        vm3.step();
    }
    vm3.injectKey(23); // left: 全部 -> 其它
    for (int i = 0; i < 500000 && vm3.status() == lava::VmStatus::kRunning; ++i) {
        vm3.step();
    }
    const auto saved3 = backend.files.find("/lava/menu.pos");
    expect(saved3 != backend.files.end(), "launcher did not save the 其它 tab");
    expect(std::string(saved3->second.begin(), saved3->second.end()) ==
               "kind=other\napp=compile.lav\n",
           "launcher did not persist the 其它 tab");

    // A fresh launcher must reopen 其它. There compile is the first entry,
    // while in 全部 Up would select bongo instead.
    RecordingHal hal4;
    lava::Vm vm4(hal4);
    vm4.setFileBackend(&backend);
    auto menu4 = readBinary("menu/menu.lav");
    expect(vm4.load(std::move(menu4)), "tab relaunch rejected: " + vm4.error());
    for (int i = 0; i < 500000 && vm4.status() == lava::VmStatus::kRunning; ++i) {
        vm4.step();
    }
    vm4.injectKey(20); // up
    for (int i = 0; i < 500000 && vm4.status() == lava::VmStatus::kRunning; ++i) {
        vm4.step();
    }
    vm4.injectKey(13); // enter
    runUntilStopped(vm4, 500000);
    const auto request4 = backend.files.find("/lava/menu.run");
    expect(request4 != backend.files.end(), "tab relaunch wrote no request");
    const std::string path4(request4->second.begin(), request4->second.end());
    expect(path4 == "/LAVA2/compile.lav",
           "launcher did not reopen the 其它 tab: requested '" + path4 + "'");
}

} // namespace

int main() {
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        {"load_view", testLoadView},
        {"lavac_data_profile", testLavacDataProfile},
        {"load_nop_end", testLoadNopAndEnd},
        {"jnz_after_discard", testJnzAfterDiscard},
        {"jz_after_discard", testJzAfterDiscard},
        {"jz_nonzero_fallthrough", testJzNonzeroFallsThrough},
        {"goto", testGoto},
        {"invalid_files", testInvalidFiles},
        {"wide_load", testWideLoad},
        {"wide_address_beyond_64k", testWideAddressBeyond64K},
        {"wide_frame_arguments", testWideFrameArguments},
        {"idx_post_increment", testIdxPostIncrement},
        {"wide_memory_limit", testWideMemoryLimit},
        {"wide_flm_decode", testFlmDecodeWide},
        {"wide_py2gb", testPy2gbWide},
        {"wide_exec", testExecWide},
        {"host_exec_snapshot", testHostExecSnapshot},
        {"wide_string_arena", testWideStringArena},
        {"paged_data_store", testPagedDataStore},
        {"automatic_paging", testAutomaticPaging},
        {"window_sizes", testWindowSizes},
        {"screen_size_allocation_failure", testScreenSizeAllocationFailureRejectsLoad},
        {"file_backend", testFileBackendWritesRealFiles},
        {"out_of_range_branch", testOutOfRangeBranch},
        {"stack_underflow", testStackUnderflow},
        {"stack_overflow", testStackOverflow},
        {"truncated_and_unknown", testTruncatedImmediateAndUnknownOpcode},
        {"hello_program", testHelloProgram},
        {"move_load_ownership", testMoveLoadTransfersProgramBuffer},
        {"unload_releases_image", testUnloadReleasesProgramImage},
        {"unload_closes_files", testUnloadClosesBackendFiles},
        {"request_exit_closes_files", testRequestExitClosesFiles},
        {"launcher_request", testLauncherSelectsAndRequestsProgram},
        {"unterminated_string", testUnterminatedString},
        {"strcpy_destination_overflow", testStrcpyDestinationOverflow},
        {"system_call_stack_underflow", testSystemCallStackUnderflow},
        {"inject_key_requires_waiting", testInjectKeyRequiresWaiting},
        {"large_coordinates_preserved", testLargeCoordinatesPreserved},
        {"drawing_mode_bits", testDrawingModeBits},
        {"zero_header_defaults", testZeroHeaderDefaults},
        {"init_block_copies_data", testInitBlockCopiesData},
        {"function_call_and_return", testFunctionCallAndReturn},
        {"strcpy_and_tagged_pointer", testStrcpyAndTaggedPointer},
        {"variable_reads", testVariableReads},
        {"arithmetic_and_comparison", testArithmeticAndComparison},
        {"rectangle_syscalls", testRectangleSyscalls},
        {"lea_and_store", testLeaAndStore},
        {"held_key_getchar", testHeldKeySatisfiesGetchar},
        {"pending_key_not_overwritten", testUnreadPendingKeyIsNotOverwritten},
        {"released_key_getchar", testReleasedKeyStillDeliversPending},
        {"consumed_key_once", testConsumedKeyIsNotDeliveredTwice},
        {"releasekey_rearms", testReleaseKeyRearmsHeldKey},
        {"file_syscalls_stub", testFileSyscallsWithoutStorage},
        {"file_close_read_write_stubs", testFileCloseReadWriteStubs},
        {"file_seek_tell_byte_io", testFileSeekTellAndByteIo},
        {"releasekey_keeps_files", testReleaseKeyKeepsOpenFiles},
        {"file_large_read", testVirtualFileLargeRead},
        {"seek_returns_new_position", testSeekReturnsNewPosition},
        {"helper_call_arguments", testRepeatedHelperCallArguments},
        {"word_local_pointer", testWordLocalStringPointer},
        {"text_layer_console", testTextLayerPutcharPrintfUpdate},
        {"text_layer_gb2312", testTextLayerGb2312Cells},
        {"address_arithmetic", testAddressArithmeticOpcodes},
        {"sprintf_formats", testSprintfFormats},
        {"printf_consumes_arguments", testPrintfConsumesArguments},
        {"rand_deterministic", testRandDeterministic},
        {"checkkey_states", testCheckKeyStates},
        {"checkkey_released", testCheckKeyReleased},
        {"inkey_consumes", testInkeyConsumesPendingKey},
        {"releasekey_clears_pending_inkey", testReleaseKeyDiscardsPendingInkey},
        {"checkkey_level_triggered", testCheckKeyLevelTriggered},
        {"delay_updatelcd", testDelayAndUpdateLcd},
        {"gettime_layout", testGetTimeLayout},
        {"virtual_file_read", testVirtualFileRead},
        {"virtual_file_write_seek", testVirtualFileWriteAndSeek},
        {"virtual_file_missing", testMissingVirtualFileReturnsZero},
        {"untagged_store_increment", testUntaggedStoreAndIncrement},
        {"box_syscall", testBoxSyscall},
        {"circle_ellipse_syscall", testCircleEllipseSyscall},
        {"point_syscall", testPointSyscall},
        {"memory_string_syscalls", testMemoryAndStringSyscalls},
        {"xdraw_pass_through", testXdrawPassThrough},
        {"getms_scaling", testGetMsScalesMilliseconds},
        {"block_transfer", testBlockTransfer},
        {"writeblock_unaligned_x", testWriteBlockKeepsUnalignedX},
        {"strlen_syscall", testStrlenSyscall},
        {"getword_argument", testGetWordDiscardsArgument},
        {"getword_waits", testGetWordWaitsWithoutKey},
        {"character_classes", testCharacterClasses},
        {"indexed_load_negative_index", testIndexedLoadNegativeIndex},
        {"abs_syscall", testAbsSyscall},
        {"crc16_known_value", testCrc16KnownValue},
        {"secret_obfuscation", testSecretObfuscation},
        {"makedir_deletefile", testMakeDirAndDeleteFile},
        {"chdir_relative_fopen", testChDirResolvesRelativeFopen},
        {"working_directory", testWorkingDirectoryResolvesRelativeFile},
        {"getpoint_pixel", testGetPointReadsPixel},
        {"sin_cos_syscall", testSinCosSyscall},
        {"findfile_getfilenum", testFindFileAndGetFileNum},
        {"beep_no_argument", testBeepTakesNoArgument},
        {"virtual_clock", testVirtualClock},
        {"filelist_selector", testFileListSelector},
        {"strcmp_normalized", testStrcmpNormalized},
        {"shift_out_of_range", testShiftOutOfRange},
    };
    int passed = 0;
    try {
        for (const auto& [name, test] : tests) {
            test();
            ++passed;
            std::cout << "PASS " << name << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
    std::cout << passed << " C++ tests passed\n";
    return 0;
}
