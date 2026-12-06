#include "pots.h"

constexpr uint8_t Pots::kPins[3];

void Pots::begin() {
    analogReadResolution(12);
    for (uint8_t i = 0; i < 3; i++) pinMode(kPins[i], INPUT);
}

void Pots::update() {
    constexpr uint8_t kOversampleCount = 8;
    for (uint8_t i = 0; i < 3; i++) {
        uint32_t sum = 0;
        for (uint8_t s = 0; s < kOversampleCount; s++) {
            sum += analogRead(kPins[i]);
        }
        uint16_t raw = static_cast<uint16_t>(sum / kOversampleCount);
        values_[i] = filters_[i].update(raw);
    }
}

uint16_t Pots::value(uint8_t channel) const {
    return values_[channel];
}

void Pots::setSmoothing(float alpha) {
    for (uint8_t i = 0; i < 3; i++) filters_[i].setAlpha(alpha);
}

void Pots::setDeadzone(uint16_t deadzoneCounts) {
    for (uint8_t i = 0; i < 3; i++) filters_[i].setDeadzone(deadzoneCounts);
}
