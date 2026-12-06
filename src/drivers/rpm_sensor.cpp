// src/drivers/rpm_sensor.cpp
#include "rpm_sensor.h"

RpmSensor* RpmSensor::instance_ = nullptr;

void RpmSensor::begin(uint8_t pin, Speedometer* target, uint32_t minPulseIntervalUs) {
    pin_ = pin;
    target_ = target;
    minPulseIntervalUs_ = minPulseIntervalUs;
    instance_ = this;
    pinMode(pin_, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(pin_), isrTrampoline, FALLING);
}

void IRAM_ATTR RpmSensor::isrTrampoline() {
    if (instance_) instance_->handlePulse();
}

void IRAM_ATTR RpmSensor::handlePulse() {
    uint32_t now = micros();
    if (now - lastAcceptedUs_ < minPulseIntervalUs_) return; // debounce sensor bounce/noise
    lastAcceptedUs_ = now;
    if (target_) target_->addPulseTimestamp(now);
}
