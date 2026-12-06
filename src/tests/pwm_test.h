#pragma once
#include <cstddef>
#include <cstdint>
#include "../storage/settings_store.h"
#include "../input/pots.h"
#include "../drivers/speedometer.h"
#include "../drivers/pwm_output.h"
#include "test_common.h"

class PwmTest {
public:
    void begin(SettingsStore* store, Pots* pots, Speedometer* speedometer, PwmOutput* output);
    void onEnterRunning(uint32_t nowMs);
    void onExitRunning();

    // Row layout depends on Mode (see design doc §3; Enc Step row added
    // post-hardware-testing to make Min/Max Freq's confirmed 1Hz-1,000,000Hz
    // range practically reachable — see defaults.h's kPwmEncoderStepPresetsHz
    // comment). Duty mode (8 rows): Back(0), Mode(1), Enc Step(2), Min
    // Freq(3), Max Freq(4), Speedometer(5), Auto Test Speed(6), Auto
    // Test(7). Us mode (10 rows): Back(0), Mode(1), Enc Step(2), Min
    // Freq(3), Max Freq(4), Min us(5), Max us(6), Speedometer(7), Auto
    // Test Speed(8), Auto Test(9).
    uint8_t configRowCount() const;
    uint8_t backRowIndex() const { return 0; } // same index in both layouts
    uint8_t autoTestRowIndex() const;

    void getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                       char* valueOut, size_t valueLen) const;
    void editRotate(uint8_t rowIndex, int8_t delta);
    void editCommit(uint8_t rowIndex);

    // True for the Mode row (1) and the Enc Step row (2) — the caller
    // renders a highlighted choice-list screen instead of the normal
    // single-value ConfigEdit screen, same pattern ESC's Protocol/PWM
    // Frequency rows use. Min Freq/Max Freq are continuous rotate rows
    // (stepped by whatever Enc Step is currently set to), not choice rows.
    bool isChoiceRow(uint8_t rowIndex) const { return rowIndex == 1 || rowIndex == 2; }

    // Fills options[0..*optionCountOut) with the given row's choice list
    // (Mode: "Duty"/"Us"; Enc Step: "1Hz"/"10Hz"/"100Hz"/"1000Hz") and
    // *currentIndexOut with which one is selected. Only valid when
    // isChoiceRow(rowIndex) is true. maxOptions must be >= 4 (Enc Step's
    // list, the largest either row has).
    void getChoiceOptions(uint8_t rowIndex, char options[][12], uint8_t maxOptions,
                           uint8_t* optionCountOut, uint8_t* currentIndexOut) const;

    void toggleAutoTest(uint32_t nowMs);
    bool autoTestRunning() const { return autoSweep_.running(); }

    void tick(uint32_t nowMs);
    void getRunningLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const;

    // Called when the encoder rotates while sitting on this test's Running
    // screen (see main.cpp's delta-routing chain) — sets frequency by
    // +/- the current Enc Step size per detent, clamped to [Min Freq, Max
    // Freq]. Replaces Pot3 entirely as the live frequency source (found
    // post-hardware-testing that Pot3's raw ADC noise, scaled across the
    // wide 1Hz-1,000,000Hz range, produced visible jitter especially near
    // the high end) — same pattern Stepper's handleDirectionRotate()
    // already established for an otherwise-idle Running-state dispatch
    // slot. Not gated on Auto Test (unlike Stepper's direction control):
    // Auto Test never owns frequency here, so this stays live regardless.
    void handleFrequencyRotate(int8_t delta);

    // Coarse/fine pot control (Pot1=coarse, Pot2=fine): fraction is the
    // fine pot's total (peak-to-peak) swing as a fraction of the full
    // range, pushed live from the global Settings value.
    void setFineRangeFraction(float fraction) { fineRangeFraction_ = fraction; }

private:
    bool isUsMode() const { return config_.mode == PwmMode::Us; }
    void ensureAttached();
    void detachIfIdle();
    void toggleMode();
    void rotateEncoderStep(int8_t delta);
    void rotateMinFreq(int8_t delta);
    void rotateMaxFreq(int8_t delta);
    void rotateMinUs(int8_t delta);
    void rotateMaxUs(int8_t delta);
    void rotateAutoTestSpeed(int8_t delta);

    SettingsStore* store_ = nullptr;
    Pots* pots_ = nullptr;
    Speedometer* speedometer_ = nullptr;
    PwmOutput* output_ = nullptr;
    PwmConfig config_;
    AutoSweep autoSweep_;
    bool attached_ = false;
    // The live, encoder-set target frequency (see handleFrequencyRotate()).
    // In-RAM only, not persisted to NVS — live-session state, same as
    // Stepper's clockwise_ direction flag, not a calibration value.
    uint32_t encoderFreqHz_ = 0;
    uint32_t lastFreqHz_ = 0;
    uint32_t lastUs_ = 0;
    float lastDutyPct_ = 0.0f;
    // True when Us mode's configured pulse width no longer fits the live
    // period — the pin is held fully high in this state (see
    // PwmOutput::writeMicroseconds), not glitching through a near-100%
    // PWM waveform. Drives a warning marker on the RUNNING screen; never
    // true in Duty mode (its fraction is mathematically bounded to
    // <=1.0, so it can't overrun the period).
    bool lastSaturated_ = false;
    float fineRangeFraction_ = 0.1f;
};
