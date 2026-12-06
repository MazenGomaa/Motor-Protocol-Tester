// src/drivers/status_led.cpp
#include "status_led.h"

void StatusLed::begin(uint8_t pin) {
    pin_ = pin;
    pinMode(pin_, OUTPUT);
    digitalWrite(pin_, LOW);
}

void StatusLed::setArmed(bool armed) {
    digitalWrite(pin_, armed ? HIGH : LOW);
}
