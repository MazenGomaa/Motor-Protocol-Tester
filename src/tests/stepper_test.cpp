#include "stepper_test.h"
#include <cstdio>

void StepperTest::begin(SettingsStore* store, Pots* pots, Speedometer* speedometer, StepperOutput* output) {
    store_ = store;
    pots_ = pots;
    speedometer_ = speedometer;
    output_ = output;
    store_->loadStepperConfig(config_);
}

void StepperTest::ensureAttached() {
    if (attached_) return;
    output_->start(kStepperRangeMinSps[static_cast<uint8_t>(config_.range)]);
    output_->setDirection(clockwise_);
    attached_ = true;
}

void StepperTest::detachIfIdle() {
    if (!attached_) return;
    if (autoSweep_.running()) return; // still needed to keep sweeping
    output_->end();
    attached_ = false;
}

void StepperTest::onEnterRunning(uint32_t nowMs) {
    (void)nowMs; // no arm-delay concept for Stepper — see design doc §2
    autoSweep_.stop(); // every fresh entry into Running starts with Auto Test stopped
    ensureAttached();
}

void StepperTest::onExitRunning() {
    detachIfIdle();
}

namespace {
const char* stepperRangeName(StepperRange r) {
    switch (r) {
        case StepperRange::Low: return "5-500";
        case StepperRange::Mid: return "500-5K";
        case StepperRange::High: return "5K-50K";
        case StepperRange::Full: return "Full";
    }
    return "?";
}
}  // namespace

void StepperTest::getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                                char* valueOut, size_t valueLen) const {
    switch (index) {
        case 0:
            snprintf(labelOut, labelLen, "Back");
            valueOut[0] = '\0';
            break;
        case 1:
            snprintf(labelOut, labelLen, "Range");
            snprintf(valueOut, valueLen, "%s", stepperRangeName(config_.range));
            break;
        case 2:
            snprintf(labelOut, labelLen, "Speedo");
            snprintf(valueOut, valueLen, "%s", config_.speedometerEnabled ? "On" : "Off");
            break;
        case 3:
            snprintf(labelOut, labelLen, "Auto Spd");
            snprintf(valueOut, valueLen, "%.1fs", static_cast<double>(config_.autoTestSpeedSec));
            break;
        case 4:
            snprintf(labelOut, labelLen, "Auto Test");
            snprintf(valueOut, valueLen, "%s", autoSweep_.running() ? "[Stop]" : "[Start]");
            break;
        default:
            labelOut[0] = '\0';
            valueOut[0] = '\0';
            break;
    }
}

void StepperTest::getChoiceOptions(uint8_t rowIndex, char options[][12], uint8_t maxOptions,
                                    uint8_t* optionCountOut, uint8_t* currentIndexOut) const {
    if (rowIndex == 1) { // Range
        uint8_t count = kStepperRangeCount < maxOptions ? kStepperRangeCount : maxOptions;
        for (uint8_t i = 0; i < count; i++) {
            snprintf(options[i], 12, "%s", stepperRangeName(static_cast<StepperRange>(i)));
        }
        *optionCountOut = count;
        *currentIndexOut = static_cast<uint8_t>(config_.range);
        return;
    }
    *optionCountOut = 0;
    *currentIndexOut = 0;
}

void StepperTest::editRotate(uint8_t rowIndex, int8_t delta) {
    switch (rowIndex) {
        case 1: { // Range — wraps at both ends, like ESC's Protocol row
            int32_t count = static_cast<int32_t>(kStepperRangeCount);
            int32_t idx = static_cast<int32_t>(config_.range);
            int32_t next = (idx + delta) % count;
            if (next < 0) next += count;
            config_.range = static_cast<StepperRange>(next);
            break;
        }
        case 2:
            config_.speedometerEnabled = !config_.speedometerEnabled;
            break;
        case 3: {
            float v = config_.autoTestSpeedSec + static_cast<float>(delta) * 0.1f;
            if (v < 0.5f) v = 0.5f;
            if (v > 10.0f) v = 10.0f;
            config_.autoTestSpeedSec = v;
            break;
        }
        default:
            break; // rows 0/4 (Back, Auto Test) are not editable via this path
    }
}

void StepperTest::editCommit(uint8_t rowIndex) {
    (void)rowIndex;
    store_->saveStepperConfig(config_);
}

void StepperTest::toggleAutoTest(uint32_t nowMs) {
    if (autoSweep_.running()) {
        autoSweep_.stop();
        detachIfIdle();
    } else {
        ensureAttached();
        autoSweep_.start(nowMs, config_.autoTestSpeedSec);
    }
}

void StepperTest::handleDirectionRotate(int8_t delta) {
    if (autoSweep_.running()) return; // Auto Test owns direction while it's running
    if (delta > 0) clockwise_ = true;
    else if (delta < 0) clockwise_ = false;
}

void StepperTest::tick(uint32_t nowMs) {
    if (!attached_) return;

    uint16_t rangeMin = kStepperRangeMinSps[static_cast<uint8_t>(config_.range)];
    uint16_t rangeMax = kStepperRangeMaxSps[static_cast<uint8_t>(config_.range)];

    float sweepFrac = autoSweep_.running() ? autoSweep_.update(nowMs) : -1.0f;
    uint16_t sps;
    if (sweepFrac >= 0.0f) {
        sps = rangeMin + static_cast<uint16_t>(sweepFrac * (rangeMax - rangeMin));
        if (autoSweep_.consumeCycleCompleted()) {
            clockwise_ = !clockwise_; // reverse every full min-max-min sweep cycle
        }
    } else {
        // Pot1 = coarse, Pot2 = fine (nudges +/- around the coarse position).
        float t = computeCoarseFineFraction(pots_->value(0), pots_->value(1), fineRangeFraction_);
        sps = rangeMin + static_cast<uint16_t>(t * (rangeMax - rangeMin));
    }

    output_->setDirection(clockwise_);
    output_->setStepsPerSecond(sps);
    lastSps_ = sps;
}

void StepperTest::getRunningLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const {
    uint8_t n = 0;
    if (maxLines >= 1) {
        snprintf(lines[0], 21, "SPS: %u", lastSps_);
        n = 1;
    }
    if (maxLines >= 2) {
        snprintf(lines[1], 21, "Dir: %s", clockwise_ ? "CW" : "CCW");
        n = 2;
    }
    if (config_.speedometerEnabled && speedometer_ != nullptr && maxLines >= 3) {
        snprintf(lines[2], 21, "RPM: %.0f", static_cast<double>(speedometer_->rpm()));
        n = 3;
    }
    *lineCountOut = n;
}
