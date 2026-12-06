#include "esc_output.h"
#include <driver/ledc.h>

namespace {
// Highest-numbered LEDC timer/channel, deliberately distinct from
// ESP32Servo's internal allocation (used by ServoTest, already committed).
// Verified: ESP32Servo's index-based allocator covers 16 indices total
// (8 in LEDC_HIGH_SPEED_MODE, 8 in LEDC_LOW_SPEED_MODE); with 3 same-
// frequency servo attachments (ServoTest's actual call pattern —
// setPeriodHertz() with one shared frequency before each attach()),
// the allocator only reaches index 8 at most, which decodes to
// LEDC_LOW_SPEED_MODE / channel 0 / timer 0. LEDC_LOW_SPEED_MODE channel
// 7 / timer 3 (used here) is never reached, so there is no collision.
constexpr ledc_channel_t kLedcChannel = LEDC_CHANNEL_7;
constexpr ledc_timer_t kLedcTimer = LEDC_TIMER_3;
}  // namespace

void EscOutput::begin(uint8_t pin) {
    pin_ = pin;
    dshot_.begin(pin);
}

void EscOutput::setPwmProtocol(uint16_t pwmFrequencyHz) {
    if (dshotActive_) {
        dshot_.end();
        dshotActive_ = false;
    }
    protocol_ = EscProtocol::Pwm;
    currentFreqHz_ = pwmFrequencyHz;
    currentDutyResolution_ = computeDutyResolution(pwmFrequencyHz);

    ledc_timer_config_t timerConf = {};
    timerConf.speed_mode = LEDC_LOW_SPEED_MODE;
    timerConf.duty_resolution = currentDutyResolution_;
    timerConf.timer_num = kLedcTimer;
    timerConf.freq_hz = pwmFrequencyHz;
    timerConf.clk_cfg = LEDC_AUTO_CLK;
    ledc_timer_config(&timerConf);

    ledc_channel_config_t channelConf = {};
    channelConf.gpio_num = pin_;
    channelConf.speed_mode = LEDC_LOW_SPEED_MODE;
    channelConf.channel = kLedcChannel;
    channelConf.intr_type = LEDC_INTR_DISABLE;
    channelConf.timer_sel = kLedcTimer;
    channelConf.duty = 0;
    channelConf.hpoint = 0;
    ledc_channel_config(&channelConf);

    ledcActive_ = true;
}

void EscOutput::setDshotProtocol(DshotSpeed speed) {
    if (ledcActive_) {
        ledc_stop(LEDC_LOW_SPEED_MODE, kLedcChannel, 0);
        ledcActive_ = false;
    }
    protocol_ = EscProtocol::Dshot;
    dshot_.setSpeed(speed);
    dshotActive_ = true;
}

void EscOutput::writeMicroseconds(uint16_t us) {
    if (!ledcActive_) return;
    uint32_t periodUs = 1000000UL / currentFreqHz_;
    uint32_t maxDuty = (1UL << currentDutyResolution_) - 1;
    uint64_t duty = (static_cast<uint64_t>(us) * maxDuty) / periodUs;
    if (duty > maxDuty) duty = maxDuty;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, kLedcChannel, static_cast<uint32_t>(duty));
    ledc_update_duty(LEDC_LOW_SPEED_MODE, kLedcChannel);
}

void EscOutput::writeDshotValue(uint16_t throttleValue) {
    if (!dshotActive_) return;
    dshot_.sendFrame(throttleValue);
}

void EscOutput::end() {
    if (ledcActive_) {
        ledc_stop(LEDC_LOW_SPEED_MODE, kLedcChannel, 0);
        ledcActive_ = false;
    }
    if (dshotActive_) {
        dshot_.end();
        dshotActive_ = false;
    }
}
