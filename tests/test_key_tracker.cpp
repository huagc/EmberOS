#include "key_tracker.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void testFirstPress() {
    lava::KeyTracker tracker;
    expect(tracker.update({65}) == std::vector<int32_t>{65}, "first press lost");
}

void testHeldKeyIsNotRepeated() {
    lava::KeyTracker tracker;
    tracker.update({65});
    expect(tracker.update({65}).empty(), "held key repeated");
}

void testNewKeyInChord() {
    lava::KeyTracker tracker;
    tracker.update({65});
    expect(tracker.update({65, 66}) == std::vector<int32_t>{66}, "new chord key missing");
}

void testReleaseDoesNotProduceKey() {
    lava::KeyTracker tracker;
    tracker.update({65, 66});
    expect(tracker.update({66}).empty(), "release produced a key");
}

void testSameCountReplacement() {
    lava::KeyTracker tracker;
    tracker.update({65});
    expect(tracker.update({66}) == std::vector<int32_t>{66}, "replacement key missed");
    expect(tracker.update({65}) == std::vector<int32_t>{65}, "reverse replacement missed");
}

void testDuplicatesAreSuppressed() {
    lava::KeyTracker tracker;
    expect(tracker.update({65, 65}) == std::vector<int32_t>{65}, "duplicate reported twice");
    expect(tracker.update({65}).empty(), "duplicate held repeated");
}

} // namespace

int main() {
    const std::vector<std::pair<const char*, void(*)()>> tests = {
        {"first_press", testFirstPress},
        {"held_key_not_repeated", testHeldKeyIsNotRepeated},
        {"new_key_in_chord", testNewKeyInChord},
        {"release_no_key", testReleaseDoesNotProduceKey},
        {"same_count_replacement", testSameCountReplacement},
        {"duplicates_suppressed", testDuplicatesAreSuppressed},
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
    std::cout << passed << " key tracker tests passed\n";
    return 0;
}
