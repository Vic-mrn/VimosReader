#pragma once

#include <cstdint>

namespace vimo {

enum class Button : uint32_t {
    A      = 1u << 0,
    B      = 1u << 1,
    X      = 1u << 2,
    Y      = 1u << 3,
    L      = 1u << 4,
    R      = 1u << 5,
    ZL     = 1u << 6,
    ZR     = 1u << 7,
    Plus   = 1u << 8,
    Minus  = 1u << 9,
    Left   = 1u << 10,
    Right  = 1u << 11,
    Up     = 1u << 12,
    Down   = 1u << 13,
    StickL = 1u << 14,
    StickR = 1u << 15,
};

struct InputState {
    uint32_t down = 0;
    uint32_t held = 0;
    uint32_t up = 0;
    uint32_t repeat = 0; // initial press + smooth key repeat for D-pad/stick

    float leftX = 0.0f;
    float leftY = 0.0f;
    float rightX = 0.0f;
    float rightY = 0.0f;

    // Touch in logical 1280x720 coordinates
    bool touching = false;
    bool touchDown = false;
    bool touchUp = false;
    bool tapped = false;
    int touchX = 0;
    int touchY = 0;
    int touchStartX = 0;
    int touchStartY = 0;
    int touchDeltaX = 0;
    int touchDeltaY = 0;
    int swipeDirX = 0; // -1 left, +1 right
    int swipeDirY = 0; // -1 up, +1 down

    // Pinch zoom
    bool pinching = false;
    float pinchDelta = 0.0f;

    bool quitRequested = false;

    bool isDown(Button b) const { return (down & static_cast<uint32_t>(b)) != 0; }
    bool isHeld(Button b) const { return (held & static_cast<uint32_t>(b)) != 0; }
    bool isUp(Button b) const { return (up & static_cast<uint32_t>(b)) != 0; }
    bool isRepeat(Button b) const { return (repeat & static_cast<uint32_t>(b)) != 0; }
};

class InputManager {
public:
    void init();
    void update(float dt);
    const InputState& state() const { return state_; }

private:
    InputState state_{};
    uint32_t prevHeld_ = 0;
    float repeatTimer_[4] = {0, 0, 0, 0}; // L, R, U, D
    bool repeatActive_[4] = {false, false, false, false};

    bool prevTouching_ = false;
    int prevTouchX_ = 0;
    int prevTouchY_ = 0;
    float touchDuration_ = 0.0f;
    float touchMovedDist_ = 0.0f;
    float prevPinchDist_ = 0.0f;
    bool wasMultiTouch_ = false;
};

} // namespace vimo
