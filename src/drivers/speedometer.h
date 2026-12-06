#pragma once
#include <cstdint>

class Speedometer {
public:
    Speedometer(uint8_t pulsesPerRev, uint8_t averagingWindow);
    void setPulsesPerRev(uint8_t ppr) { pulsesPerRev_ = ppr; }
    void setAveragingWindow(uint8_t windowSize);
    void addPulseTimestamp(uint32_t timestampUs);
    float rpm() const;
    void reset();

private:
    static constexpr uint8_t kMaxWindow = 16;
    uint8_t pulsesPerRev_;
    uint8_t averagingWindow_;
    uint32_t timestamps_[kMaxWindow] = {0};
    uint8_t count_ = 0; // total samples ever added, capped display via head_
    uint8_t head_ = 0;  // index of next write slot
};
