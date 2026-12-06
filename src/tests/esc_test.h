#pragma once
#include <cstddef>
#include <cstdint>
#include "../storage/settings_store.h"
#include "../input/pots.h"
#include "../drivers/speedometer.h"
#include "../drivers/esc_output.h"
#include "test_common.h"

class EscTest {
public:
    void begin(SettingsStore* store, Pots* pots, Speedometer* speedometer, EscOutput* output);
    void onEnterRunning(uint32_t nowMs);
    void onExitRunning();

    // Row layout depends on which protocol family is active (see design
    // doc §2). PWM-family (Pwm/Oneshot125/Oneshot42/Multishot): Back(0),
    // ESC Protocol(1), Arm Delay(2), Arm us(3), PWM Frequency(4), Min
    // us(5), Max us(6), Speedometer(7), Auto Test Speed(8), Auto Test(9)
    // — 10 rows, unchanged from Phase 2a. DShot-family (Dshot150/300/
    // 600/1200): Back(0), ESC Protocol(1), Arm Delay(2), Speedometer(3),
    // Auto Test Speed(4), Auto Test(5) — 6 rows, no us/frequency/range
    // concept exists for a digital throttle code.
    uint8_t configRowCount() const;
    uint8_t backRowIndex() const { return 0; } // same index in both layouts
    uint8_t autoTestRowIndex() const;

    void getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                       char* valueOut, size_t valueLen) const;
    void editRotate(uint8_t rowIndex, int8_t delta);
    void editCommit(uint8_t rowIndex);

    // True for rows that pick from a fixed list of choices — the caller
    // renders a highlighted choice-list screen instead of the normal
    // single-value ConfigEdit screen. Protocol-family-dependent: row 1
    // (ESC Protocol) is always a choice row; row 4 (PWM Frequency) only
    // exists — and is only a choice row — for PWM-family protocols.
    bool isChoiceRow(uint8_t rowIndex) const;

    // Fills options[0..*optionCountOut) with this row's full choice list
    // and *currentIndexOut with which one is currently selected. Only
    // valid when isChoiceRow(rowIndex) is true. maxOptions must be >= 8
    // (ESC Protocol's list, the largest any row has).
    void getChoiceOptions(uint8_t rowIndex, char options[][12], uint8_t maxOptions,
                           uint8_t* optionCountOut, uint8_t* currentIndexOut) const;

    void toggleAutoTest(uint32_t nowMs);
    bool autoTestRunning() const { return autoSweep_.running(); }

    void tick(uint32_t nowMs);
    void getRunningLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const;

    // Coarse/fine pot control (Pot1=coarse, Pot2=fine): fraction is the
    // fine pot's total (peak-to-peak) swing as a fraction of the full
    // range, pushed live from the global Settings value.
    void setFineRangeFraction(float fraction) { fineRangeFraction_ = fraction; }

private:
    void ensureAttached(uint32_t nowMs);
    void detachIfIdle();
    // Resets Min/Max/Arm-us/Frequency to config_.protocol's defaults.
    // Only called (and only valid to call) when config_.protocol is
    // PWM-family — see the guard at its one call site in editRotate().
    void resetRangeToProtocolDefaults();
    // Shared by both family branches of editRotate() for row 1 (ESC
    // Protocol): wraps at both ends, and resets the PWM-family range
    // fields only when landing on a PWM-family protocol (never touches
    // kEscProtocolDefaults, which is sized for exactly 4 entries, unless
    // the new protocol is one of those 4).
    void rotateProtocol(int8_t delta);

    SettingsStore* store_ = nullptr;
    Pots* pots_ = nullptr;
    Speedometer* speedometer_ = nullptr;
    EscOutput* output_ = nullptr;
    EscConfig config_;
    AutoSweep autoSweep_;
    bool attached_ = false;
    bool armDelayActive_ = false;
    uint32_t armDelayStartMs_ = 0;
    uint16_t lastPulseUs_ = 0;    // PWM-family: last written pulse width
    uint16_t lastDshotValue_ = 0; // DShot-family: last written throttle code (0 or 48-2047)
    float fineRangeFraction_ = 0.1f;
};
