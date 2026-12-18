#include "input.hpp"
#include "types.hpp"

#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace vimo {

#ifdef __SWITCH__
static PadState g_pad;
#endif

static constexpr float STICK_DEADZONE = 0.22f;
static constexpr float STICK_REPEAT_THRESH = 0.55f;
static constexpr float REPEAT_INITIAL_DELAY = 0.32f;
static constexpr float REPEAT_INTERVAL = 0.085f;

static float normStick(int32_t v) {
    float f = static_cast<float>(v) / 32767.0f;
    if (std::fabs(f) < STICK_DEADZONE) return 0.0f;
    float sign = (f > 0.0f) ? 1.0f : -1.0f;
    return sign * (std::fabs(f) - STICK_DEADZONE) / (1.0f - STICK_DEADZONE);
}

void InputManager::init() {
#ifdef __SWITCH__
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&g_pad);
    hidInitializeTouchScreen();
#endif
}

void InputManager::update(float dt) {
    InputState next{};

    // Drain SDL events cleanly
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            next.quitRequested = true;
        }
    }

    uint32_t held = 0;
    int touchCount = 0;
    int tx[2] = {0, 0};
    int ty[2] = {0, 0};

#ifdef __SWITCH__
    padUpdate(&g_pad);
    u64 kHeld = padGetButtons(&g_pad);
    if (kHeld & HidNpadButton_A)      held |= static_cast<uint32_t>(Button::A);
    if (kHeld & HidNpadButton_B)      held |= static_cast<uint32_t>(Button::B);
    if (kHeld & HidNpadButton_X)      held |= static_cast<uint32_t>(Button::X);
    if (kHeld & HidNpadButton_Y)      held |= static_cast<uint32_t>(Button::Y);
    if (kHeld & HidNpadButton_L)      held |= static_cast<uint32_t>(Button::L);
    if (kHeld & HidNpadButton_R)      held |= static_cast<uint32_t>(Button::R);
    if (kHeld & HidNpadButton_ZL)     held |= static_cast<uint32_t>(Button::ZL);
    if (kHeld & HidNpadButton_ZR)     held |= static_cast<uint32_t>(Button::ZR);
    if (kHeld & HidNpadButton_Plus)   held |= static_cast<uint32_t>(Button::Plus);
    if (kHeld & HidNpadButton_Minus)  held |= static_cast<uint32_t>(Button::Minus);
    if (kHeld & HidNpadButton_Left)   held |= static_cast<uint32_t>(Button::Left);
    if (kHeld & HidNpadButton_Right)  held |= static_cast<uint32_t>(Button::Right);
    if (kHeld & HidNpadButton_Up)     held |= static_cast<uint32_t>(Button::Up);
    if (kHeld & HidNpadButton_Down)   held |= static_cast<uint32_t>(Button::Down);
    if (kHeld & HidNpadButton_StickL) held |= static_cast<uint32_t>(Button::StickL);
    if (kHeld & HidNpadButton_StickR) held |= static_cast<uint32_t>(Button::StickR);

    HidAnalogStickState ls = padGetStickPos(&g_pad, 0);
    HidAnalogStickState rs = padGetStickPos(&g_pad, 1);
    next.leftX  = std::clamp(normStick(ls.x), -1.0f, 1.0f);
    next.leftY  = std::clamp(-normStick(ls.y), -1.0f, 1.0f); // down is positive
    next.rightX = std::clamp(normStick(rs.x), -1.0f, 1.0f);
    next.rightY = std::clamp(-normStick(rs.y), -1.0f, 1.0f);

    HidTouchScreenState ts{};
    if (hidGetTouchScreenStates(&ts, 1) > 0 && ts.count > 0) {
        touchCount = std::min<int>(ts.count, 2);
        for (int i = 0; i < touchCount; ++i) {
            tx[i] = static_cast<int>(ts.touches[i].x);
            ty[i] = static_cast<int>(ts.touches[i].y);
        }
    }
#else
    const uint8_t* keys = SDL_GetKeyboardState(nullptr);
    if (keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_SPACE]) held |= static_cast<uint32_t>(Button::A);
    if (keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_BACKSPACE]) held |= static_cast<uint32_t>(Button::B);
    if (keys[SDL_SCANCODE_X]) held |= static_cast<uint32_t>(Button::X);
    if (keys[SDL_SCANCODE_Y]) held |= static_cast<uint32_t>(Button::Y);
    if (keys[SDL_SCANCODE_Q]) held |= static_cast<uint32_t>(Button::L);
    if (keys[SDL_SCANCODE_E]) held |= static_cast<uint32_t>(Button::R);
    if (keys[SDL_SCANCODE_1]) held |= static_cast<uint32_t>(Button::ZL);
    if (keys[SDL_SCANCODE_3]) held |= static_cast<uint32_t>(Button::ZR);
    if (keys[SDL_SCANCODE_TAB]) held |= static_cast<uint32_t>(Button::Plus);
    if (keys[SDL_SCANCODE_M]) held |= static_cast<uint32_t>(Button::Minus);
    if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) held |= static_cast<uint32_t>(Button::Left);
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) held |= static_cast<uint32_t>(Button::Right);
    if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) held |= static_cast<uint32_t>(Button::Up);
    if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) held |= static_cast<uint32_t>(Button::Down);

    int mx = 0, my = 0;
    uint32_t mb = SDL_GetMouseState(&mx, &my);
    if (mb & SDL_BUTTON(1)) {
        touchCount = 1;
        tx[0] = mx;
        ty[0] = my;
    }
#endif

    next.held = held;
    next.down = held & ~prevHeld_;
    next.up   = ~held & prevHeld_;
    prevHeld_ = held;

    // Directional repeat (combines D-pad + left stick)
    const Button dirs[4] = {Button::Left, Button::Right, Button::Up, Button::Down};
    const bool dirActive[4] = {
        (held & static_cast<uint32_t>(Button::Left))  != 0 || next.leftX < -STICK_REPEAT_THRESH,
        (held & static_cast<uint32_t>(Button::Right)) != 0 || next.leftX >  STICK_REPEAT_THRESH,
        (held & static_cast<uint32_t>(Button::Up))    != 0 || next.leftY < -STICK_REPEAT_THRESH,
        (held & static_cast<uint32_t>(Button::Down))  != 0 || next.leftY >  STICK_REPEAT_THRESH,
    };

    for (int i = 0; i < 4; ++i) {
        if (dirActive[i]) {
            if (!repeatActive_[i]) {
                repeatActive_[i] = true;
                repeatTimer_[i] = REPEAT_INITIAL_DELAY;
                next.repeat |= static_cast<uint32_t>(dirs[i]);
            } else {
                repeatTimer_[i] -= dt;
                if (repeatTimer_[i] <= 0.0f) {
                    repeatTimer_[i] += REPEAT_INTERVAL;
                    next.repeat |= static_cast<uint32_t>(dirs[i]);
                }
            }
        } else {
            repeatActive_[i] = false;
            repeatTimer_[i] = 0.0f;
        }
    }

    // Touch & gestures
    if (touchCount >= 2) {
        float dx = static_cast<float>(tx[1] - tx[0]);
        float dy = static_cast<float>(ty[1] - ty[0]);
        float dist = std::sqrt(dx * dx + dy * dy);
        if (wasMultiTouch_ && prevPinchDist_ > 10.0f) {
            next.pinching = true;
            next.pinchDelta = (dist - prevPinchDist_) / 320.0f;
        }
        prevPinchDist_ = dist;
        wasMultiTouch_ = true;
        prevTouching_ = false;
        next.touching = false;
    } else if (touchCount == 1) {
        wasMultiTouch_ = false;
        prevPinchDist_ = 0.0f;
        next.touching = true;
        next.touchX = tx[0];
        next.touchY = ty[0];
        if (!prevTouching_) {
            next.touchDown = true;
            next.touchStartX = tx[0];
            next.touchStartY = ty[0];
            touchDuration_ = 0.0f;
            touchMovedDist_ = 0.0f;
            state_.touchStartX = tx[0];
            state_.touchStartY = ty[0];
        } else {
            next.touchStartX = state_.touchStartX;
            next.touchStartY = state_.touchStartY;
            next.touchDeltaX = tx[0] - prevTouchX_;
            next.touchDeltaY = ty[0] - prevTouchY_;
            touchMovedDist_ += std::sqrt(static_cast<float>(next.touchDeltaX * next.touchDeltaX +
                                                            next.touchDeltaY * next.touchDeltaY));
            touchDuration_ += dt;
        }
        prevTouchX_ = tx[0];
        prevTouchY_ = ty[0];
        prevTouching_ = true;
    } else {
        if (prevTouching_) {
            next.touchUp = true;
            next.touchX = prevTouchX_;
            next.touchY = prevTouchY_;
            next.touchStartX = state_.touchStartX;
            next.touchStartY = state_.touchStartY;
            int totalDx = prevTouchX_ - state_.touchStartX;
            int totalDy = prevTouchY_ - state_.touchStartY;
            if (touchDuration_ < 0.35f && touchMovedDist_ < 22.0f) {
                next.tapped = true;
            } else if (touchDuration_ < 0.55f) {
                if (std::abs(totalDx) > 75 && std::abs(totalDx) > std::abs(totalDy) * 1.4f) {
                    next.swipeDirX = (totalDx > 0) ? 1 : -1;
                } else if (std::abs(totalDy) > 75 && std::abs(totalDy) > std::abs(totalDx) * 1.4f) {
                    next.swipeDirY = (totalDy > 0) ? 1 : -1;
                }
            }
        }
        prevTouching_ = false;
        wasMultiTouch_ = false;
        prevPinchDist_ = 0.0f;
    }

    state_ = next;
}

} // namespace vimo
