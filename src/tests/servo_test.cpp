#include "servo_test.h"
#include <cstdio>

namespace {
constexpr uint8_t kServoPins[3] = {14, 19, 16}; // Servo1/2/3 per pinout §2
}

void ServoTest::ensureAttached() {
    if (attached_) return;
    for (uint8_t ch = 0; ch < 3; ch++) {
        servos_[ch].setPeriodHertz(config_.pwmFrequencyHz);
        servos_[ch].attach(kServoPins[ch], 300, 3000); // matches editRotate()'s configurable Min/Max range
    }
    attached_ = true;
}

void ServoTest::detachIfIdle() {
    if (!attached_) return;
    if (autoSweep_.running()) return; // still needed to keep sweeping
    for (uint8_t ch = 0; ch < 3; ch++) {
        servos_[ch].detach();
    }
    attached_ = false;
}

void ServoTest::begin(SettingsStore* store, Pots* pots, Speedometer* speedometer) {
    store_ = store;
    pots_ = pots;
    speedometer_ = speedometer;
    store_->loadServoConfig(config_);
}

void ServoTest::onEnterRunning(uint32_t nowMs) {
    (void)nowMs;
    autoSweep_.stop();
    ensureAttached();
}

void ServoTest::onExitRunning() {
    detachIfIdle();
}

void ServoTest::getConfigRow(uint8_t index, char* labelOut, size_t labelLen,
                              char* valueOut, size_t valueLen) const {
    // Row order: Back(0), PWM Freq(1), Speedo(2), Auto Spd(3), Auto Test(4),
    // then Ch1/2/3 Type(5-7), interleaved Min/Max(8-13), Trim(14-16).
    switch (index) {
        case 0:
            snprintf(labelOut, labelLen, "Back");
            valueOut[0] = '\0';
            break;
        case 1:
            snprintf(labelOut, labelLen, "PWM Freq");
            snprintf(valueOut, valueLen, "%uHz", config_.pwmFrequencyHz);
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
        case 5: case 6: case 7: {
            uint8_t ch = index - 5;
            snprintf(labelOut, labelLen, "Ch%d Type", ch + 1);
            snprintf(valueOut, valueLen, "%s", config_.channels[ch].continuous ? "360" : "180");
            break;
        }
        case 8: case 10: case 12: {
            uint8_t ch = (index - 8) / 2;
            snprintf(labelOut, labelLen, "Ch%d Min", ch + 1);
            snprintf(valueOut, valueLen, "%uus", config_.channels[ch].minUs);
            break;
        }
        case 9: case 11: case 13: {
            uint8_t ch = (index - 9) / 2;
            snprintf(labelOut, labelLen, "Ch%d Max", ch + 1);
            snprintf(valueOut, valueLen, "%uus", config_.channels[ch].maxUs);
            break;
        }
        case 14: case 15: case 16: {
            uint8_t ch = index - 14;
            snprintf(labelOut, labelLen, "Ch%d Trim", ch + 1);
            snprintf(valueOut, valueLen, "%dus", config_.channels[ch].centerTrimUs);
            break;
        }
        default:
            labelOut[0] = '\0';
            valueOut[0] = '\0';
            break;
    }
}

void ServoTest::editRotate(uint8_t rowIndex, int8_t delta) {
    switch (rowIndex) {
        case 1: {
            int32_t v = static_cast<int32_t>(config_.pwmFrequencyHz) + delta * 5;
            if (v < 50) v = 50;
            if (v > 333) v = 333;
            config_.pwmFrequencyHz = static_cast<uint16_t>(v);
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
        case 5: case 6: case 7: {
            uint8_t ch = rowIndex - 5;
            config_.channels[ch].continuous = !config_.channels[ch].continuous;
            break;
        }
        case 8: case 10: case 12: {
            uint8_t ch = (rowIndex - 8) / 2;
            int32_t v = static_cast<int32_t>(config_.channels[ch].minUs) + delta * 10;
            if (v < 300) v = 300;
            if (v > static_cast<int32_t>(config_.channels[ch].maxUs) - 100) v = config_.channels[ch].maxUs - 100;
            config_.channels[ch].minUs = static_cast<uint16_t>(v);
            break;
        }
        case 9: case 11: case 13: {
            uint8_t ch = (rowIndex - 9) / 2;
            int32_t v = static_cast<int32_t>(config_.channels[ch].maxUs) + delta * 10;
            if (v > 3000) v = 3000;
            if (v < static_cast<int32_t>(config_.channels[ch].minUs) + 100) v = config_.channels[ch].minUs + 100;
            config_.channels[ch].maxUs = static_cast<uint16_t>(v);
            break;
        }
        case 14: case 15: case 16: {
            uint8_t ch = rowIndex - 14;
            int32_t v = static_cast<int32_t>(config_.channels[ch].centerTrimUs) + delta * 5;
            if (v < -200) v = -200;
            if (v > 200) v = 200;
            config_.channels[ch].centerTrimUs = static_cast<int16_t>(v);
            break;
        }
        default:
            break; // rows 0/4 (Back, Auto Test) are not editable via this path
    }
}

void ServoTest::editCommit(uint8_t rowIndex) {
    (void)rowIndex;
    store_->saveServoConfig(config_);
}

void ServoTest::toggleAutoTest(uint32_t nowMs) {
    if (autoSweep_.running()) {
        autoSweep_.stop();
        detachIfIdle();
    } else {
        ensureAttached();
        autoSweep_.start(nowMs, config_.autoTestSpeedSec);
    }
}

void ServoTest::tick(uint32_t nowMs) {
    if (!attached_) return;

    // Arm gate removed for Servo Test (confirmed): outputs track the pots
    // continuously from the moment Running opens, no deliberate-touch
    // threshold. Previously the gate held outputs at neutral until a pot
    // crossed a threshold, then snapped instantly to the pot's current
    // position on arming — jarring in practice, so it was dropped here.

    float sweepFrac = autoSweep_.running() ? autoSweep_.update(nowMs) : -1.0f; // -1 = not sweeping

    for (uint8_t ch = 0; ch < 3; ch++) {
        const ServoChannelConfig& cc = config_.channels[ch];
        uint16_t pulseUs;
        // Neutral/"stopped" point (design.md §9.1): continuous-rotation channels use the
        // fixed 1500us +/- trim stop point, not the Min/Max midpoint (which can be way off
        // 1500us since editRotate() allows asymmetric Min/Max ranges). 180 deg channels have
        // no such requirement, so they keep the midpoint as their idle position.
        uint16_t neutralUs = cc.continuous
            ? static_cast<uint16_t>(1500 + cc.centerTrimUs)
            : static_cast<uint16_t>((cc.minUs + cc.maxUs) / 2 + cc.centerTrimUs);

        if (sweepFrac >= 0.0f) {
            pulseUs = static_cast<uint16_t>(cc.minUs + sweepFrac * (cc.maxUs - cc.minUs)) + cc.centerTrimUs;
        } else {
            uint16_t potVal = pots_->value(ch); // 0..4095
            float t = static_cast<float>(potVal) / 4095.0f;
            pulseUs = static_cast<uint16_t>(cc.minUs + t * (cc.maxUs - cc.minUs)) + cc.centerTrimUs;
        }

        if (pulseUs < cc.minUs) pulseUs = cc.minUs;
        if (pulseUs > cc.maxUs) pulseUs = cc.maxUs;

        servos_[ch].writeMicroseconds(pulseUs);
        lastPulseUs_[ch] = pulseUs;

        if (cc.continuous) {
            float span = static_cast<float>(cc.maxUs - cc.minUs) / 2.0f;
            float speedPct = span > 0.0f ? (static_cast<float>(pulseUs) - neutralUs) / span * 100.0f : 0.0f;
            if (speedPct > 100.0f) speedPct = 100.0f;
            if (speedPct < -100.0f) speedPct = -100.0f;
            lastDegreesOrSpeed_[ch] = static_cast<int16_t>(speedPct);
        } else {
            float deg = (static_cast<float>(pulseUs) - cc.minUs) / (cc.maxUs - cc.minUs) * 180.0f;
            if (deg < 0.0f) deg = 0.0f;
            if (deg > 180.0f) deg = 180.0f;
            lastDegreesOrSpeed_[ch] = static_cast<int16_t>(deg);
        }
    }
}

void ServoTest::getRunningLines(char lines[][21], uint8_t maxLines, uint8_t* lineCountOut) const {
    uint8_t n = maxLines < 3 ? maxLines : 3;
    for (uint8_t ch = 0; ch < n; ch++) {
        if (config_.channels[ch].continuous) {
            snprintf(lines[ch], 21, "Ch%d %uus %d%%", ch + 1, lastPulseUs_[ch], lastDegreesOrSpeed_[ch]);
        } else {
            snprintf(lines[ch], 21, "Ch%d %uus %ddeg", ch + 1, lastPulseUs_[ch], lastDegreesOrSpeed_[ch]);
        }
    }
    if (config_.speedometerEnabled && speedometer_ != nullptr && maxLines >= 4) {
        snprintf(lines[3], 21, "RPM: %.0f", static_cast<double>(speedometer_->rpm()));
        *lineCountOut = 4;
    } else {
        *lineCountOut = n;
    }
}
