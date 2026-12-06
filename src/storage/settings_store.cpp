#include "settings_store.h"
#include <cstdio>

bool schemaVersionRequiresReset(uint16_t storedVersion, uint16_t currentVersion) {
    return storedVersion != currentVersion;
}

#ifdef ARDUINO

void SettingsStore::begin() {
    prefs_.begin(kNamespaceGlobal, true); // read-only probe
    uint16_t stored = prefs_.getUShort("schemaVer", 0);
    prefs_.end();

    if (schemaVersionRequiresReset(stored, kSettingsSchemaVersion)) {
        resetAllToDefaults();
    }
}

void SettingsStore::resetAllToDefaults() {
    const char* namespaces[] = {
        kNamespaceServo, kNamespaceEsc, kNamespaceStepper, kNamespacePwm, kNamespaceGlobal
    };
    for (const char* ns : namespaces) {
        prefs_.begin(ns, false);
        prefs_.clear();
        prefs_.end();
    }

    prefs_.begin(kNamespaceGlobal, false);
    prefs_.putUShort("schemaVer", kSettingsSchemaVersion);
    prefs_.end();
}

void SettingsStore::loadServoConfig(ServoConfig& out) {
    prefs_.begin(kNamespaceServo, true);
    for (uint8_t i = 0; i < 3; i++) {
        char key[16];
        snprintf(key, sizeof(key), "c%dtype", i);
        out.channels[i].continuous = prefs_.getBool(key, kServoDefaultContinuous);
        snprintf(key, sizeof(key), "c%dmin", i);
        out.channels[i].minUs = prefs_.getUShort(key, kServoDefaultMinUs);
        snprintf(key, sizeof(key), "c%dmax", i);
        out.channels[i].maxUs = prefs_.getUShort(key, kServoDefaultMaxUs);
        snprintf(key, sizeof(key), "c%dtrim", i);
        out.channels[i].centerTrimUs = prefs_.getShort(key, kServoDefaultCenterTrimUs);
    }
    out.pwmFrequencyHz = prefs_.getUShort("freq", kServoDefaultPwmFrequencyHz);
    out.speedometerEnabled = prefs_.getBool("spdEn", kServoDefaultSpeedometerEnabled);
    out.autoTestSpeedSec = prefs_.getFloat("atSpeed", kServoDefaultAutoTestSpeedSec);
    prefs_.end();
}

void SettingsStore::saveServoConfig(const ServoConfig& cfg) {
    prefs_.begin(kNamespaceServo, false);
    for (uint8_t i = 0; i < 3; i++) {
        char key[16];
        snprintf(key, sizeof(key), "c%dtype", i);
        prefs_.putBool(key, cfg.channels[i].continuous);
        snprintf(key, sizeof(key), "c%dmin", i);
        prefs_.putUShort(key, cfg.channels[i].minUs);
        snprintf(key, sizeof(key), "c%dmax", i);
        prefs_.putUShort(key, cfg.channels[i].maxUs);
        snprintf(key, sizeof(key), "c%dtrim", i);
        prefs_.putShort(key, cfg.channels[i].centerTrimUs);
    }
    prefs_.putUShort("freq", cfg.pwmFrequencyHz);
    prefs_.putBool("spdEn", cfg.speedometerEnabled);
    prefs_.putFloat("atSpeed", cfg.autoTestSpeedSec);
    prefs_.end();
}

void SettingsStore::loadEscConfig(EscConfig& out) {
    prefs_.begin(kNamespaceEsc, true);
    out.protocol = static_cast<NamedEscProtocol>(prefs_.getUChar("proto", kEscDefaultProtocol));
    out.armDelayMs = prefs_.getUShort("armMs", kEscDefaultArmDelayMs);
    out.armUs = prefs_.getUShort("armUs", kEscDefaultArmUs);
    out.pwmFrequencyHz = prefs_.getUShort("freq", kEscDefaultPwmFrequencyHz);
    out.minUs = prefs_.getUShort("minUs", kEscDefaultMinUs);
    out.maxUs = prefs_.getUShort("maxUs", kEscDefaultMaxUs);
    out.speedometerEnabled = prefs_.getBool("spdEn", kEscDefaultSpeedometerEnabled);
    out.autoTestSpeedSec = prefs_.getFloat("atSpeed", kEscDefaultAutoTestSpeedSec);
    prefs_.end();
}

void SettingsStore::saveEscConfig(const EscConfig& cfg) {
    prefs_.begin(kNamespaceEsc, false);
    prefs_.putUChar("proto", static_cast<uint8_t>(cfg.protocol));
    prefs_.putUShort("armMs", cfg.armDelayMs);
    prefs_.putUShort("armUs", cfg.armUs);
    prefs_.putUShort("freq", cfg.pwmFrequencyHz);
    prefs_.putUShort("minUs", cfg.minUs);
    prefs_.putUShort("maxUs", cfg.maxUs);
    prefs_.putBool("spdEn", cfg.speedometerEnabled);
    prefs_.putFloat("atSpeed", cfg.autoTestSpeedSec);
    prefs_.end();
}

void SettingsStore::loadStepperConfig(StepperConfig& out) {
    prefs_.begin(kNamespaceStepper, true);
    out.range = static_cast<StepperRange>(prefs_.getUChar("range", kStepperDefaultRange));
    out.speedometerEnabled = prefs_.getBool("spdEn", kStepperDefaultSpeedometerEnabled);
    out.autoTestSpeedSec = prefs_.getFloat("atSpeed", kStepperDefaultAutoTestSpeedSec);
    prefs_.end();
}

void SettingsStore::saveStepperConfig(const StepperConfig& cfg) {
    prefs_.begin(kNamespaceStepper, false);
    prefs_.putUChar("range", static_cast<uint8_t>(cfg.range));
    prefs_.putBool("spdEn", cfg.speedometerEnabled);
    prefs_.putFloat("atSpeed", cfg.autoTestSpeedSec);
    prefs_.end();
}

void SettingsStore::loadPwmConfig(PwmConfig& out) {
    prefs_.begin(kNamespacePwm, true);
    out.mode = static_cast<PwmMode>(prefs_.getUChar("mode", kPwmDefaultMode));
    out.encoderStepHz = prefs_.getUInt("encStep", kPwmDefaultEncoderStepHz);
    out.minFreqHz = prefs_.getUInt("minFreq", kPwmDefaultMinFreqHz);
    out.maxFreqHz = prefs_.getUInt("maxFreq", kPwmDefaultMaxFreqHz);
    out.minUs = prefs_.getUShort("minUs", kPwmDefaultMinUs);
    out.maxUs = prefs_.getUShort("maxUs", kPwmDefaultMaxUs);
    out.speedometerEnabled = prefs_.getBool("spdEn", kPwmDefaultSpeedometerEnabled);
    out.autoTestSpeedSec = prefs_.getFloat("atSpeed", kPwmDefaultAutoTestSpeedSec);
    prefs_.end();
}

void SettingsStore::savePwmConfig(const PwmConfig& cfg) {
    prefs_.begin(kNamespacePwm, false);
    prefs_.putUChar("mode", static_cast<uint8_t>(cfg.mode));
    prefs_.putUInt("encStep", cfg.encoderStepHz);
    prefs_.putUInt("minFreq", cfg.minFreqHz);
    prefs_.putUInt("maxFreq", cfg.maxFreqHz);
    prefs_.putUShort("minUs", cfg.minUs);
    prefs_.putUShort("maxUs", cfg.maxUs);
    prefs_.putBool("spdEn", cfg.speedometerEnabled);
    prefs_.putFloat("atSpeed", cfg.autoTestSpeedSec);
    prefs_.end();
}

void SettingsStore::loadGlobalConfig(GlobalConfig& out) {
    prefs_.begin(kNamespaceGlobal, true);
    out.pulsesPerRev = prefs_.getUChar("ppr", kGlobalDefaultPulsesPerRev);
    out.potSmoothingAlpha = prefs_.getFloat("potAlpha", kGlobalDefaultPotSmoothingAlpha);
    out.potDeadzone = prefs_.getUShort("potDz", kGlobalDefaultPotDeadzone);
    out.speedoAveragingWindow = prefs_.getUChar("spdWin", kGlobalDefaultSpeedoAveragingWindow);
    out.encoderInvert = prefs_.getBool("encInv", kGlobalDefaultEncoderInvert);
    out.fineRangePct = prefs_.getFloat("fineRng", kGlobalDefaultFineRangePct);
    prefs_.end();
}

void SettingsStore::saveGlobalConfig(const GlobalConfig& cfg) {
    prefs_.begin(kNamespaceGlobal, false);
    prefs_.putUChar("ppr", cfg.pulsesPerRev);
    prefs_.putFloat("potAlpha", cfg.potSmoothingAlpha);
    prefs_.putUShort("potDz", cfg.potDeadzone);
    prefs_.putUChar("spdWin", cfg.speedoAveragingWindow);
    prefs_.putBool("encInv", cfg.encoderInvert);
    prefs_.putFloat("fineRng", cfg.fineRangePct);
    prefs_.end();
}

#endif
