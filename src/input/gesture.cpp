#include "gesture.h"

ClickGestureDetector::ClickGestureDetector(uint32_t doubleClickWindowMs)
    : doubleClickWindowMs_(doubleClickWindowMs) {}

ClickGesture ClickGestureDetector::update(uint32_t nowMs, bool pressedEdge, bool waitForDouble) {
    if (!waitForDouble) {
        state_ = State::Idle;
        return pressedEdge ? ClickGesture::Single : ClickGesture::None;
    }

    if (state_ == State::Idle) {
        if (pressedEdge) {
            state_ = State::WaitingForSecondClick;
            firstClickAtMs_ = nowMs;
        }
        return ClickGesture::None;
    }

    // state_ == WaitingForSecondClick
    if (pressedEdge) {
        state_ = State::Idle;
        return ClickGesture::Double;
    }
    if (nowMs - firstClickAtMs_ >= doubleClickWindowMs_) {
        state_ = State::Idle;
        return ClickGesture::Single;
    }
    return ClickGesture::None;
}
