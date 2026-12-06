#include "dshot_rmt.h"
#include <driver/rmt.h>

namespace {
// Dedicated RMT channel — nothing else in this project uses RMT yet
// (Servo uses ESP32Servo/LEDC; ESC/PWM-family use direct LEDC via
// esc_output), so no collision-verification is needed here the way
// esc_output's LEDC channel pick required in Phase 1.
constexpr rmt_channel_t kRmtChannel = RMT_CHANNEL_0;
// 80MHz APB / 8 = 10MHz RMT tick rate = 0.1us/tick — fine enough
// resolution to hit all four speeds' bit timings accurately, including
// DShot1200's ~0.83us bit slot.
constexpr uint8_t kRmtClkDiv = 8;
constexpr uint32_t kRmtTickHz = 80000000UL / kRmtClkDiv;

uint32_t bitrateKbpsFor(DshotSpeed speed) {
    switch (speed) {
        case DshotSpeed::Dshot150: return 150;
        case DshotSpeed::Dshot300: return 300;
        case DshotSpeed::Dshot600: return 600;
        case DshotSpeed::Dshot1200: return 1200;
    }
    return 300;
}
}  // namespace

uint16_t DshotRmt::buildFrame(uint16_t throttleValue) {
    uint16_t value12 = static_cast<uint16_t>(throttleValue << 1); // telemetry bit = 0
    uint8_t crc = static_cast<uint8_t>((value12 ^ (value12 >> 4) ^ (value12 >> 8)) & 0x0F);
    return static_cast<uint16_t>((value12 << 4) | crc);
}

void DshotRmt::bitHighDurationsUs(uint16_t frame, DshotSpeed speed, float outUs[16]) {
    uint32_t bitrateKbps = bitrateKbpsFor(speed);
    float periodUs = 1000.0f / static_cast<float>(bitrateKbps);
    for (uint8_t i = 0; i < 16; i++) {
        bool bit = (frame & (1 << (15 - i))) != 0;
        outUs[i] = bit ? periodUs * 0.75f : periodUs * 0.375f;
    }
}

void DshotRmt::begin(uint8_t pin) {
    pin_ = pin;
}

void DshotRmt::setSpeed(DshotSpeed speed) {
    uint32_t bitrateKbps = bitrateKbpsFor(speed);
    periodTicks_ = static_cast<uint16_t>(kRmtTickHz / (bitrateKbps * 1000UL));
    highTicks1_ = static_cast<uint16_t>((static_cast<uint32_t>(periodTicks_) * 3) / 4);   // 75%
    highTicks0_ = static_cast<uint16_t>((static_cast<uint32_t>(periodTicks_) * 3) / 8);   // 37.5%

    if (began_) {
        rmt_driver_uninstall(kRmtChannel);
    }

    rmt_config_t config = {};
    config.rmt_mode = RMT_MODE_TX;
    config.channel = kRmtChannel;
    config.gpio_num = static_cast<gpio_num_t>(pin_);
    config.clk_div = kRmtClkDiv;
    config.mem_block_num = 1;
    config.tx_config.loop_en = false;
    config.tx_config.carrier_en = false;
    config.tx_config.idle_output_en = true;
    config.tx_config.idle_level = RMT_IDLE_LEVEL_LOW;
    rmt_config(&config);
    rmt_driver_install(kRmtChannel, 0, 0);
    began_ = true;
}

void DshotRmt::sendFrame(uint16_t throttleValue) {
    if (!began_) return;
    uint16_t frame = buildFrame(throttleValue);

    rmt_item32_t items[16];
    for (uint8_t i = 0; i < 16; i++) {
        bool bit = (frame & (1 << (15 - i))) != 0;
        uint16_t highTicks = bit ? highTicks1_ : highTicks0_;
        items[i].level0 = 1;
        items[i].duration0 = highTicks;
        items[i].level1 = 0;
        items[i].duration1 = static_cast<uint16_t>(periodTicks_ - highTicks);
    }
    rmt_write_items(kRmtChannel, items, 16, true); // blocking; a full frame is <=110us even at DShot150
}

void DshotRmt::end() {
    if (!began_) return;
    rmt_driver_uninstall(kRmtChannel);
    began_ = false;
}
