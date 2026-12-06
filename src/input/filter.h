#pragma once
#include <cstdint>

class EmaDeadzoneFilter {
public:
    EmaDeadzoneFilter(float alpha, uint16_t deadzoneCounts, uint16_t maxCounts);
    uint16_t update(uint16_t rawValue);
    uint16_t value() const { return static_cast<uint16_t>(smoothed_); }
    void setAlpha(float alpha) { alpha_ = alpha; }
    void setDeadzone(uint16_t deadzoneCounts) { deadzoneCounts_ = deadzoneCounts; }

private:
    float alpha_;
    uint16_t deadzoneCounts_;
    uint16_t maxCounts_;
    float smoothed_ = 0.0f;
    bool initialized_ = false;
};
