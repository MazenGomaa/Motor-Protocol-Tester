// src/drivers/status_led.h
#pragma once
#include <Arduino.h>

class StatusLed {
public:
    void begin(uint8_t pin);
    void setArmed(bool armed);

private:
    uint8_t pin_ = 0;
};
