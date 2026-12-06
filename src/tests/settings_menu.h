#pragma once
#include <cstddef>
#include <cstdint>
#include "../storage/settings_store.h"
#include "../input/pots.h"
#include "../input/encoder.h"
#include "../drivers/speedometer.h"
#include "../drivers/ota_manager.h"
#include "esc_test.h"
#include "stepper_test.h"
#include "pwm_test.h"

class SettingsMenu {
public:
    void begin(SettingsStore* store, Pots* pots, Encoder* encoder, Speedometer* speedometer,
               OtaManager* ota, EscTest* escTest, StepperTest* stepperTest, PwmTest* pwmTest);

    // Row order: Back(0), Pot Smoothing(1), Pot Deadzone(2), Fine Range%(3)
    // [pot settings grouped], Pulses/Rev(4), Speedometer Averaging Window(5)
    // [speedo settings grouped], Encoder Invert(6), OTA(7, dedicated live
    // screen — not a normal rotate-a-value row), Reset Defaults(8).
    // No Auto Test row — Settings has no motor output.
    uint8_t configRowCount() const { return 9; }
    uint8_t backRowIndex() const { return 0; }
    uint8_t otaRowIndex() const { return 7; }

    void getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                       char* valueOut, size_t valueLen) const;
    void editRotate(uint8_t rowIndex, int8_t delta);
    void editCommit(uint8_t rowIndex);

    // Called the moment ConfigEdit is entered for a row (before any
    // rotate/commit). Only the OTA row does anything — starts WiFi/OTA.
    // main.cpp latches into a one-way OTA lock the moment this fires for
    // the OTA row: there is no commit/exit path back out of it (see
    // editCommit) short of a successful OTA reboot or a power cycle.
    void onEnterEditRow(uint8_t rowIndex);

    // Live tuning readout shown alongside rows 1-4 (pot/speedo settings)
    // while editing, so the user can see the effect of the change in real
    // time. Empty string for rows with no meaningful live reading.
    void getLiveInfo(uint8_t rowIndex, char* out, size_t outLen) const;

    // Live OTA status lines for the dedicated OTA screen (row 6).
    void getOtaLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const;

private:
    void applyLive();

    SettingsStore* store_ = nullptr;
    Pots* pots_ = nullptr;
    Encoder* encoder_ = nullptr;
    Speedometer* speedometer_ = nullptr;
    OtaManager* ota_ = nullptr;
    EscTest* escTest_ = nullptr;
    StepperTest* stepperTest_ = nullptr;
    PwmTest* pwmTest_ = nullptr;
    GlobalConfig config_;
    bool resetPending_ = false;
};
