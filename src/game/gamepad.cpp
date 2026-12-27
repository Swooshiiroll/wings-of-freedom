#include "game/gamepad.hpp"

#include <SDL3/SDL_log.h>

#include <algorithm>
#include <string_view>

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
            // Yours, now that it's here: auto-leveling turns to Joystick Relative (#325).
            connected_ = connected_ || SDL_GetGamepadID(pads_[yours()]) == e.gdevice.which;
        } else {
            SDL_Log("pad not opened: %s", SDL_GetError());
        }
    } else if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
        for (std::size_t i = 0; i < pads_.size(); ++i) {
            if (SDL_GetGamepadID(pads_[i]) == e.gdevice.which) {
                unplugged_ = unplugged_ || i == yours();
                SDL_CloseGamepad(pads_[i]);
                pads_.erase(pads_.begin() + static_cast<std::ptrdiff_t>(i));
                break;
            }
        }
    } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && !pads_.empty() &&
               e.gbutton.button < static_cast<int>(PadButton::LeftTrigger)) {
        if (e.gbutton.which == SDL_GetGamepadID(pads_[yours()])) {
            pressed_ |= 1u << e.gbutton.button;
        } else if (e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH ||
                   e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST) {
            other_ = OtherPress{e.gbutton.which, static_cast<PadButton>(e.gbutton.button)};
        }
    }
}

std::vector<std::string> Gamepads::names() const {
    std::vector<std::string> out;
    for (SDL_Gamepad* pad : pads_) {
        const char* name = SDL_GetGamepadName(pad);
        out.emplace_back(name != nullptr ? name : "Pad");
    }
    return out;
}

std::size_t Gamepads::yours() const {
    for (std::size_t i = 0; i < pads_.size(); ++i) {
        if (SDL_GetGamepadID(pads_[i]) == chosen_) {
            return i;
        }
    }
    return your_pad(names(), wanted_);
}

PadModel Gamepads::model() const {
    if (pads_.empty()) {
        return PadModel::Xbox;
    }
    SDL_Gamepad* pad = pads_[yours()];
    switch (SDL_GetGamepadType(pad)) {
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5:
        return PadModel::DualSense;
    case SDL_GAMEPAD_TYPE_STEAM:
        break;
    default:
        return PadModel::Xbox;
    }
    // Valve's pads, by product (SDL's controller_list.h). Steam Input's stand-in pad, and any
    // Steam pad not listed, gets the 2026 controller's drawing.
    const char* name = SDL_GetGamepadName(pad);
    if (name != nullptr && std::string_view(name).find("Steam Deck") != std::string_view::npos) {
        return PadModel::SteamDeck;
    }
    if (SDL_GetGamepadVendor(pad) == 0x28de) {
        switch (SDL_GetGamepadProduct(pad)) {
        case 0x1205:
            return PadModel::SteamDeck;
        case 0x1101:
        case 0x1102:
        case 0x1105:
        case 0x1106:
        case 0x1142:
            return PadModel::SteamController2015;
        default:
            break;
        }
    }
    return PadModel::SteamController;
}

void Gamepads::prefer(const std::string& name) {
    if (name != wanted_) {
        wanted_ = name;
        chosen_ = 0;
    }
}

void Gamepads::choose(std::size_t index) {
    if (index < pads_.size()) {
        chosen_ = SDL_GetGamepadID(pads_[index]);
    }
}

void Gamepads::choose_id(SDL_JoystickID id) {
    chosen_ = id;
}

std::string Gamepads::name_of(SDL_JoystickID id) const {
    const std::vector<std::string> all = names();
    for (std::size_t i = 0; i < pads_.size(); ++i) {
        if (SDL_GetGamepadID(pads_[i]) == id) {
            return all[i];
        }
    }
    return {};
}

std::optional<OtherPress> Gamepads::take_other() noexcept {
    const std::optional<OtherPress> p = other_;
    other_.reset();
    return p;
}

PadState Gamepads::read() const {
    PadState s;
    if (pads_.empty()) {
        return s;
    }
    SDL_Gamepad* pad = pads_[yours()];
    s.left_x = axis_value(pad, SDL_GAMEPAD_AXIS_LEFTX);
    s.left_y = axis_value(pad, SDL_GAMEPAD_AXIS_LEFTY);
    s.right_y = axis_value(pad, SDL_GAMEPAD_AXIS_RIGHTY);
    for (int b = 0; b < static_cast<int>(PadButton::LeftTrigger); ++b) {
        if (SDL_GetGamepadButton(pad, static_cast<SDL_GamepadButton>(b))) {
            s.press(static_cast<PadButton>(b));
        }
    }
    s.left_trigger = axis_value(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    s.right_trigger = axis_value(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    if (s.left_trigger > kTriggerPress) {
        s.press(PadButton::LeftTrigger);
    }
    if (s.right_trigger > kTriggerPress) {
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

bool Gamepads::take_connected() noexcept {
    const bool c = connected_;
    connected_ = false;
    return c;
}

} // namespace wof::game
