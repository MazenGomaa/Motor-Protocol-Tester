#pragma once
#include <cstdint>
#include <driver/ledc.h>
#include "dshot_rmt.h"
#include "ledc_util.h"

enum class EscProtocol : uint8_t { Pwm, Dshot };

class EscOutput {
public:
    void begin(uint8_t pin);
    void setPwmProtocol(uint16_t pwmFrequencyHz);
    void setDshotProtocol(DshotSpeed speed);
    void writeMicroseconds(uint16_t us);
    void writeDshotValue(uint16_t throttleValue);
    void end();

private:
    uint8_t pin_ = 0;
    EscProtocol protocol_ = EscProtocol::Pwm;
    uint16_t currentFreqHz_ = 50;
    ledc_timer_bit_t currentDutyResolution_ = LEDC_TIMER_16_BIT;
    bool ledcActive_ = false;
    DshotRmt dshot_;
    bool dshotActive_ = false;
};
