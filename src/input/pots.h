#pragma once
#include <Arduino.h>
#include "filter.h"

class Pots {
public:
    void begin();
    void update();
    uint16_t value(uint8_t channel) const;
    void setSmoothing(float alpha);
    void setDeadzone(uint16_t deadzoneCounts);

private:
    static constexpr uint8_t kPins[3] = {32, 33, 34};
    EmaDeadzoneFilter filters_[3] = {
        EmaDeadzoneFilter(0.2f, 40, 4095),
        EmaDeadzoneFilter(0.2f, 40, 4095),
        EmaDeadzoneFilter(0.2f, 40, 4095)
    };
    uint16_t values_[3] = {0, 0, 0};
};
