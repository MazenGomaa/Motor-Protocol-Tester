#pragma once
#include <cstddef>
#include <cstdint>
#include "../storage/settings_store.h"
#include "../input/pots.h"
#include "../drivers/speedometer.h"
#include "../drivers/stepper_output.h"
#include "test_common.h"

class StepperTest {
public:
    void begin(SettingsStore* store, Pots* pots, Speedometer* speedometer, StepperOutput* output);
    void onEnterRunning(uint32_t nowMs);
    void onExitRunning();

    // Row order: Back(0), Range(1), Speedometer Enable(2), Auto Test Speed(3), Auto Test(4).
    uint8_t configRowCount() const { return 5; }
    uint8_t backRowIndex() const { return 0; }
    uint8_t autoTestRowIndex() const { return 4; }

    void getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                       char* valueOut, size_t valueLen) const;
    void editRotate(uint8_t rowIndex, int8_t delta);
    void editCommit(uint8_t rowIndex);

    // True for rows that pick from a fixed list of choices — only the
    // Range row (1). The caller renders a highlighted choice-list screen
    // instead of the normal single-value ConfigEdit screen, same pattern
    // ESC's Protocol/Frequency rows already use.
    bool isChoiceRow(uint8_t rowIndex) const { return rowIndex == 1; }

    // Fills options[0..*optionCountOut) with the Range row's choice list
    // ("5-500"/"500-5K"/"5K-50K"/"Full") and *currentIndexOut with which
    // one is selected. Only valid when isChoiceRow(rowIndex) is true.
    void getChoiceOptions(uint8_t rowIndex, char options[][12], uint8_t maxOptions,
                           uint8_t* optionCountOut, uint8_t* currentIndexOut) const;

    void toggleAutoTest(uint32_t nowMs);
    bool autoTestRunning() const { return autoSweep_.running(); }

    void tick(uint32_t nowMs);
    void getRunningLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const;

    // Called when the encoder rotates while sitting on this test's Running
    // screen (see main.cpp's delta-routing chain) — sets (not toggles)
    // direction: positive delta = clockwise, negative = counter-clockwise.
    // No-op while Auto Test is running (it owns direction — reverses it
    // every full sweep cycle instead, see tick()).
    void handleDirectionRotate(int8_t delta);

    // Coarse/fine pot control (Pot1=coarse, Pot2=fine): fraction is the
    // fine pot's total (peak-to-peak) swing as a fraction of the full
    // range, pushed live from the global Settings value.
    void setFineRangeFraction(float fraction) { fineRangeFraction_ = fraction; }

private:
    void ensureAttached();
    void detachIfIdle();

    SettingsStore* store_ = nullptr;
    Pots* pots_ = nullptr;
    Speedometer* speedometer_ = nullptr;
    StepperOutput* output_ = nullptr;
    StepperConfig config_;
    AutoSweep autoSweep_;
    bool attached_ = false;
    bool clockwise_ = true;
    uint16_t lastSps_ = 0;
    float fineRangeFraction_ = 0.1f;
};
