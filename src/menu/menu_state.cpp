#include "menu_state.h"

void MenuStateMachine::rotate(int8_t delta, uint8_t rowCount) {
    int16_t next = static_cast<int16_t>(cursor_) + delta;
    if (next < 0) next = 0;
    if (rowCount > 0 && next > rowCount - 1) next = rowCount - 1;
    cursor_ = static_cast<uint8_t>(next);
}

bool MenuStateMachine::consumeAutoTestToggle() {
    bool v = autoTestToggled_;
    autoTestToggled_ = false;
    return v;
}

void MenuStateMachine::handleClick(ClickGesture g, bool hasRunningState,
                                    uint8_t backRowIndex, uint8_t autoTestRowIndex) {
    if (g == ClickGesture::None) return;

    switch (state_) {
        case ScreenState::MainMenu:
            activeTest_ = static_cast<TestId>(cursor_);
            mainMenuCursor_ = cursor_;
            if (g == ClickGesture::Double || !hasRunningState) {
                state_ = ScreenState::ConfigList;
                cursor_ = 0;
            } else {
                state_ = ScreenState::Running;
            }
            break;

        case ScreenState::Running:
            if (g == ClickGesture::Single) {
                state_ = ScreenState::MainMenu;
                cursor_ = mainMenuCursor_;
            } else if (g == ClickGesture::Double) {
                state_ = ScreenState::ConfigList;
                cursor_ = 0;
            }
            break;

        case ScreenState::ConfigList:
            if (g != ClickGesture::Single) break; // Double is undefined here
            if (cursor_ == backRowIndex) {
                state_ = hasRunningState ? ScreenState::Running : ScreenState::MainMenu;
                if (!hasRunningState) cursor_ = mainMenuCursor_;
            } else if (cursor_ == autoTestRowIndex) {
                autoTestToggled_ = true; // stay in ConfigList
            } else {
                state_ = ScreenState::ConfigEdit;
            }
            break;

        case ScreenState::ConfigEdit:
            if (g == ClickGesture::Single) {
                state_ = ScreenState::ConfigList;
            }
            break;
    }
}
