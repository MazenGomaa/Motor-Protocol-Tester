// src/display/display.h
#pragma once
#include <Adafruit_SSD1306.h>

class Display {
public:
    bool begin();
    void renderMainMenu(const char* title, const char* const* labels, uint8_t count, uint8_t cursor);
    void renderMessage(const char* line1, const char* line2);
    void renderLines(const char* title, const char* const* lines, uint8_t lineCount);
    void renderConfigList(const char* title, const char* const* labels, const char* const* values,
                           uint8_t totalCount, uint8_t cursor);
    void renderConfigEdit(const char* title, const char* label, const char* liveValueStr,
                           const char* extraLiveInfo = nullptr);
    void renderChoiceList(const char* title, const char* const* options, uint8_t count, uint8_t currentIndex);

private:
    static constexpr uint8_t kWidth = 128;
    static constexpr uint8_t kHeight = 64;
    Adafruit_SSD1306 oled_{kWidth, kHeight, &Wire, -1};
};
