#include "esc_test.h"
#include <cstdio>

void EscTest::begin(SettingsStore* store, Pots* pots, Speedometer* speedometer, EscOutput* output) {
    store_ = store;
    pots_ = pots;
    speedometer_ = speedometer;
    output_ = output;
    store_->loadEscConfig(config_);
}

namespace {
DshotSpeed dshotSpeedFor(NamedEscProtocol p) {
    switch (p) {
        case NamedEscProtocol::Dshot150: return DshotSpeed::Dshot150;
        case NamedEscProtocol::Dshot300: return DshotSpeed::Dshot300;
        case NamedEscProtocol::Dshot600: return DshotSpeed::Dshot600;
        case NamedEscProtocol::Dshot1200: return DshotSpeed::Dshot1200;
        default: return DshotSpeed::Dshot300; // unreachable: only called when isDshotProtocol() is true
    }
}
}  // namespace

void EscTest::ensureAttached(uint32_t nowMs) {
    if (attached_) return;
    if (isDshotProtocol(config_.protocol)) {
        output_->setDshotProtocol(dshotSpeedFor(config_.protocol));
    } else {
        output_->setPwmProtocol(config_.pwmFrequencyHz);
    }
    attached_ = true;
    if (config_.armDelayMs == 0) {
        armDelayActive_ = false; // arming disabled — respond to pot immediately
    } else {
        armDelayActive_ = true;
        armDelayStartMs_ = nowMs;
    }
}

void EscTest::detachIfIdle() {
    if (!attached_) return;
    if (autoSweep_.running()) return; // still needed to keep sweeping
    output_->end();
    attached_ = false;
    armDelayActive_ = false; // next attach re-arms from a clean state
}

void EscTest::onEnterRunning(uint32_t nowMs) {
    autoSweep_.stop(); // every fresh entry into Running starts with Auto Test stopped
    ensureAttached(nowMs);
}

void EscTest::onExitRunning() {
    detachIfIdle();
}

namespace {
const char* protocolName(NamedEscProtocol p) {
    switch (p) {
        case NamedEscProtocol::Pwm: return "PWM";
        case NamedEscProtocol::Oneshot125: return "OShot125";
        case NamedEscProtocol::Oneshot42: return "OShot42";
        case NamedEscProtocol::Multishot: return "Multishot";
        case NamedEscProtocol::Dshot150: return "DShot150";
        case NamedEscProtocol::Dshot300: return "DShot300";
        case NamedEscProtocol::Dshot600: return "DShot600";
        case NamedEscProtocol::Dshot1200: return "DShot1200";
    }
    return "?";
}
}  // namespace

uint8_t EscTest::configRowCount() const {
    return isDshotProtocol(config_.protocol) ? 6 : 10;
}

uint8_t EscTest::autoTestRowIndex() const {
    return isDshotProtocol(config_.protocol) ? 5 : 9;
}

bool EscTest::isChoiceRow(uint8_t rowIndex) const {
    if (isDshotProtocol(config_.protocol)) {
        return rowIndex == 1; // no PWM Frequency row exists for DShot
    }
    return rowIndex == 1 || rowIndex == 4;
}

void EscTest::getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                            char* valueOut, size_t valueLen) const {
    if (isDshotProtocol(config_.protocol)) {
        switch (index) {
            case 0:
                snprintf(labelOut, labelLen, "Back");
                valueOut[0] = '\0';
                break;
            case 1:
                snprintf(labelOut, labelLen, "ESC Proto");
                snprintf(valueOut, valueLen, "%s", protocolName(config_.protocol));
                break;
            case 2:
                snprintf(labelOut, labelLen, "Arm Delay");
                if (config_.armDelayMs == 0) {
                    snprintf(valueOut, valueLen, "Off");
                } else {
                    snprintf(valueOut, valueLen, "%ums", config_.armDelayMs);
                }
                break;
            case 3:
                snprintf(labelOut, labelLen, "Speedo");
                snprintf(valueOut, valueLen, "%s", config_.speedometerEnabled ? "On" : "Off");
                break;
            case 4:
                snprintf(labelOut, labelLen, "Auto Spd");
                snprintf(valueOut, valueLen, "%.1fs", static_cast<double>(config_.autoTestSpeedSec));
                break;
            case 5:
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
            snprintf(labelOut, labelLen, "ESC Proto");
            snprintf(valueOut, valueLen, "%s", protocolName(config_.protocol));
            break;
        case 2:
            snprintf(labelOut, labelLen, "Arm Delay");
            if (config_.armDelayMs == 0) {
                snprintf(valueOut, valueLen, "Off");
            } else {
                snprintf(valueOut, valueLen, "%ums", config_.armDelayMs);
            }
            break;
        case 3:
            snprintf(labelOut, labelLen, "Arm us");
            snprintf(valueOut, valueLen, "%uus", config_.armUs);
            break;
        case 4:
            snprintf(labelOut, labelLen, "PWM Freq");
            if (config_.pwmFrequencyHz >= 1000) {
                snprintf(valueOut, valueLen, "%uk", config_.pwmFrequencyHz / 1000);
            } else {
                snprintf(valueOut, valueLen, "%uHz", config_.pwmFrequencyHz);
            }
            break;
        case 5:
            snprintf(labelOut, labelLen, "Min");
            snprintf(valueOut, valueLen, "%uus", config_.minUs);
            break;
        case 6:
            snprintf(labelOut, labelLen, "Max");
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
}

void EscTest::getChoiceOptions(uint8_t rowIndex, char options[][12], uint8_t maxOptions,
                                uint8_t* optionCountOut, uint8_t* currentIndexOut) const {
    if (rowIndex == 1) { // ESC Protocol — every protocol, both families
        uint8_t count = kNamedEscProtocolCount < maxOptions ? kNamedEscProtocolCount : maxOptions;
        for (uint8_t i = 0; i < count; i++) {
            snprintf(options[i], 12, "%s", protocolName(static_cast<NamedEscProtocol>(i)));
        }
        *optionCountOut = count;
        *currentIndexOut = static_cast<uint8_t>(config_.protocol);
        return;
    }
    if (rowIndex == 4 && !isDshotProtocol(config_.protocol)) { // PWM Frequency — PWM-family only
        const EscProtocolDefaults& d = kEscProtocolDefaults[static_cast<uint8_t>(config_.protocol)];
        uint8_t count = d.freqPresetCount < maxOptions ? d.freqPresetCount : maxOptions;
        uint8_t currentIdx = 0;
        for (uint8_t i = 0; i < count; i++) {
            uint16_t hz = d.freqPresetsHz[i];
            if (hz >= 1000) {
                snprintf(options[i], 12, "%uk", hz / 1000);
            } else {
                snprintf(options[i], 12, "%uHz", hz);
            }
            if (hz == config_.pwmFrequencyHz) currentIdx = i;
        }
        *optionCountOut = count;
        *currentIndexOut = currentIdx;
        return;
    }
    *optionCountOut = 0;
    *currentIndexOut = 0;
}

void EscTest::resetRangeToProtocolDefaults() {
    const EscProtocolDefaults& d = kEscProtocolDefaults[static_cast<uint8_t>(config_.protocol)];
    config_.minUs = d.minUs;
    config_.maxUs = d.maxUs;
    config_.armUs = d.armUs;
    config_.pwmFrequencyHz = d.freqPresetsHz[0];
}

void EscTest::rotateProtocol(int8_t delta) {
    int32_t count = static_cast<int32_t>(kNamedEscProtocolCount);
    int32_t idx = static_cast<int32_t>(config_.protocol);
    int32_t next = (idx + delta) % count;
    if (next < 0) next += count;
    config_.protocol = static_cast<NamedEscProtocol>(next);
    if (!isDshotProtocol(config_.protocol)) {
        resetRangeToProtocolDefaults();
    }
}

void EscTest::editRotate(uint8_t rowIndex, int8_t delta) {
    if (isDshotProtocol(config_.protocol)) {
        switch (rowIndex) {
            case 1:
                rotateProtocol(delta);
                break;
            case 2: {
                int32_t v = static_cast<int32_t>(config_.armDelayMs) + delta * 100;
                if (v < 0) v = 0;
                if (v > 5000) v = 5000;
                config_.armDelayMs = static_cast<uint16_t>(v);
                break;
            }
            case 3:
                config_.speedometerEnabled = !config_.speedometerEnabled;
                break;
            case 4: {
                float v = config_.autoTestSpeedSec + static_cast<float>(delta) * 0.1f;
                if (v < 0.5f) v = 0.5f;
                if (v > 10.0f) v = 10.0f;
                config_.autoTestSpeedSec = v;
                break;
            }
            default:
                break; // rows 0/5 (Back, Auto Test) are not editable via this path
        }
        return;
    }

    switch (rowIndex) {
        case 1:
            rotateProtocol(delta);
            break;
        case 2: {
            // 0 = arming disabled entirely (step down to exactly 0 from 100, never negative).
            int32_t v = static_cast<int32_t>(config_.armDelayMs) + delta * 100;
            if (v < 0) v = 0;
            if (v > 5000) v = 5000;
            config_.armDelayMs = static_cast<uint16_t>(v);
            break;
        }
        case 3: {
            const EscProtocolDefaults& d = kEscProtocolDefaults[static_cast<uint8_t>(config_.protocol)];
            int32_t v = static_cast<int32_t>(config_.armUs) + delta * static_cast<int32_t>(d.rangeStepUs);
            if (v < d.rangeAbsMinUs) v = d.rangeAbsMinUs;
            if (v > d.rangeAbsMaxUs) v = d.rangeAbsMaxUs;
            config_.armUs = static_cast<uint16_t>(v);
            break;
        }
        case 4: { // PWM Frequency — steps through the active protocol's preset list, wrapping
            const EscProtocolDefaults& d = kEscProtocolDefaults[static_cast<uint8_t>(config_.protocol)];
            uint8_t idx = 0;
            for (uint8_t i = 0; i < d.freqPresetCount; i++) {
                if (d.freqPresetsHz[i] == config_.pwmFrequencyHz) { idx = i; break; }
            }
            int32_t count = static_cast<int32_t>(d.freqPresetCount);
            int32_t next = (static_cast<int32_t>(idx) + delta) % count;
            if (next < 0) next += count;
            config_.pwmFrequencyHz = d.freqPresetsHz[next];
            break;
        }
        case 5: {
            const EscProtocolDefaults& d = kEscProtocolDefaults[static_cast<uint8_t>(config_.protocol)];
            int32_t v = static_cast<int32_t>(config_.minUs) + delta * static_cast<int32_t>(d.rangeStepUs);
            if (v < d.rangeAbsMinUs) v = d.rangeAbsMinUs;
            int32_t maxAllowed = static_cast<int32_t>(config_.maxUs) - static_cast<int32_t>(d.rangeMinGapUs);
            if (v > maxAllowed) v = maxAllowed;
            config_.minUs = static_cast<uint16_t>(v);
            break;
        }
        case 6: {
            const EscProtocolDefaults& d = kEscProtocolDefaults[static_cast<uint8_t>(config_.protocol)];
            int32_t v = static_cast<int32_t>(config_.maxUs) + delta * static_cast<int32_t>(d.rangeStepUs);
            if (v > d.rangeAbsMaxUs) v = d.rangeAbsMaxUs;
            int32_t minAllowed = static_cast<int32_t>(config_.minUs) + static_cast<int32_t>(d.rangeMinGapUs);
            if (v < minAllowed) v = minAllowed;
            config_.maxUs = static_cast<uint16_t>(v);
            break;
        }
        case 7:
            config_.speedometerEnabled = !config_.speedometerEnabled;
            break;
        case 8: {
            float v = config_.autoTestSpeedSec + static_cast<float>(delta) * 0.1f;
            if (v < 0.5f) v = 0.5f;
            if (v > 10.0f) v = 10.0f;
            config_.autoTestSpeedSec = v;
            break;
        }
        default:
            break; // rows 0/9 (Back, Auto Test) are not editable via this path
    }
}

void EscTest::editCommit(uint8_t rowIndex) {
    // Re-apply to the live driver if Auto Test is already running and the
    // edited row affects the live output's protocol/frequency (row 1 in
    // both families; row 4 additionally, PWM-family only) — otherwise
    // the driver stays configured for whatever it was at the last attach,
    // even though config_ and the OLED already show the new value.
    bool dshot = isDshotProtocol(config_.protocol);
    bool affectsLiveOutput = dshot ? (rowIndex == 1) : (rowIndex == 1 || rowIndex == 4);
    if (attached_ && affectsLiveOutput) {
        if (dshot) {
            output_->setDshotProtocol(dshotSpeedFor(config_.protocol));
        } else {
            output_->setPwmProtocol(config_.pwmFrequencyHz);
        }
    }
    store_->saveEscConfig(config_);
}

void EscTest::toggleAutoTest(uint32_t nowMs) {
    if (autoSweep_.running()) {
        autoSweep_.stop();
        detachIfIdle();
    } else {
        ensureAttached(nowMs);
        autoSweep_.start(nowMs, config_.autoTestSpeedSec);
    }
}

void EscTest::tick(uint32_t nowMs) {
    if (!attached_) return;

    if (isDshotProtocol(config_.protocol)) {
        if (armDelayActive_) {
            output_->writeDshotValue(0); // motor-stop
            lastDshotValue_ = 0;
            if (nowMs - armDelayStartMs_ >= config_.armDelayMs) {
                armDelayActive_ = false;
            }
            return;
        }

        float sweepFrac = autoSweep_.running() ? autoSweep_.update(nowMs) : -1.0f;
        float frac = sweepFrac >= 0.0f ? sweepFrac
                                        : computeCoarseFineFraction(pots_->value(0), pots_->value(1), fineRangeFraction_);
        uint16_t value = 48 + static_cast<uint16_t>(frac * (2047 - 48) + 0.5f);
        if (value < 48) value = 48;
        if (value > 2047) value = 2047;
        output_->writeDshotValue(value);
        lastDshotValue_ = value;
        return;
    }

    if (armDelayActive_) {
        output_->writeMicroseconds(config_.armUs);
        lastPulseUs_ = config_.armUs;
        if (nowMs - armDelayStartMs_ >= config_.armDelayMs) {
            armDelayActive_ = false;
        }
        return;
    }

    float sweepFrac = autoSweep_.running() ? autoSweep_.update(nowMs) : -1.0f;
    uint16_t pulseUs;
    if (sweepFrac >= 0.0f) {
        pulseUs = static_cast<uint16_t>(config_.minUs + sweepFrac * (config_.maxUs - config_.minUs));
    } else {
        // Pot1 = coarse, Pot2 = fine (nudges +/- around the coarse position).
        float t = computeCoarseFineFraction(pots_->value(0), pots_->value(1), fineRangeFraction_);
        pulseUs = static_cast<uint16_t>(config_.minUs + t * (config_.maxUs - config_.minUs));
    }

    if (pulseUs < config_.minUs) pulseUs = config_.minUs;
    if (pulseUs > config_.maxUs) pulseUs = config_.maxUs;

    output_->writeMicroseconds(pulseUs);
    lastPulseUs_ = pulseUs;
}

void EscTest::getRunningLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const {
    if (armDelayActive_ && maxLines >= 1) {
        snprintf(lines[0], 21, "ARMING...");
        *lineCountOut = 1;
        return;
    }

    if (isDshotProtocol(config_.protocol)) {
        uint8_t n = 0;
        if (maxLines >= 1) {
            snprintf(lines[0], 21, "dshot: %u", lastDshotValue_);
            n = 1;
        }
        if (maxLines >= 2) {
            float throttlePct = lastDshotValue_ <= 48 ? 0.0f :
                static_cast<float>(lastDshotValue_ - 48) / static_cast<float>(2047 - 48) * 100.0f;
            snprintf(lines[1], 21, "throttle: %.0f%%", static_cast<double>(throttlePct));
            n = 2;
        }
        if (config_.speedometerEnabled && speedometer_ != nullptr && maxLines >= 3) {
            snprintf(lines[2], 21, "RPM: %.0f", static_cast<double>(speedometer_->rpm()));
            n = 3;
        }
        *lineCountOut = n;
        return;
    }

    uint8_t n = 0;
    if (maxLines >= 1) {
        snprintf(lines[0], 21, "us: %u", lastPulseUs_);
        n = 1;
    }
    if (maxLines >= 2) {
        float throttlePct = 0.0f;
        if (config_.maxUs > config_.minUs) {
            throttlePct = static_cast<float>(lastPulseUs_ - config_.minUs) /
                          static_cast<float>(config_.maxUs - config_.minUs) * 100.0f;
        }
        snprintf(lines[1], 21, "throttle: %.0f%%", static_cast<double>(throttlePct));
        n = 2;
    }
    if (config_.speedometerEnabled && speedometer_ != nullptr && maxLines >= 3) {
        snprintf(lines[2], 21, "RPM: %.0f", static_cast<double>(speedometer_->rpm()));
        n = 3;
    }
    *lineCountOut = n;
}
