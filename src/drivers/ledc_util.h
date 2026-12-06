#pragma once
#include <cstdint>
#include <driver/ledc.h>

// The largest LEDC duty resolution the ESP32 can support at a given
// frequency (80MHz APB clock, LEDC_AUTO_CLK), capped at 16-bit. LEDC duty
// resolution and frequency trade off against each other — 16-bit is only
// achievable up to ~1.2kHz. Shared by any driver that needs duty-value
// precision at a caller-chosen frequency (esc_output, pwm_output) — not
// needed by stepper_output, whose duty is always fixed 50%.
ledc_timer_bit_t computeDutyResolution(uint32_t freqHz);
