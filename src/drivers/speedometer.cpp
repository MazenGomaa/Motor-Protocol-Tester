#include "speedometer.h"

Speedometer::Speedometer(uint8_t pulsesPerRev, uint8_t averagingWindow)
    : pulsesPerRev_(pulsesPerRev) {
    setAveragingWindow(averagingWindow);
}

void Speedometer::setAveragingWindow(uint8_t windowSize) {
    if (windowSize < 1) windowSize = 1;
    if (windowSize > kMaxWindow) windowSize = kMaxWindow;
    averagingWindow_ = windowSize;
}

void Speedometer::addPulseTimestamp(uint32_t timestampUs) {
    timestamps_[head_] = timestampUs;
    head_ = (head_ + 1) % kMaxWindow;
    if (count_ < kMaxWindow) count_++;
}

float Speedometer::rpm() const {
    if (count_ < 2) return 0.0f;

    uint8_t samplesAvailable = count_ < kMaxWindow ? count_ : kMaxWindow;
    uint8_t intervalsAvailable = samplesAvailable - 1;
    uint8_t n = intervalsAvailable < averagingWindow_ ? intervalsAvailable : averagingWindow_;
    if (n < 1) return 0.0f;

    // Walk backwards from the most recently written sample.
    uint32_t sumUs = 0;
    uint8_t idx = (head_ + kMaxWindow - 1) % kMaxWindow; // most recent
    for (uint8_t i = 0; i < n; i++) {
        uint8_t prevIdx = (idx + kMaxWindow - 1) % kMaxWindow;
        sumUs += timestamps_[idx] - timestamps_[prevIdx];
        idx = prevIdx;
    }

    float avgPeriodUs = static_cast<float>(sumUs) / static_cast<float>(n);
    if (avgPeriodUs <= 0.0f || pulsesPerRev_ == 0) return 0.0f;
    return 60000000.0f / (avgPeriodUs * static_cast<float>(pulsesPerRev_));
}

void Speedometer::reset() {
    count_ = 0;
    head_ = 0;
}
