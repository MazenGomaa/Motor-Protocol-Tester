#pragma once
#include <cstdint>

class StepperOutput {
public:
    void begin(uint8_t stepPin, uint8_t dirPin);
    void start(uint16_t initialSps);      // claims LEDC channel+timer, 50% duty, sets initial frequency
    void setStepsPerSecond(uint16_t sps); // lightweight ledc_set_freq() — call every tick() while active
    void setDirection(bool clockwise);    // digitalWrite(dirPin_, clockwise ? HIGH : LOW)
    void end();                           // releases the LEDC claim

private:
    uint8_t stepPin_ = 0;
    uint8_t dirPin_ = 0;
    bool active_ = false;
};
