#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "core/input.hpp"
#include "core/settings.hpp"

namespace wof {

// A pad's controls and the buttons that are held (design/controller.md). The front end reads the
// pad into a PadState; everything it means is worked out here.

// The buttons. The first fifteen are in SDL's order (SDL_GamepadButton); the triggers are buttons
// too, once past half their travel.
enum class PadButton : std::uint8_t {
    A, // bottom face button: Cross
    B, // right: Circle
    X, // left: Square
    Y, // top: Triangle
    Back,
    Guide,
    Start,
    LeftStick,
    RightStick,
    LeftShoulder,
    RightShoulder,
    DpadUp,
    DpadDown,
    DpadLeft,
    DpadRight,
    LeftTrigger,
    RightTrigger,
};
inline constexpr int kPadButtons = 17;
inline constexpr float kTriggerPress = 0.5f;

struct PadState {
    float left_x = 0.0f; // -1 left .. 1 right
    float left_y = 0.0f; // -1 forward .. 1 back
    float right_y = 0.0f;
    std::uint32_t buttons = 0; // one bit a PadButton

    [[nodiscard]] constexpr bool down(PadButton b) const noexcept {
        return ((buttons >> static_cast<unsigned>(b)) & 1u) != 0u;
    }
    constexpr void press(PadButton b) noexcept { buttons |= 1u << static_cast<unsigned>(b); }
};

// The stick past its dead zone as -1..1: curved is gentler near the middle, full travel the same.
[[nodiscard]] float shape_stick(float v, DeadZone zone, StickResponse response) noexcept;

// The pad's default button for an action (none for the stick actions and the radar-less ones).
[[nodiscard]] std::optional<PadButton> pad_button_of(Action a) noexcept;

// The held part of a command from a pad: the sticks, the guns, cannons, heavy weapon and maneuver.
[[nodiscard]] InputCommand pad_command(const PadState& pad, const PadSettings& s) noexcept;

// Keys and pad together: the stronger axis, either button.
[[nodiscard]] InputCommand merge_commands(const InputCommand& keys,
                                          const InputCommand& pad) noexcept;

inline constexpr float kHoldS = 1.0f;     // how long a hold takes
inline constexpr float kHoldShowS = 0.2f; // and when its bar shows, so a tap doesn't flash it

// A button with a hold job, and maybe a tap job too.
struct HoldTimer {
    struct Result {
        bool tap = false;  // let go before the hold
        bool hold = false; // held long enough, once
    };
    float held_s = 0.0f;
    bool fired = false;

    Result update(bool down, float dt) noexcept;
    // How full its bar is, 0..1; none while there's nothing to show.
    [[nodiscard]] std::optional<float> share() const noexcept;
};

// The aim and auto-targeting buttons: each changes your settings and says so on the strip.
struct SettingNotice {
    std::string text;
    bool refused = false; // shown in red
};
[[nodiscard]] SettingNotice cycle_aim(Settings& s);
// Changes nothing while the targeting aid is off.
[[nodiscard]] SettingNotice cycle_auto_targeting(Settings& s);
[[nodiscard]] SettingNotice toggle_targeting_aid(Settings& s);

} // namespace wof
