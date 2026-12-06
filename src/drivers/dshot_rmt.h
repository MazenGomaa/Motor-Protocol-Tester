#pragma once
#include <cstdint>

enum class DshotSpeed : uint8_t { Dshot150, Dshot300, Dshot600, Dshot1200 };

class DshotRmt {
public:
    void begin(uint8_t pin);

    // Recomputes bit timing for the new speed and (re)installs the RMT
    // driver. Call whenever the active DShot speed changes — not
    // per-frame (sendFrame() reuses the timing computed here).
    void setSpeed(DshotSpeed speed);

    // Builds and transmits one 16-bit DShot frame for throttleValue
    // (0 = motor-stop/disarm, 48-2047 = throttle range — values 1-47 are
    // reserved special commands, not used by this driver). Blocks until
    // the frame finishes transmitting (<=110us even at the slowest
    // speed, DShot150) — simpler and just as correct as tracking whether
    // the peripheral is still busy, given how short one frame is
    // relative to the caller's loop() timing.
    void sendFrame(uint16_t throttleValue);

    void end();

    // Verification-only (no hardware access) — exposed so a Serial
    // harness can print exactly what a real transmission would contain,
    // for manual oscilloscope cross-checking (no native DShot decode is
    // available on this project's scope).
    static uint16_t buildFrame(uint16_t throttleValue);
    static void bitHighDurationsUs(uint16_t frame, DshotSpeed speed, float outUs[16]);

private:
    uint8_t pin_ = 0;
    bool began_ = false;
    uint16_t periodTicks_ = 0;
    uint16_t highTicks1_ = 0; // HIGH duration (in RMT ticks) for a '1' bit
    uint16_t highTicks0_ = 0; // HIGH duration (in RMT ticks) for a '0' bit
};
