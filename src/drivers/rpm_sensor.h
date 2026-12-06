// src/drivers/rpm_sensor.h
#pragma once
#include <Arduino.h>
#include "speedometer.h"

class RpmSensor {
public:
    // minPulseIntervalUs debounces the raw IR edge: any pulse arriving
    // sooner than this after the last accepted one is treated as sensor
    // noise/bounce and discarded, not fed into the speedometer average.
    // Default 2000us = max detectable rate of 500 pulses/sec (30,000 RPM
    // at 1 pulse/rev), comfortably above anything this project drives.
    void begin(uint8_t pin, Speedometer* target, uint32_t minPulseIntervalUs = 2000);

private:
    static void IRAM_ATTR isrTrampoline();
    void IRAM_ATTR handlePulse();

    uint8_t pin_ = 0;
    Speedometer* target_ = nullptr;
    uint32_t minPulseIntervalUs_ = 2000;
    volatile uint32_t lastAcceptedUs_ = 0;
    static RpmSensor* instance_;
};
