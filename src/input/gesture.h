#pragma once
#include <cstdint>

enum class ClickGesture : uint8_t { None, Single, Double };

class ClickGestureDetector {
public:
    explicit ClickGestureDetector(uint32_t doubleClickWindowMs);
    ClickGesture update(uint32_t nowMs, bool pressedEdge, bool waitForDouble);

private:
    enum class State { Idle, WaitingForSecondClick };
    uint32_t doubleClickWindowMs_;
    State state_ = State::Idle;
    uint32_t firstClickAtMs_ = 0;
};
