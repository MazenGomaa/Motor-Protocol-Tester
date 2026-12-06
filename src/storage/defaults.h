#pragma once
#include <cstdint>

constexpr uint16_t kSettingsSchemaVersion = 1;

// Namespace names used across all Preferences access.
constexpr const char* kNamespaceServo = "servo";
constexpr const char* kNamespaceEsc = "esc";
constexpr const char* kNamespaceStepper = "stepper";
constexpr const char* kNamespacePwm = "pwm";
constexpr const char* kNamespaceGlobal = "global";

// Servo Test defaults (docs/superpowers/specs/2026-07-12-motor-tester-design.md §9.1)
constexpr bool kServoDefaultContinuous = false;
constexpr uint16_t kServoDefaultMinUs = 500;
constexpr uint16_t kServoDefaultMaxUs = 2500;
constexpr int16_t kServoDefaultCenterTrimUs = 0;
constexpr uint16_t kServoDefaultPwmFrequencyHz = 50;
constexpr bool kServoDefaultSpeedometerEnabled = false;
constexpr float kServoDefaultAutoTestSpeedSec = 2.0f;

// ESC Test (Phase 1: PWM) defaults (docs/superpowers/specs/2026-07-12-motor-tester-design.md §9.3)
constexpr uint16_t kEscDefaultArmDelayMs = 2000; // 0 = arming disabled
constexpr uint16_t kEscDefaultArmUs = 1000;
constexpr uint16_t kEscDefaultPwmFrequencyHz = 50;
constexpr uint16_t kEscDefaultMinUs = 1000;
constexpr uint16_t kEscDefaultMaxUs = 2000;
constexpr bool kEscDefaultSpeedometerEnabled = false;
constexpr float kEscDefaultAutoTestSpeedSec = 2.0f;

// ESC Test Phase 2a: named protocol enum + per-protocol defaults
// (docs/superpowers/specs/2026-07-12-esc-phase2a-oneshot-multishot-design.md)
enum class NamedEscProtocol : uint8_t {
    Pwm, Oneshot125, Oneshot42, Multishot,
    Dshot150, Dshot300, Dshot600, Dshot1200
};
constexpr uint8_t kNamedEscProtocolCount = 8;
constexpr uint8_t kEscDefaultProtocol = 0; // NamedEscProtocol::Pwm

// True for the four DShot entries — these use the RMT driver and a
// completely different config-row shape (no us/frequency concept) from
// the first four PWM-family entries, which still use kEscProtocolDefaults
// below (that table stays sized at 4 — indexed only when this is false).
constexpr bool isDshotProtocol(NamedEscProtocol p) {
    return p == NamedEscProtocol::Dshot150 || p == NamedEscProtocol::Dshot300 ||
           p == NamedEscProtocol::Dshot600 || p == NamedEscProtocol::Dshot1200;
}

struct EscProtocolDefaults {
    uint16_t minUs;
    uint16_t maxUs;
    uint16_t armUs;
    uint16_t rangeAbsMinUs;  // absolute floor for Min/Max/Arm us rotation
    uint16_t rangeAbsMaxUs;  // absolute ceiling for Min/Max/Arm us rotation
    uint16_t rangeStepUs;    // rotate step size for Min/Max/Arm us
    uint16_t rangeMinGapUs;  // required Max-Min gap
    const uint16_t* freqPresetsHz;
    uint8_t freqPresetCount;
};

constexpr uint16_t kEscFreqPresetsPwm[] = {50, 100, 200, 300};
constexpr uint16_t kEscFreqPresetsOneshot125[] = {1000, 2000, 4000};
constexpr uint16_t kEscFreqPresetsOneshot42[] = {2000, 4000, 8000};
constexpr uint16_t kEscFreqPresetsMultishot[] = {4000, 8000, 16000, 32000};

// Index matches NamedEscProtocol's enum values (Pwm=0, Oneshot125=1, ...).
// PWM's row is byte-for-byte identical to Phase 1's existing constants
// (500-2500 abs range, 10us step, 100us gap) — no behavior change for the
// already-shipped protocol. The other three rows are new: abs range gives
// headroom beyond each protocol's nominal span for experimentation, step
// size scales down with the narrower range so rotation still feels usable
// (e.g. Multishot's whole nominal span is only 20us).
//
// Deliberately sized with a literal 4, not kNamedEscProtocolCount (8) —
// this table only ever covers the PWM-family protocols. Every access site
// is guarded by isDshotProtocol(), but that's a runtime discipline; sizing
// this array to the true PWM-family count turns "someone forgets a guard"
// into a compile error instead of a null-pointer read of a zero-filled
// slot (freqPresetsHz would be nullptr for any index >= 4).
constexpr uint8_t kPwmFamilyProtocolCount = 4;
constexpr EscProtocolDefaults kEscProtocolDefaults[kPwmFamilyProtocolCount] = {
    {1000, 2000, 1000, 500, 2500, 10, 100, kEscFreqPresetsPwm, 4},
    {125, 250, 125, 50, 500, 5, 20, kEscFreqPresetsOneshot125, 3},
    {42, 84, 42, 20, 150, 2, 10, kEscFreqPresetsOneshot42, 3},
    {5, 25, 5, 2, 60, 1, 3, kEscFreqPresetsMultishot, 4},
};

// Stepper Test defaults (docs/superpowers/specs/2026-07-13-stepper-test-design.md)
// SPS floor is 5, not the master spec's original "1" — confirmed
// empirically on hardware that ledc_timer_config() cannot achieve
// frequencies below 4Hz at any duty resolution (lower resolution does
// NOT extend the floor further; LEDC's max clock divider is the actual
// constraint). 5 is the rounded, verified-working minimum.
//
// The full 5-50000 span (raised from an initial 5000 at the user's
// request, to find a connected motor's real mechanical/driver limit —
// LEDC itself isn't the constraint, confirmed cleanly hitting 312.5kHz)
// is split into three narrower Range tiers plus the full span itself:
// spreading the full span across the pot's ~4096 counts made each
// detent jump ~12 SPS, reading as jitter at low speeds. A Range
// selector lets Pot1/Pot2 operate within a much narrower window when
// fine control matters, or the full span for one continuous sweep.
enum class StepperRange : uint8_t { Low, Mid, High, Full };
constexpr uint8_t kStepperRangeCount = 4;
constexpr uint16_t kStepperRangeMinSps[kStepperRangeCount] = {5, 500, 5000, 5};
constexpr uint16_t kStepperRangeMaxSps[kStepperRangeCount] = {500, 5000, 50000, 50000};
constexpr uint8_t kStepperDefaultRange = 1; // Mid — matches the original pre-tiering default span
constexpr bool kStepperDefaultSpeedometerEnabled = false;
constexpr float kStepperDefaultAutoTestSpeedSec = 2.0f;

// General PWM Test defaults (docs/superpowers/specs/2026-07-13-pwm-test-design.md)
enum class PwmMode : uint8_t { Duty, Us };
constexpr uint8_t kPwmDefaultMode = 0; // PwmMode::Duty

// Min/Max Freq's absolute rotation floor/ceiling — confirmed empirically
// on hardware (temporary main.cpp probe harness, since reverted). The
// floor is 1Hz (every candidate down to 1Hz succeeded — PWM Test's
// dynamic duty-resolution scheme doesn't hit the same low-frequency
// clock-divider wall Stepper's fixed-8-bit scheme did, since resolution
// is capped at 16 bits well before the divider grows large enough to
// fail). The true hardware ceiling is 40,000,000Hz (exactly half the
// 80MHz APB clock — 41MHz fails because computeDutyResolution() returns
// 0 duty bits, which LEDC rejects), but that's dramatically beyond any
// real LED/motor-driver/servo use case and a fixed-step rotation can't
// practically span 1Hz-40MHz in a sane number of detents (see the
// Encoder Step section below, added after this exact problem surfaced
// during hardware verification). So the ceiling here is deliberately capped well
// below the true hardware limit — still ~30x past ESC's highest preset
// (32kHz, Multishot) — rather than exposed as-is, mirroring how ESC's
// frequency presets were chosen around real protocol needs, not raw
// hardware capability. See docs/superpowers/specs/2026-07-13-pwm-test-design.md §7.
constexpr uint32_t kPwmFreqAbsMinHz = 1;
constexpr uint32_t kPwmFreqAbsMaxHz = 1000000;
constexpr uint32_t kPwmFreqMinGapHz = 10; // required Max-Min gap, mirrors ESC's Min/Max us gap
constexpr uint32_t kPwmDefaultMinFreqHz = 50;
constexpr uint32_t kPwmDefaultMaxFreqHz = 1000;

// Encoder Step (added post-hardware-testing): a user-selectable rotation
// step for Min Freq/Max Freq, replacing the old fixed 5Hz step. A fixed
// step couldn't practically span the confirmed 1Hz-1,000,000Hz range —
// reaching the high end would take hundreds of thousands of detents.
// Min/Max us (Us mode) keeps its existing fixed step — its much smaller
// 50-20000us range never had this problem, so it's out of scope here.
constexpr uint32_t kPwmEncoderStepPresetsHz[] = {1, 10, 100, 1000};
constexpr uint8_t kPwmEncoderStepPresetCount = 4;
constexpr uint32_t kPwmDefaultEncoderStepHz = 10;

// Min/Max us (Us mode only) — same nominal servo/ESC pulse range as the
// master spec's original ESC PWM defaults.
constexpr uint16_t kPwmUsAbsMinUs = 50;
constexpr uint16_t kPwmUsAbsMaxUs = 20000;
constexpr uint16_t kPwmUsStepUs = 10;
constexpr uint16_t kPwmUsMinGapUs = 50;
constexpr uint16_t kPwmDefaultMinUs = 1000;
constexpr uint16_t kPwmDefaultMaxUs = 2000;

constexpr bool kPwmDefaultSpeedometerEnabled = false;
constexpr float kPwmDefaultAutoTestSpeedSec = 2.0f;

// Global Settings defaults (docs/superpowers/specs/2026-07-12-motor-tester-design.md §9.5)
// — shared across every test, matches the previously-hardcoded values in
// Pots/Encoder/Speedometer so making these configurable doesn't change
// default behavior.
constexpr uint8_t kGlobalDefaultPulsesPerRev = 1;
constexpr float kGlobalDefaultPotSmoothingAlpha = 0.2f;
constexpr uint16_t kGlobalDefaultPotDeadzone = 40;
constexpr uint8_t kGlobalDefaultSpeedoAveragingWindow = 4;
constexpr bool kGlobalDefaultEncoderInvert = false;
// Coarse/fine pot control (Pot1=coarse, Pot2=fine), all tests except Servo.
constexpr float kGlobalDefaultFineRangePct = 10.0f;
