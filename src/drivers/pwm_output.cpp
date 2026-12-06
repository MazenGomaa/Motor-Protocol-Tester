#include "pwm_output.h"
#include "ledc_util.h"
#include <driver/ledc.h>

namespace {
// LEDC_CHANNEL_5 / LEDC_TIMER_1 — distinct from esc_output's channel 7/
// timer 3 and stepper_output's channel 6/timer 2, and from ESP32Servo's
// max reach of channel 0/timer 0 (per esc_output's existing collision-
// verification comment). Channel 5/timer 1 is unclaimed by any of them.
constexpr ledc_channel_t kLedcChannel = LEDC_CHANNEL_5;
constexpr ledc_timer_t kLedcTimer = LEDC_TIMER_1;
}  // namespace

void PwmOutput::begin(uint8_t pin) {
    pin_ = pin;
}

void PwmOutput::start(uint32_t freqHz, uint32_t maxFreqHzForResolution) {
    currentFreqHz_ = freqHz;
    dutyResolution_ = computeDutyResolution(maxFreqHzForResolution);

    ledc_timer_config_t timerConf = {};
    timerConf.speed_mode = LEDC_LOW_SPEED_MODE;
    timerConf.duty_resolution = dutyResolution_;
    timerConf.timer_num = kLedcTimer;
    timerConf.freq_hz = freqHz;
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

    active_ = true;
}

void PwmOutput::setFrequency(uint32_t freqHz) {
    if (!active_) return;
    currentFreqHz_ = freqHz;
    ledc_set_freq(LEDC_LOW_SPEED_MODE, kLedcTimer, freqHz);
}

void PwmOutput::writeMicroseconds(uint32_t us) {
    if (!active_) return;
    uint32_t periodUs = 1000000UL / currentFreqHz_;
    if (us >= periodUs) {
        // The requested pulse width doesn't fit in the period at all (Us
        // mode can reach this when Pot3's live frequency sweep shortens
        // the period below the configured Min/Max us). The LEDC duty
        // comparator can never express a literal 100% duty through the
        // normal ledc_set_duty() path — its max representable value is
        // one LSB short of the full period ((1<<res)-1 out of 1<<res),
        // leaving a razor-thin low pulse every cycle even when "clamped"
        // to max. ledc_stop() with a forced idle level bypasses the
        // comparator entirely and holds the pin genuinely, glitch-free
        // high — the standard workaround for this well-known ESP32 LEDC
        // hardware limitation (the same one that makes literal 0%/100%
        // duty unreachable via ledc_set_duty()).
        ledc_stop(LEDC_LOW_SPEED_MODE, kLedcChannel, 1);
        return;
    }
    uint32_t maxDuty = (1UL << dutyResolution_) - 1;
    uint64_t duty = (static_cast<uint64_t>(us) * maxDuty) / periodUs;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, kLedcChannel, static_cast<uint32_t>(duty));
    ledc_update_duty(LEDC_LOW_SPEED_MODE, kLedcChannel);
}

void PwmOutput::end() {
    if (!active_) return;
    ledc_stop(LEDC_LOW_SPEED_MODE, kLedcChannel, 0);
    active_ = false;
}
