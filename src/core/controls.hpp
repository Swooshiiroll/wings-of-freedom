#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/input.hpp"
#include "core/pad_button.hpp"
#include "core/settings.hpp"

namespace wof {

// A pad's controls and the buttons that are held (design/controller.md). The front end reads the
// pad into a PadState; everything it means is worked out here.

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

// The pad button bound to an action (none for the stick actions, and ones cleared).
[[nodiscard]] std::optional<PadButton> pad_button_of(const PadSettings& s, Action a) noexcept;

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

// Which of the connected pads is yours: the first with the remembered name, else the first one
// (a stand-in while yours is away).
[[nodiscard]] std::size_t your_pad(const std::vector<std::string>& names,
                                   std::string_view wanted) noexcept;
// Whether the pad was used this frame (a new press, or a stick past half its travel): prompts
// show what you touched last.
[[nodiscard]] bool pad_touched(const PadState& pad, std::uint32_t pressed) noexcept;

// The aim and auto-targeting buttons: each changes your settings and says so on the strip.
struct SettingNotice {
    std::string text;
    bool refused = false; // shown in red
};
// The aim button: your next aim rule. Under a host's Player Aiming Tolerance (`forced`, #361) it
// changes nothing and says the game's rule by its page's name: AIMING TOLERANCE: none (GAME RULE).
[[nodiscard]] SettingNotice cycle_aim(Settings& s, std::optional<HeightRule> forced = {});
// Changes nothing while the targeting aid is off.
[[nodiscard]] SettingNotice cycle_auto_targeting(Settings& s);
[[nodiscard]] SettingNotice toggle_targeting_aid(Settings& s);

} // namespace wof
