#include "ledc_util.h"

ledc_timer_bit_t computeDutyResolution(uint32_t freqHz) {
    constexpr uint32_t kApbClockHz = 80000000UL;
    uint32_t maxSteps = kApbClockHz / freqHz;
    uint8_t bits = 0;
    while (bits < 16 && (1UL << (bits + 1)) <= maxSteps) {
        bits++;
    }
    return static_cast<ledc_timer_bit_t>(bits);
}
