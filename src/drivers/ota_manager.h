#pragma once
#include <cstdint>

enum class OtaState : uint8_t { Disabled, Connecting, Waiting, Updating };

class OtaManager {
public:
    // Registers ArduinoOTA callbacks. Call once in setup(), regardless of
    // whether OTA starts enabled — WiFi/ArduinoOTA don't actually start
    // until setEnabled(true) is called.
    void begin();

    // Connects WiFi + starts ArduinoOTA when enabled; tears both down when
    // disabled. Safe to call repeatedly with the same value (no-op).
    void setEnabled(bool enabled);

    // Call every loop() iteration. No-op when disabled.
    void tick();

    OtaState state() const { return state_; }
    const char* ipAddressStr() const { return ipStr_; } // "" until connected

private:
    bool enabled_ = false;
    OtaState state_ = OtaState::Disabled;
    bool otaBegun_ = false;
    char ipStr_[16] = "";
};
