#pragma once

#include <memory>

#include "utility/Adafruit_TCA8418/Adafruit_TCA8418.h"
#include "utility/Keyboard/KeyboardReader/KeyboardReader.h"

// Polling replacement for M5Cardputer's TCA8418KeyboardReader.
//
// The stock reader only calls getEvent() when its GPIO interrupt handler has
// set a flag. If an event is queued while that flag is false and the INT line
// is already asserted, no new edge arrives and update() stops reading the
// keypad forever (the launcher then ignores every physical key while serial
// injection still works). This reader owns the controller and drains its
// 10-event FIFO on every updateKeyList() call instead, so there is no
// interrupt flag to lose.
class PollingTca8418Reader final : public KeyboardReader {
public:
    void begin() override;
    void update() override;

private:
    struct Event {
        bool press = false;
        uint8_t row = 0;
        uint8_t col = 0;
    };
    static Event decode(uint8_t raw);
    static void remap(Event& event);
    void apply(const Event& event);

    std::unique_ptr<Adafruit_TCA8418> tca8418_;
};
