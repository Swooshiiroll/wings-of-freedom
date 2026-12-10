#include "game/gamepad.hpp"

#include <SDL3/SDL_log.h>

#include <algorithm>

namespace wof::game {

// core/controls.hpp's buttons are SDL's, with the triggers after them.
static_assert(static_cast<int>(PadButton::A) == SDL_GAMEPAD_BUTTON_SOUTH);
static_assert(static_cast<int>(PadButton::Y) == SDL_GAMEPAD_BUTTON_NORTH);
static_assert(static_cast<int>(PadButton::Start) == SDL_GAMEPAD_BUTTON_START);
static_assert(static_cast<int>(PadButton::LeftShoulder) == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
static_assert(static_cast<int>(PadButton::DpadRight) == SDL_GAMEPAD_BUTTON_DPAD_RIGHT);

namespace {

[[nodiscard]] float axis_value(SDL_Gamepad* pad, SDL_GamepadAxis axis) {
    return std::clamp(static_cast<float>(SDL_GetGamepadAxis(pad, axis)) / 32767.0f, -1.0f, 1.0f);
}

} // namespace

Gamepads::~Gamepads() {
    for (SDL_Gamepad* pad : pads_) {
        SDL_CloseGamepad(pad);
    }
}

void Gamepads::handle(const SDL_Event& e) {
    if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
        for (SDL_Gamepad* pad : pads_) {
            if (SDL_GetGamepadID(pad) == e.gdevice.which) {
                return;
            }
        }
        if (SDL_Gamepad* pad = SDL_OpenGamepad(e.gdevice.which)) {
            const char* name = SDL_GetGamepadName(pad);
            SDL_Log("pad connected: %s", name != nullptr ? name : "?");
            pads_.push_back(pad);
        } else {
            SDL_Log("pad not opened: %s", SDL_GetError());
        }
    } else if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
        for (std::size_t i = 0; i < pads_.size(); ++i) {
            if (SDL_GetGamepadID(pads_[i]) == e.gdevice.which) {
                unplugged_ = unplugged_ || i == 0;
                SDL_CloseGamepad(pads_[i]);
                pads_.erase(pads_.begin() + static_cast<std::ptrdiff_t>(i));
                break;
            }
        }
    } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && !pads_.empty() &&
               e.gbutton.which == SDL_GetGamepadID(pads_.front()) &&
               e.gbutton.button < static_cast<int>(PadButton::LeftTrigger)) {
        pressed_ |= 1u << e.gbutton.button;
    }
}

PadState Gamepads::read() const {
    PadState s;
    if (pads_.empty()) {
        return s;
    }
    SDL_Gamepad* pad = pads_.front();
    s.left_x = axis_value(pad, SDL_GAMEPAD_AXIS_LEFTX);
    s.left_y = axis_value(pad, SDL_GAMEPAD_AXIS_LEFTY);
    s.right_y = axis_value(pad, SDL_GAMEPAD_AXIS_RIGHTY);
    for (int b = 0; b < static_cast<int>(PadButton::LeftTrigger); ++b) {
        if (SDL_GetGamepadButton(pad, static_cast<SDL_GamepadButton>(b))) {
            s.press(static_cast<PadButton>(b));
        }
    }
    if (axis_value(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > kTriggerPress) {
        s.press(PadButton::LeftTrigger);
    }
    if (axis_value(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > kTriggerPress) {
        s.press(PadButton::RightTrigger);
    }
    return s;
}

std::uint32_t Gamepads::take_pressed() noexcept {
    const std::uint32_t p = pressed_;
    pressed_ = 0;
    return p;
}

bool Gamepads::take_unplugged() noexcept {
    const bool u = unplugged_;
    unplugged_ = false;
    return u;
}

} // namespace wof::game
