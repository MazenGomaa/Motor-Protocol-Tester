#pragma once
#include <cstddef>
#include <cstdint>
#include <ESP32Servo.h>
#include "../storage/settings_store.h"
#include "../input/pots.h"
#include "../drivers/speedometer.h"
#include "test_common.h"

class ServoTest {
public:
    void begin(SettingsStore* store, Pots* pots, Speedometer* speedometer);
    void onEnterRunning(uint32_t nowMs);
    void onExitRunning();

    // Row order: Back, PWM Freq, Speedo Enable, Auto Test Speed, Auto Test
    // (the shared/global settings) up top for quick access, then the 12
    // per-channel rows (Type/Min/Max/Trim x3) below.
    uint8_t configRowCount() const { return 17; }
    uint8_t backRowIndex() const { return 0; }
    uint8_t autoTestRowIndex() const { return 4; }

    void getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                       char* valueOut, size_t valueLen) const;
    void editRotate(uint8_t rowIndex, int8_t delta);
    void editCommit(uint8_t rowIndex);

    void toggleAutoTest(uint32_t nowMs);
    bool autoTestRunning() const { return autoSweep_.running(); }

    void tick(uint32_t nowMs);
    void getRunningLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const;

private:
    void ensureAttached();
    void detachIfIdle();

    SettingsStore* store_ = nullptr;
    Pots* pots_ = nullptr;
    Speedometer* speedometer_ = nullptr;
    ServoConfig config_;
    AutoSweep autoSweep_;
    Servo servos_[3];
    bool attached_ = false;
    uint16_t lastPulseUs_[3] = {0, 0, 0};
    int16_t lastDegreesOrSpeed_[3] = {0, 0, 0};
};
