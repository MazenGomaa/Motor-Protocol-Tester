// src/display/display.cpp
#include "display.h"

bool Display::begin() {
    if (!oled_.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        return false;
    }
    oled_.setTextColor(SSD1306_WHITE);
    oled_.clearDisplay();
    oled_.display();
    return true;
}

namespace {
void drawHeader(Adafruit_SSD1306& oled, const char* title) {
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.println(title);
    oled.drawFastHLine(0, 9, 128, SSD1306_WHITE);
}
}  // namespace

void Display::renderMainMenu(const char* title, const char* const* labels, uint8_t count, uint8_t cursor) {
    oled_.clearDisplay();
    drawHeader(oled_, title);
    oled_.setTextSize(1);
    for (uint8_t i = 0; i < count; i++) {
        oled_.setCursor(0, 12 + i * 10);
        oled_.print(i == cursor ? "> " : "  ");
        oled_.println(labels[i]);
    }
    oled_.display();
}

void Display::renderMessage(const char* line1, const char* line2) {
    oled_.clearDisplay();
    oled_.setTextSize(1);
    oled_.setCursor(0, 0);
    oled_.println(line1);
    oled_.setCursor(0, 10);
    oled_.println(line2);
    oled_.display();
}

void Display::renderLines(const char* title, const char* const* lines, uint8_t lineCount) {
    oled_.clearDisplay();
    drawHeader(oled_, title);
    oled_.setTextSize(1);
    for (uint8_t i = 0; i < lineCount; i++) {
        oled_.setCursor(0, 12 + i * 10);
        oled_.println(lines[i]);
    }
    oled_.display();
}

void Display::renderConfigList(const char* title, const char* const* labels, const char* const* values,
                                uint8_t totalCount, uint8_t cursor) {
    constexpr uint8_t kVisibleRows = 5;  // one row's worth of height reserved for the header
    uint8_t firstVisible = 0;
    if (totalCount > kVisibleRows) {
        if (cursor >= kVisibleRows) {
            firstVisible = cursor - kVisibleRows + 1;
        }
        uint8_t maxFirst = totalCount - kVisibleRows;
        if (firstVisible > maxFirst) firstVisible = maxFirst;
    }

    uint8_t remaining = totalCount - firstVisible;
    uint8_t rowsToShow = remaining < kVisibleRows ? remaining : kVisibleRows;

    oled_.clearDisplay();
    drawHeader(oled_, title);
    oled_.setTextSize(1);
    for (uint8_t row = 0; row < rowsToShow; row++) {
        uint8_t idx = firstVisible + row;
        oled_.setCursor(0, 12 + row * 10);
        oled_.print(idx == cursor ? "> " : "  ");
        oled_.print(labels[idx]);
        oled_.print(":");
        oled_.println(values[idx]);
    }
    oled_.display();
}

void Display::renderChoiceList(const char* title, const char* const* options, uint8_t count, uint8_t currentIndex) {
    constexpr uint8_t kVisibleRows = 5;
    uint8_t firstVisible = 0;
    if (count > kVisibleRows) {
        if (currentIndex >= kVisibleRows) {
            firstVisible = currentIndex - kVisibleRows + 1;
        }
        uint8_t maxFirst = count - kVisibleRows;
        if (firstVisible > maxFirst) firstVisible = maxFirst;
    }

    uint8_t remaining = count - firstVisible;
    uint8_t rowsToShow = remaining < kVisibleRows ? remaining : kVisibleRows;

    oled_.clearDisplay();
    drawHeader(oled_, title);
    oled_.setTextSize(1);
    for (uint8_t row = 0; row < rowsToShow; row++) {
        uint8_t idx = firstVisible + row;
        oled_.setCursor(0, 12 + row * 10);
        oled_.print(idx == currentIndex ? "> " : "  ");
        oled_.println(options[idx]);
    }
    oled_.display();
}

void Display::renderConfigEdit(const char* title, const char* label, const char* liveValueStr,
                                const char* extraLiveInfo) {
    oled_.clearDisplay();
    drawHeader(oled_, title);
    oled_.setTextSize(1);
    oled_.setCursor(0, 12);
    oled_.println(label);
    oled_.setTextSize(2);
    oled_.setCursor(0, 26);
    oled_.println(liveValueStr);
    if (extraLiveInfo != nullptr && extraLiveInfo[0] != '\0') {
        oled_.setTextSize(1);
        oled_.setCursor(0, 48);
        oled_.println(extraLiveInfo);
    }
    oled_.display();
}
