#pragma once
#include <cstdint>
#include "defaults.h"

// Pure logic — no Arduino/NVS dependency.
bool schemaVersionRequiresReset(uint16_t storedVersion, uint16_t currentVersion);

#ifdef ARDUINO
#include <Preferences.h>

struct ServoChannelConfig {
    bool continuous = false;
    uint16_t minUs = kServoDefaultMinUs;
    uint16_t maxUs = kServoDefaultMaxUs;
    int16_t centerTrimUs = kServoDefaultCenterTrimUs;
};

struct ServoConfig {
    ServoChannelConfig channels[3];
    uint16_t pwmFrequencyHz = kServoDefaultPwmFrequencyHz;
    bool speedometerEnabled = kServoDefaultSpeedometerEnabled;
    float autoTestSpeedSec = kServoDefaultAutoTestSpeedSec;
};

struct EscConfig {
    NamedEscProtocol protocol = NamedEscProtocol::Pwm;
    uint16_t armDelayMs = kEscDefaultArmDelayMs; // 0 = arming disabled
    uint16_t armUs = kEscDefaultArmUs;
    uint16_t pwmFrequencyHz = kEscDefaultPwmFrequencyHz;
    uint16_t minUs = kEscDefaultMinUs;
    uint16_t maxUs = kEscDefaultMaxUs;
    bool speedometerEnabled = kEscDefaultSpeedometerEnabled;
    float autoTestSpeedSec = kEscDefaultAutoTestSpeedSec;
};

struct StepperConfig {
    StepperRange range = static_cast<StepperRange>(kStepperDefaultRange);
    bool speedometerEnabled = kStepperDefaultSpeedometerEnabled;
    float autoTestSpeedSec = kStepperDefaultAutoTestSpeedSec;
};

struct PwmConfig {
    PwmMode mode = static_cast<PwmMode>(kPwmDefaultMode);
    uint32_t encoderStepHz = kPwmDefaultEncoderStepHz;
    uint32_t minFreqHz = kPwmDefaultMinFreqHz;
    uint32_t maxFreqHz = kPwmDefaultMaxFreqHz;
    uint16_t minUs = kPwmDefaultMinUs;
    uint16_t maxUs = kPwmDefaultMaxUs;
    bool speedometerEnabled = kPwmDefaultSpeedometerEnabled;
    float autoTestSpeedSec = kPwmDefaultAutoTestSpeedSec;
};

struct GlobalConfig {
    uint8_t pulsesPerRev = kGlobalDefaultPulsesPerRev;
    float potSmoothingAlpha = kGlobalDefaultPotSmoothingAlpha;
    uint16_t potDeadzone = kGlobalDefaultPotDeadzone;
    uint8_t speedoAveragingWindow = kGlobalDefaultSpeedoAveragingWindow;
    bool encoderInvert = kGlobalDefaultEncoderInvert;
    float fineRangePct = kGlobalDefaultFineRangePct;
};

class SettingsStore {
public:
    // Opens the global namespace, checks schema version; if mismatched
    // (or absent, i.e. first boot), calls resetAllToDefaults() then writes
    // the current schema version.
    void begin();
    void resetAllToDefaults();
    void loadServoConfig(ServoConfig& out);
    void saveServoConfig(const ServoConfig& cfg);
    void loadEscConfig(EscConfig& out);
    void saveEscConfig(const EscConfig& cfg);
    void loadStepperConfig(StepperConfig& out);
    void saveStepperConfig(const StepperConfig& cfg);
    void loadPwmConfig(PwmConfig& out);
    void savePwmConfig(const PwmConfig& cfg);
    void loadGlobalConfig(GlobalConfig& out);
    void saveGlobalConfig(const GlobalConfig& cfg);

private:
    Preferences prefs_;
};
#endif
