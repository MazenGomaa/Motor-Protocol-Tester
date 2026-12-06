#pragma once
#include <cstdint>
#include "../input/gesture.h"

enum class ScreenState : uint8_t { MainMenu, Running, ConfigList, ConfigEdit };
enum class TestId : uint8_t { Servo = 0, Esc = 1, Stepper = 2, Pwm = 3, Settings = 4 };

class MenuStateMachine {
public:
    void rotate(int8_t delta, uint8_t rowCount);
    void handleClick(ClickGesture g, bool hasRunningState, uint8_t backRowIndex, uint8_t autoTestRowIndex);

    ScreenState state() const { return state_; }
    uint8_t cursor() const { return cursor_; }
    TestId activeTest() const { return activeTest_; }
    bool consumeAutoTestToggle();

private:
    ScreenState state_ = ScreenState::MainMenu;
    uint8_t cursor_ = 0;
    uint8_t mainMenuCursor_ = 0;
    TestId activeTest_ = TestId::Servo;
    bool autoTestToggled_ = false;
};
