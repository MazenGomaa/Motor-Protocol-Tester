#include "filter.h"

EmaDeadzoneFilter::EmaDeadzoneFilter(float alpha, uint16_t deadzoneCounts, uint16_t maxCounts)
    : alpha_(alpha), deadzoneCounts_(deadzoneCounts), maxCounts_(maxCounts) {}

uint16_t EmaDeadzoneFilter::update(uint16_t rawValue) {
    if (!initialized_) {
        smoothed_ = static_cast<float>(rawValue);
        initialized_ = true;
    } else {
        smoothed_ += alpha_ * (static_cast<float>(rawValue) - smoothed_);
    }

    if (smoothed_ < static_cast<float>(deadzoneCounts_)) {
        return 0;
    }
    if (smoothed_ > static_cast<float>(maxCounts_ - deadzoneCounts_)) {
        return maxCounts_;
    }
    return static_cast<uint16_t>(smoothed_);
}
