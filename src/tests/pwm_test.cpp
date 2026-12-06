#include "pwm_test.h"
#include <cstdio>

void PwmTest::begin(SettingsStore* store, Pots* pots, Speedometer* speedometer, PwmOutput* output) {
    store_ = store;
    pots_ = pots;
    speedometer_ = speedometer;
    output_ = output;
    store_->loadPwmConfig(config_);
    encoderFreqHz_ = config_.minFreqHz;
}

void PwmTest::ensureAttached() {
    if (attached_) return;
    output_->start(encoderFreqHz_, config_.maxFreqHz);
    attached_ = true;
}

void PwmTest::detachIfIdle() {
    if (!attached_) return;
    if (autoSweep_.running()) return; // still needed to keep sweeping
    output_->end();
    attached_ = false;
}

void PwmTest::onEnterRunning(uint32_t nowMs) {
    (void)nowMs; // no arm-delay concept for PWM Test — matches Servo/ESC/Stepper's end state
    autoSweep_.stop(); // every fresh entry into Running starts with Auto Test stopped
    ensureAttached();
}

void PwmTest::onExitRunning() {
    detachIfIdle();
}

uint8_t PwmTest::configRowCount() const { return isUsMode() ? 10 : 8; }
uint8_t PwmTest::autoTestRowIndex() const { return isUsMode() ? 9 : 7; }

namespace {
// Always shows the exact Hz value, never a lossy "k"-truncated form — at
// a 5Hz rotation step (the old fixed step, before Encoder Step existed),
// a truncated "1k"-style display showed the identical label across ~200
// consecutive detents (1000-1999Hz), making rotation look frozen. Fits
// the 10-byte value buffer exactly even at the 1,000,000Hz ceiling
// ("1000000Hz" = 9 chars + null terminator = 10).
void formatFreq(char* out, size_t outLen, uint32_t hz) {
    snprintf(out, outLen, "%luHz", static_cast<unsigned long>(hz));
}
}  // namespace

void PwmTest::getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                            char* valueOut, size_t valueLen) const {
    if (isUsMode()) {
        switch (index) {
            case 0:
                snprintf(labelOut, labelLen, "Back");
                valueOut[0] = '\0';
                break;
            case 1:
                snprintf(labelOut, labelLen, "Mode");
                snprintf(valueOut, valueLen, "Us");
                break;
            case 2:
                snprintf(labelOut, labelLen, "Enc Step");
                formatFreq(valueOut, valueLen, config_.encoderStepHz);
                break;
            case 3:
                snprintf(labelOut, labelLen, "Min Freq");
                formatFreq(valueOut, valueLen, config_.minFreqHz);
                break;
            case 4:
                snprintf(labelOut, labelLen, "Max Freq");
                formatFreq(valueOut, valueLen, config_.maxFreqHz);
                break;
            case 5:
                snprintf(labelOut, labelLen, "Min us");
                snprintf(valueOut, valueLen, "%uus", config_.minUs);
                break;
            case 6:
                snprintf(labelOut, labelLen, "Max us");
                snprintf(valueOut, valueLen, "%uus", config_.maxUs);
                break;
            case 7:
                snprintf(labelOut, labelLen, "Speedo");
                snprintf(valueOut, valueLen, "%s", config_.speedometerEnabled ? "On" : "Off");
                break;
            case 8:
                snprintf(labelOut, labelLen, "Auto Spd");
                snprintf(valueOut, valueLen, "%.1fs", static_cast<double>(config_.autoTestSpeedSec));
                break;
            case 9:
                snprintf(labelOut, labelLen, "Auto Test");
                snprintf(valueOut, valueLen, "%s", autoSweep_.running() ? "[Stop]" : "[Start]");
                break;
            default:
                labelOut[0] = '\0';
                valueOut[0] = '\0';
                break;
        }
        return;
    }

    switch (index) {
        case 0:
            snprintf(labelOut, labelLen, "Back");
            valueOut[0] = '\0';
            break;
        case 1:
            snprintf(labelOut, labelLen, "Mode");
            snprintf(valueOut, valueLen, "Duty");
            break;
        case 2:
            snprintf(labelOut, labelLen, "Enc Step");
            formatFreq(valueOut, valueLen, config_.encoderStepHz);
            break;
        case 3:
            snprintf(labelOut, labelLen, "Min Freq");
            formatFreq(valueOut, valueLen, config_.minFreqHz);
            break;
        case 4:
            snprintf(labelOut, labelLen, "Max Freq");
            formatFreq(valueOut, valueLen, config_.maxFreqHz);
            break;
        case 5:
            snprintf(labelOut, labelLen, "Speedo");
            snprintf(valueOut, valueLen, "%s", config_.speedometerEnabled ? "On" : "Off");
            break;
        case 6:
            snprintf(labelOut, labelLen, "Auto Spd");
            snprintf(valueOut, valueLen, "%.1fs", static_cast<double>(config_.autoTestSpeedSec));
            break;
        case 7:
            snprintf(labelOut, labelLen, "Auto Test");
            snprintf(valueOut, valueLen, "%s", autoSweep_.running() ? "[Stop]" : "[Start]");
            break;
        default:
            labelOut[0] = '\0';
            valueOut[0] = '\0';
            break;
    }
}

void PwmTest::getChoiceOptions(uint8_t rowIndex, char options[][12], uint8_t maxOptions,
                                uint8_t* optionCountOut, uint8_t* currentIndexOut) const {
    if (rowIndex == 1 && maxOptions >= 2) { // Mode
        snprintf(options[0], 12, "Duty");
        snprintf(options[1], 12, "Us");
        *optionCountOut = 2;
        *currentIndexOut = isUsMode() ? 1 : 0;
        return;
    }
    if (rowIndex == 2) { // Enc Step
        uint8_t count = kPwmEncoderStepPresetCount < maxOptions ? kPwmEncoderStepPresetCount : maxOptions;
        uint8_t currentIdx = 0;
        for (uint8_t i = 0; i < count; i++) {
            formatFreq(options[i], 12, kPwmEncoderStepPresetsHz[i]);
            if (kPwmEncoderStepPresetsHz[i] == config_.encoderStepHz) currentIdx = i;
        }
        *optionCountOut = count;
        *currentIndexOut = currentIdx;
        return;
    }
    *optionCountOut = 0;
    *currentIndexOut = 0;
}

void PwmTest::toggleMode() {
    config_.mode = isUsMode() ? PwmMode::Duty : PwmMode::Us;
}

void PwmTest::rotateEncoderStep(int8_t delta) {
    uint8_t idx = 0;
    for (uint8_t i = 0; i < kPwmEncoderStepPresetCount; i++) {
        if (kPwmEncoderStepPresetsHz[i] == config_.encoderStepHz) { idx = i; break; }
    }
    int32_t count = static_cast<int32_t>(kPwmEncoderStepPresetCount);
    int32_t next = (static_cast<int32_t>(idx) + delta) % count;
    if (next < 0) next += count;
    config_.encoderStepHz = kPwmEncoderStepPresetsHz[next];
}

void PwmTest::rotateMinFreq(int8_t delta) {
    int64_t step = static_cast<int64_t>(config_.encoderStepHz);
    int64_t v = static_cast<int64_t>(config_.minFreqHz) + static_cast<int64_t>(delta) * step;
    if (v < static_cast<int64_t>(kPwmFreqAbsMinHz)) v = kPwmFreqAbsMinHz;
    int64_t maxAllowed = static_cast<int64_t>(config_.maxFreqHz) - static_cast<int64_t>(kPwmFreqMinGapHz);
    if (v > maxAllowed) v = maxAllowed;
    config_.minFreqHz = static_cast<uint32_t>(v);
}

void PwmTest::rotateMaxFreq(int8_t delta) {
    int64_t step = static_cast<int64_t>(config_.encoderStepHz);
    int64_t v = static_cast<int64_t>(config_.maxFreqHz) + static_cast<int64_t>(delta) * step;
    if (v > static_cast<int64_t>(kPwmFreqAbsMaxHz)) v = kPwmFreqAbsMaxHz;
    int64_t minAllowed = static_cast<int64_t>(config_.minFreqHz) + static_cast<int64_t>(kPwmFreqMinGapHz);
    if (v < minAllowed) v = minAllowed;
    config_.maxFreqHz = static_cast<uint32_t>(v);
}

void PwmTest::rotateMinUs(int8_t delta) {
    int32_t v = static_cast<int32_t>(config_.minUs) + delta * static_cast<int32_t>(kPwmUsStepUs);
    if (v < static_cast<int32_t>(kPwmUsAbsMinUs)) v = kPwmUsAbsMinUs;
    int32_t maxAllowed = static_cast<int32_t>(config_.maxUs) - static_cast<int32_t>(kPwmUsMinGapUs);
    if (v > maxAllowed) v = maxAllowed;
    config_.minUs = static_cast<uint16_t>(v);
}

void PwmTest::rotateMaxUs(int8_t delta) {
    int32_t v = static_cast<int32_t>(config_.maxUs) + delta * static_cast<int32_t>(kPwmUsStepUs);
    if (v > static_cast<int32_t>(kPwmUsAbsMaxUs)) v = kPwmUsAbsMaxUs;
    int32_t minAllowed = static_cast<int32_t>(config_.minUs) + static_cast<int32_t>(kPwmUsMinGapUs);
    if (v < minAllowed) v = minAllowed;
    config_.maxUs = static_cast<uint16_t>(v);
}

void PwmTest::rotateAutoTestSpeed(int8_t delta) {
    float v = config_.autoTestSpeedSec + static_cast<float>(delta) * 0.1f;
    if (v < 0.5f) v = 0.5f;
    if (v > 10.0f) v = 10.0f;
    config_.autoTestSpeedSec = v;
}

void PwmTest::editRotate(uint8_t rowIndex, int8_t delta) {
    if (isUsMode()) {
        switch (rowIndex) {
            case 1: toggleMode(); break;
            case 2: rotateEncoderStep(delta); break;
            case 3: rotateMinFreq(delta); break;
            case 4: rotateMaxFreq(delta); break;
            case 5: rotateMinUs(delta); break;
            case 6: rotateMaxUs(delta); break;
            case 7: config_.speedometerEnabled = !config_.speedometerEnabled; break;
            case 8: rotateAutoTestSpeed(delta); break;
            default: break; // rows 0/9 (Back, Auto Test) are not editable via this path
        }
        return;
    }
    switch (rowIndex) {
        case 1: toggleMode(); break;
        case 2: rotateEncoderStep(delta); break;
        case 3: rotateMinFreq(delta); break;
        case 4: rotateMaxFreq(delta); break;
        case 5: config_.speedometerEnabled = !config_.speedometerEnabled; break;
        case 6: rotateAutoTestSpeed(delta); break;
        default: break; // rows 0/7 (Back, Auto Test) are not editable via this path
    }
}

void PwmTest::editCommit(uint8_t rowIndex) {
    if (rowIndex == 3 || rowIndex == 4) { // Min Freq / Max Freq — keep the encoder-set frequency in range
        if (encoderFreqHz_ < config_.minFreqHz) encoderFreqHz_ = config_.minFreqHz;
        if (encoderFreqHz_ > config_.maxFreqHz) encoderFreqHz_ = config_.maxFreqHz;
    }
    // Row 4 (Max Freq) changes duty resolution's basis — re-apply live if
    // attached, mirroring ESC's "editCommit re-applies live" pattern
    // (design doc §4). Every other row (Mode, Enc Step, Min Freq, Min/Max
    // us, Speedo, Auto Test Speed) is read fresh from config_ every
    // tick(), so no live re-apply is needed for them.
    //
    // Tears down first (end()) instead of calling start() directly on
    // top of whatever state the channel is currently in — found on
    // hardware that re-applying while the channel was mid-"saturated"
    // (forced-high via ledc_stop(), see PwmOutput::writeMicroseconds)
    // left the output unresponsive afterward. A clean end()-then-start()
    // guarantees a known-good starting state, same effect as the
    // existing manual Auto-Test-stop/restart recovery path.
    if (attached_ && rowIndex == 4) {
        output_->end();
        output_->start(lastFreqHz_, config_.maxFreqHz);
    }
    store_->savePwmConfig(config_);
}

void PwmTest::handleFrequencyRotate(int8_t delta) {
    int64_t step = static_cast<int64_t>(config_.encoderStepHz);
    int64_t v = static_cast<int64_t>(encoderFreqHz_) + static_cast<int64_t>(delta) * step;
    if (v < static_cast<int64_t>(config_.minFreqHz)) v = config_.minFreqHz;
    if (v > static_cast<int64_t>(config_.maxFreqHz)) v = config_.maxFreqHz;
    encoderFreqHz_ = static_cast<uint32_t>(v);
}

void PwmTest::toggleAutoTest(uint32_t nowMs) {
    if (autoSweep_.running()) {
        autoSweep_.stop();
        detachIfIdle();
    } else {
        ensureAttached();
        autoSweep_.start(nowMs, config_.autoTestSpeedSec);
    }
}

void PwmTest::tick(uint32_t nowMs) {
    if (!attached_) return;

    // Frequency is set live via encoder rotation while on Running (see
    // handleFrequencyRotate()) — runs every tick() regardless of Mode or
    // Auto Test state (design doc §4). Originally Pot3-driven; replaced
    // after Pot3's raw ADC noise, scaled across the wide
    // 1Hz-1,000,000Hz range, produced visible frequency jitter
    // (especially near the high end, where each ADC count could
    // represent hundreds of Hz). Uses the lightweight ledc_set_freq()
    // call under the hood, not a full timer reconfig, so this can run
    // continuously without glitching.
    output_->setFrequency(encoderFreqHz_);
    uint32_t freqHz = encoderFreqHz_;
    lastFreqHz_ = freqHz;

    float sweepFrac = autoSweep_.running() ? autoSweep_.update(nowMs) : -1.0f;
    // Auto Test only ever sweeps duty/us, never frequency (design doc §4).
    float t = sweepFrac >= 0.0f ? sweepFrac
                                 : computeCoarseFineFraction(pots_->value(0), pots_->value(1), fineRangeFraction_);

    uint32_t periodUs = 1000000UL / freqHz;
    uint32_t us;
    if (isUsMode()) {
        us = static_cast<uint32_t>(config_.minUs + t * (config_.maxUs - config_.minUs));
    } else {
        us = static_cast<uint32_t>(t * static_cast<float>(periodUs));
    }

    output_->writeMicroseconds(us);
    lastUs_ = us;
    lastSaturated_ = us >= periodUs;
    lastDutyPct_ = lastSaturated_ ? 100.0f
                                   : (periodUs > 0 ? (static_cast<float>(us) / static_cast<float>(periodUs)) * 100.0f : 0.0f);
}

void PwmTest::getRunningLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const {
    uint8_t n = 0;
    if (maxLines >= 1) {
        if (lastSaturated_) {
            snprintf(lines[0], 21, "Duty: 100%%!");
        } else {
            snprintf(lines[0], 21, "Duty: %.0f%%", static_cast<double>(lastDutyPct_));
        }
        n = 1;
    }
    if (maxLines >= 2) {
        snprintf(lines[1], 21, "us: %lu", static_cast<unsigned long>(lastUs_));
        n = 2;
    }
    if (maxLines >= 3) {
        snprintf(lines[2], 21, "Freq: %luHz", static_cast<unsigned long>(lastFreqHz_));
        n = 3;
    }
    if (config_.speedometerEnabled && speedometer_ != nullptr && maxLines >= 4) {
        snprintf(lines[3], 21, "RPM: %.0f", static_cast<double>(speedometer_->rpm()));
        n = 4;
    }
    *lineCountOut = n;
}
