#include "test_common.h"

void ArmGate::reset(uint16_t potValueAtEntry, uint16_t thresholdCounts) {
    entryValue_ = potValueAtEntry;
    threshold_ = thresholdCounts;
    armed_ = false;
}

bool ArmGate::checkAndUpdate(uint16_t currentPotValue) {
    if (!armed_) {
        int32_t diff = static_cast<int32_t>(currentPotValue) - static_cast<int32_t>(entryValue_);
        if (diff < 0) diff = -diff;
        if (diff >= static_cast<int32_t>(threshold_)) armed_ = true;
    }
    return armed_;
}

void AutoSweep::start(uint32_t nowMs, float sweepSeconds) {
    running_ = true;
    startMs_ = nowMs;
    sweepSeconds_ = sweepSeconds > 0.01f ? sweepSeconds : 0.01f;
    cycleCompleted_ = false;
    lastPhaseCount_ = 0;
}

void AutoSweep::stop() {
    running_ = false;
}

float AutoSweep::update(uint32_t nowMs) {
    if (!running_) return 0.0f;

    float elapsedSec = static_cast<float>(nowMs - startMs_) / 1000.0f;
    float periodSec = sweepSeconds_ * 2.0f;
    uint32_t phaseCount = static_cast<uint32_t>(elapsedSec / periodSec);
    if (phaseCount > lastPhaseCount_) {
        cycleCompleted_ = true;
        lastPhaseCount_ = phaseCount;
    }

    float t = elapsedSec - static_cast<float>(phaseCount) * periodSec; // 0..periodSec
    float frac = t / sweepSeconds_; // 0..2
    return frac <= 1.0f ? frac : (2.0f - frac);
}

bool AutoSweep::consumeCycleCompleted() {
    bool v = cycleCompleted_;
    cycleCompleted_ = false;
    return v;
}

float computeCoarseFineFraction(uint16_t coarseRaw, uint16_t fineRaw, float fineRangeFraction) {
    // fineRangeFraction is the fine pot's total (peak-to-peak) swing, so its
    // authority around the coarse position is +/-halfRange. Coarse is
    // scaled into [halfRange, 1-halfRange] instead of the full [0,1] range,
    // reserving headroom at each end so the fine pot always has its full
    // +/-halfRange of authority regardless of where coarse sits — otherwise,
    // whenever coarse sat near an extreme, half of fine's range would push
    // past 0 or 1 and get clamped away entirely (confirmed on hardware:
    // fine did nothing for half its rotation when coarse was at minimum).
    // The combined result can still reach the true 0 and 1 extremes when
    // coarse and fine are both at their matching extreme.
    float halfRange = fineRangeFraction * 0.5f;
    float coarseFrac = static_cast<float>(coarseRaw) / 4095.0f; // 0..1
    float coarseScaled = halfRange + coarseFrac * (1.0f - 2.0f * halfRange);
    float fineCentered = (static_cast<float>(fineRaw) - 2047.5f) / 2047.5f; // -1..+1
    float frac = coarseScaled + fineCentered * halfRange;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    return frac;
}
