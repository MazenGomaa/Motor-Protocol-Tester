#pragma once
#include <cstdint>

class ArmGate {
public:
    void reset(uint16_t potValueAtEntry, uint16_t thresholdCounts);
    bool checkAndUpdate(uint16_t currentPotValue);
    bool armed() const { return armed_; }

private:
    uint16_t entryValue_ = 0;
    uint16_t threshold_ = 0;
    bool armed_ = false;
};

class AutoSweep {
public:
    void start(uint32_t nowMs, float sweepSeconds);
    void stop();
    bool running() const { return running_; }
    float update(uint32_t nowMs);
    bool consumeCycleCompleted();

private:
    bool running_ = false;
    uint32_t startMs_ = 0;
    float sweepSeconds_ = 2.0f;
    bool cycleCompleted_ = false;
    uint32_t lastPhaseCount_ = 0;
};

// Combines a coarse pot (sets the full-range position) with a fine pot
// (nudges a small offset around that position) into a single 0..1
// fraction. The fine pot is centered at its midpoint (contributes 0
// offset there); sweeping it fully shifts the result across a total span
// of fineRangeFraction (i.e. +/-fineRangeFraction/2 around the coarse
// position) — so "Fine Range %" is the total peak-to-peak swing, matching
// what the setting name implies. Shared by every test except Servo
// (Pot1=coarse, Pot2=fine), per the global "Fine Range %" setting.
float computeCoarseFineFraction(uint16_t coarseRaw, uint16_t fineRaw, float fineRangeFraction);
