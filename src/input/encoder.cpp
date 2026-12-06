#include "encoder.h"

Encoder* Encoder::instance_ = nullptr;

// Quarter-step quadrature table indexed by (lastState<<2 | newState).
// Returns +1, -1, or 0 for invalid/no-motion transitions.
static const int8_t kQuadTable[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

void Encoder::begin(uint8_t pinA, uint8_t pinB, bool invert) {
    pinA_ = pinA;
    pinB_ = pinB;
    invert_ = invert;
    instance_ = this;

    pinMode(pinA_, INPUT_PULLUP);
    pinMode(pinB_, INPUT_PULLUP);
    lastState_ = (digitalRead(pinA_) << 1) | digitalRead(pinB_);

    attachInterrupt(digitalPinToInterrupt(pinA_), isrTrampoline, CHANGE);
    attachInterrupt(digitalPinToInterrupt(pinB_), isrTrampoline, CHANGE);
}

void IRAM_ATTR Encoder::isrTrampoline() {
    if (instance_) instance_->handleInterrupt();
}

void IRAM_ATTR Encoder::handleInterrupt() {
    uint8_t newState = (digitalRead(pinA_) << 1) | digitalRead(pinB_);
    uint8_t index = (lastState_ << 2) | newState;
    int8_t step = kQuadTable[index];
    if (invert_) step = -step;
    delta_ += step;
    lastState_ = newState;
}

int8_t Encoder::takeDelta() {
    noInterrupts();
    int8_t d = delta_;
    delta_ = 0;
    interrupts();
    return d;
}
