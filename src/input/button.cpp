#include "button.h"

void Button::begin(uint8_t pin) {
    pin_ = pin;
    pinMode(pin_, INPUT_PULLUP);
    lastRawPressed_ = digitalRead(pin_) == LOW;
}

ClickGesture Button::update(uint32_t nowMs, bool waitForDouble) {
    bool rawPressed = digitalRead(pin_) == LOW; // active-low
    bool pressedEdge = false;

    if (rawPressed != lastRawPressed_ && (nowMs - lastChangeMs_) >= kDebounceMs) {
        lastChangeMs_ = nowMs;
        lastRawPressed_ = rawPressed;
        if (rawPressed) pressedEdge = true;
    }

    return detector_.update(nowMs, pressedEdge, waitForDouble);
}
