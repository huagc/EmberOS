#include "polling_keyboard.h"

#include <algorithm>
#include <cstdio>

void PollingTca8418Reader::begin() {
    tca8418_ = std::unique_ptr<Adafruit_TCA8418>(new Adafruit_TCA8418());
    if (!tca8418_->begin()) {
        std::printf("[error] PollingTca8418Reader: TCA8418 init failed\n");
        tca8418_.reset();
        return;
    }
    // Same 7x8 matrix and remap as the stock cardputer reader.
    tca8418_->matrix(7, 8);
    tca8418_->flush();
    // No GPIO interrupt is used; events are polled from the FIFO.
    tca8418_->disableInterrupts();
}

void PollingTca8418Reader::update() {
    if (!tca8418_) return;
    // KEY_CNT is the number of events waiting in the 10-entry FIFO. Drain all
    // of them; a burst of key presses can otherwise leave events unread until
    // the next interrupt (which no longer exists in this reader).
    uint8_t count = tca8418_->available();
    if (count > 10) count = 10;
    for (uint8_t i = 0; i < count; ++i) {
        const uint8_t raw = tca8418_->getEvent();
        if (raw == 0) break;
        Event event = decode(raw);
        remap(event);
        apply(event);
    }
}

PollingTca8418Reader::Event PollingTca8418Reader::decode(uint8_t raw) {
    // Mirrors the stock TCA8418KeyboardReader: bit 7 set means press.
    Event event;
    event.press = (raw & 0x80) != 0;
    uint16_t buffer = static_cast<uint16_t>(raw & 0x7f);
    if (buffer > 0) --buffer;
    event.row = static_cast<uint8_t>(buffer / 10);
    event.col = static_cast<uint8_t>(buffer % 10);
    return event;
}

void PollingTca8418Reader::remap(Event& event) {
    // Physical ADV matrix -> Cardputer key map coordinates.
    uint8_t col = static_cast<uint8_t>(event.row * 2);
    if (event.col > 3) ++col;
    const uint8_t row = static_cast<uint8_t>((event.col + 4) % 4);
    event.row = row;
    event.col = col;
}

void PollingTca8418Reader::apply(const Event& event) {
    Point2D_t point;
    point.x = event.col;
    point.y = event.row;
    if (event.press) {
        if (std::find(_key_list.begin(), _key_list.end(), point) == _key_list.end()) {
            _key_list.push_back(point);
        }
    } else {
        const auto found = std::find(_key_list.begin(), _key_list.end(), point);
        if (found != _key_list.end()) _key_list.erase(found);
    }
}
