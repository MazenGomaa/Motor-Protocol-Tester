#pragma once
#include <Arduino.h>
#include "gesture.h"

class Button {
public:
    void begin(uint8_t pin);
    ClickGesture update(uint32_t nowMs, bool waitForDouble);

private:
    uint8_t pin_ = 0;
    bool lastRawPressed_ = false;
    uint32_t lastChangeMs_ = 0;
    static constexpr uint32_t kDebounceMs = 8;
    ClickGestureDetector detector_{350};
};
