#include "settings_menu.h"
#include <Arduino.h>
#include <cstdio>

void SettingsMenu::begin(SettingsStore* store, Pots* pots, Encoder* encoder, Speedometer* speedometer,
                          OtaManager* ota, EscTest* escTest, StepperTest* stepperTest, PwmTest* pwmTest) {
    store_ = store;
    pots_ = pots;
    encoder_ = encoder;
    speedometer_ = speedometer;
    ota_ = ota;
    escTest_ = escTest;
    stepperTest_ = stepperTest;
    pwmTest_ = pwmTest;
    store_->loadGlobalConfig(config_);
    applyLive();
}

void SettingsMenu::applyLive() {
    pots_->setSmoothing(config_.potSmoothingAlpha);
    pots_->setDeadzone(config_.potDeadzone);
    encoder_->setInvert(config_.encoderInvert);
    speedometer_->setPulsesPerRev(config_.pulsesPerRev);
    speedometer_->setAveragingWindow(config_.speedoAveragingWindow);
    escTest_->setFineRangeFraction(config_.fineRangePct / 100.0f);
    stepperTest_->setFineRangeFraction(config_.fineRangePct / 100.0f);
    pwmTest_->setFineRangeFraction(config_.fineRangePct / 100.0f);
}

void SettingsMenu::getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                                 char* valueOut, size_t valueLen) const {
    switch (index) {
        case 0:
            snprintf(labelOut, labelLen, "Back");
            valueOut[0] = '\0';
            break;
        case 1:
            snprintf(labelOut, labelLen, "Pot Smooth");
            snprintf(valueOut, valueLen, "%.2f", static_cast<double>(config_.potSmoothingAlpha));
            break;
        case 2:
            snprintf(labelOut, labelLen, "Pot Deadzn");
            snprintf(valueOut, valueLen, "%u", config_.potDeadzone);
            break;
        case 3:
            snprintf(labelOut, labelLen, "Fine Range");
            snprintf(valueOut, valueLen, "%.0f%%", static_cast<double>(config_.fineRangePct));
            break;
        case 4:
            snprintf(labelOut, labelLen, "Pulses/Rev");
            snprintf(valueOut, valueLen, "%u", config_.pulsesPerRev);
            break;
        case 5:
            snprintf(labelOut, labelLen, "Spdo Window");
            snprintf(valueOut, valueLen, "%u", config_.speedoAveragingWindow);
            break;
        case 6:
            snprintf(labelOut, labelLen, "Enc Invert");
            snprintf(valueOut, valueLen, "%s", config_.encoderInvert ? "On" : "Off");
            break;
        case 7:
            snprintf(labelOut, labelLen, "OTA");
            snprintf(valueOut, valueLen, "[Enter]");
            break;
        case 8:
            snprintf(labelOut, labelLen, "Reset Dflt");
            snprintf(valueOut, valueLen, "%s", resetPending_ ? "Confirm?" : "Cancel");
            break;
        default:
            labelOut[0] = '\0';
            valueOut[0] = '\0';
            break;
    }
}

void SettingsMenu::editRotate(uint8_t rowIndex, int8_t delta) {
    switch (rowIndex) {
        case 1: {
            float v = config_.potSmoothingAlpha + static_cast<float>(delta) * 0.02f;
            if (v < 0.02f) v = 0.02f;
            if (v > 1.0f) v = 1.0f;
            config_.potSmoothingAlpha = v;
            break;
        }
        case 2: {
            int32_t v = static_cast<int32_t>(config_.potDeadzone) + delta * 5;
            if (v < 0) v = 0;
            if (v > 500) v = 500;
            config_.potDeadzone = static_cast<uint16_t>(v);
            break;
        }
        case 3: {
            int32_t v = static_cast<int32_t>(config_.fineRangePct) + delta;
            if (v < 1) v = 1;
            if (v > 50) v = 50;
            config_.fineRangePct = static_cast<float>(v);
            break;
        }
        case 4: {
            int32_t v = static_cast<int32_t>(config_.pulsesPerRev) + delta;
            if (v < 1) v = 1;
            if (v > 20) v = 20;
            config_.pulsesPerRev = static_cast<uint8_t>(v);
            break;
        }
        case 5: {
            int32_t v = static_cast<int32_t>(config_.speedoAveragingWindow) + delta;
            if (v < 1) v = 1;
            if (v > 16) v = 16;
            config_.speedoAveragingWindow = static_cast<uint8_t>(v);
            break;
        }
        case 6:
            config_.encoderInvert = !config_.encoderInvert;
            break;
        // case 7 (OTA) has nothing to rotate — it's a dedicated live-status
        // screen, not a value being adjusted.
        case 8:
            resetPending_ = !resetPending_;
            break;
        default:
            break; // row 0 (Back) is not editable via this path
    }
}

void SettingsMenu::onEnterEditRow(uint8_t rowIndex) {
    if (rowIndex == otaRowIndex()) {
        ota_->setEnabled(true);
    }
}

void SettingsMenu::getOtaLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const {
    uint8_t n = 0;
    if (maxLines >= 1) {
        switch (ota_->state()) {
            case OtaState::Connecting:
                snprintf(lines[0], 21, "Connecting WiFi...");
                break;
            case OtaState::Waiting:
                snprintf(lines[0], 21, "OTA waiting");
                break;
            case OtaState::Updating:
                snprintf(lines[0], 21, "Updating...");
                break;
            default:
                snprintf(lines[0], 21, "Starting...");
                break;
        }
        n = 1;
    }
    if (maxLines >= 2) {
        if (ota_->state() == OtaState::Waiting || ota_->state() == OtaState::Updating) {
            snprintf(lines[1], 21, "IP: %s", ota_->ipAddressStr());
        } else {
            lines[1][0] = '\0';
        }
        n = 2;
    }
    *lineCountOut = n;
}

void SettingsMenu::getLiveInfo(uint8_t rowIndex, char* out, size_t outLen) const {
    switch (rowIndex) {
        case 1: case 2: case 3: // Pot Smooth, Pot Deadzone, Fine Range — show live Pot1/Pot2
            snprintf(out, outLen, "P1:%u P2:%u", pots_->value(0), pots_->value(1));
            break;
        case 4: case 5: // Pulses/Rev, Spdo Window — show live RPM
            snprintf(out, outLen, "RPM: %.0f", static_cast<double>(speedometer_->rpm()));
            break;
        default:
            out[0] = '\0';
            break;
    }
}

void SettingsMenu::editCommit(uint8_t rowIndex) {
    // The OTA row has no commit path: entering it locks the device into the
    // OTA screen for good (see main.cpp's otaLocked latch) — the only way
    // out is a successful OTA (which reboots) or a manual power cycle, so
    // this function is never called with rowIndex == otaRowIndex().
    if (rowIndex == 8) {
        bool doReset = resetPending_;
        resetPending_ = false;
        if (doReset) {
            store_->resetAllToDefaults();
            // Reboot so every module (Servo/ESC/Global) reloads truly-default
            // config from the now-freshly-written NVS, rather than trying to
            // live-reset every other module's in-RAM state from here.
            ESP.restart();
        }
        return;
    }
    store_->saveGlobalConfig(config_);
    applyLive();
}
