#include "stepper_output.h"
#include <Arduino.h>
#include <driver/ledc.h>

namespace {
// LEDC_CHANNEL_6 per the master pinout note (GPIO17 = Stepper Step).
// Distinct from ESP32Servo's allocation (Servo's 3 same-frequency
// attachments only ever reach LEDC_LOW_SPEED_MODE/channel0/timer0, per
// esc_output's existing verification comment) and esc_output's own
// channel 7/timer 3. Timer 2 is unused by both.
constexpr ledc_channel_t kLedcChannel = LEDC_CHANNEL_6;
constexpr ledc_timer_t kLedcTimer = LEDC_TIMER_2;
// Fixed resolution — the step waveform is always 50% duty, only
// frequency carries meaning. Confirmed on hardware (design doc §4) that
// 8-bit resolution cleanly covers 5-5000Hz; a lower resolution does NOT
// extend the achievable floor further (LEDC's max clock divider is the
// real constraint, not duty headroom) — do not "optimize" this down.
constexpr ledc_timer_bit_t kDutyResolution = LEDC_TIMER_8_BIT;
constexpr uint32_t kHalfDuty = 128; // 50% of 8-bit (256) resolution
}  // namespace

void StepperOutput::begin(uint8_t stepPin, uint8_t dirPin) {
    stepPin_ = stepPin;
    dirPin_ = dirPin;
    pinMode(dirPin_, OUTPUT);
}

void StepperOutput::start(uint16_t initialSps) {
    ledc_timer_config_t timerConf = {};
    timerConf.speed_mode = LEDC_LOW_SPEED_MODE;
    timerConf.duty_resolution = kDutyResolution;
    timerConf.timer_num = kLedcTimer;
    timerConf.freq_hz = initialSps;
    timerConf.clk_cfg = LEDC_AUTO_CLK;
    ledc_timer_config(&timerConf);

    ledc_channel_config_t channelConf = {};
    channelConf.gpio_num = stepPin_;
    channelConf.speed_mode = LEDC_LOW_SPEED_MODE;
    channelConf.channel = kLedcChannel;
    channelConf.intr_type = LEDC_INTR_DISABLE;
    channelConf.timer_sel = kLedcTimer;
    channelConf.duty = kHalfDuty;
    channelConf.hpoint = 0;
    ledc_channel_config(&channelConf);

    active_ = true;
}

void StepperOutput::setStepsPerSecond(uint16_t sps) {
    if (!active_) return;
    ledc_set_freq(LEDC_LOW_SPEED_MODE, kLedcTimer, sps);
}

void StepperOutput::setDirection(bool clockwise) {
    digitalWrite(dirPin_, clockwise ? HIGH : LOW);
}

void StepperOutput::end() {
    if (!active_) return;
    ledc_stop(LEDC_LOW_SPEED_MODE, kLedcChannel, 0);
    active_ = false;
}
