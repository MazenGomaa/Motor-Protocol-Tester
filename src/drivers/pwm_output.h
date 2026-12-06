#pragma once
#include <cstdint>
#include <driver/ledc.h>

class PwmOutput {
public:
    void begin(uint8_t pin);
    // Duty resolution is computed once from maxFreqHzForResolution (the
    // configured range's Max Freq — higher frequency needs less
    // resolution, so sizing for the max keeps every in-range frequency
    // valid), then held fixed while setFrequency() sweeps live.
    void start(uint32_t freqHz, uint32_t maxFreqHzForResolution);
    void setFrequency(uint32_t freqHz); // lightweight ledc_set_freq() — call every tick() while active
    void writeMicroseconds(uint32_t us);
    void end();

private:
    uint8_t pin_ = 0;
    uint32_t currentFreqHz_ = 50;
    ledc_timer_bit_t dutyResolution_ = LEDC_TIMER_16_BIT;
    bool active_ = false;
};
