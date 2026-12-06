#pragma once
#include <Arduino.h>

class Encoder {
public:
    void begin(uint8_t pinA, uint8_t pinB, bool invert);
    int8_t takeDelta();
    void setInvert(bool invert) { invert_ = invert; }

private:
    static void IRAM_ATTR isrTrampoline();
    void IRAM_ATTR handleInterrupt();

    uint8_t pinA_ = 0, pinB_ = 0;
    bool invert_ = false;
    volatile int8_t delta_ = 0;
    volatile uint8_t lastState_ = 0;

    static Encoder* instance_; // single encoder in this project; simplifies ISR trampoline
};
