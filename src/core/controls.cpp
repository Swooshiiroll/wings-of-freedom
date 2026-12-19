#include "core/controls.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "core/units.hpp"

namespace wof {
namespace {

[[nodiscard]] constexpr float dead_share(DeadZone zone) noexcept {
    switch (zone) {
    case DeadZone::None:
        return 0.08f; // just enough to catch drift
    case DeadZone::Small:
        return 0.15f;
    case DeadZone::Medium:
        return 0.25f;
    case DeadZone::Large:
        return 0.35f;
    }
    return 0.15f;
}

[[nodiscard]] std::int8_t as_axis(float v) noexcept {
    return static_cast<std::int8_t>(
        std::lround(std::clamp(v, -1.0f, 1.0f) * static_cast<float>(kAxisFull)));
}

[[nodiscard]] std::int8_t stronger(std::int8_t a, std::int8_t b) noexcept {
    return std::abs(static_cast<int>(a)) >= std::abs(static_cast<int>(b)) ? a : b;
}

} // namespace

float shape_stick(float v, DeadZone zone, StickResponse response) noexcept {
    const float dead = dead_share(zone);
    const float size = std::min(1.0f, std::abs(v));
    if (size <= dead) {
        return 0.0f;
    }
    float t = (size - dead) / (1.0f - dead);
    if (response == StickResponse::Curved) {
        t = 0.4f * t + 0.6f * t * t * t;
    }
    return v < 0.0f ? -t : t;
}

std::size_t your_pad(const std::vector<std::string>& names, std::string_view wanted) noexcept {
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (names[i] == wanted) {
            return i;
        }
    }
    return 0;
}

bool pad_touched(const PadState& pad, std::uint32_t pressed) noexcept {
    const auto pushed = [](float v) { return v > 0.5f || v < -0.5f; };
    return pressed != 0u || pushed(pad.left_x) || pushed(pad.left_y) || pushed(pad.right_y);
}

std::optional<PadButton> pad_button_of(const PadSettings& s, Action a) noexcept {
    const int b = s.buttons[static_cast<std::size_t>(a)];
    if (b < 0 || b >= kPadButtons) {
        return std::nullopt;
    }
    return static_cast<PadButton>(b);
}

InputCommand pad_command(const PadState& pad, const PadSettings& s) noexcept {
    const auto held = [&](Action a) {
        const auto b = pad_button_of(s, a);
        return b && pad.down(*b);
    };
    InputCommand c;
    // The layout (#399): Classic pitches on the left stick and throttles on the right; Twin stick
    // swaps those two. The left stick turns in both, and the right stick's left/right is unused.
    const bool twin = s.layout == StickLayout::Twin;
    const float pitch_stick = twin ? pad.right_y : pad.left_y;
    const float throttle_stick = twin ? pad.left_y : pad.right_y;
    c.turn = as_axis(shape_stick(pad.left_x, s.dead_zone, s.response));
    // Forward dives, as Up does, unless inverted.
    const float pitch = shape_stick(pitch_stick, s.dead_zone, s.response);
    c.pitch = as_axis(s.invert ? -pitch : pitch);
    // The nose goes where the stick is held, as the bank does (owner, 2026-12-10).
    c.pitch_follows = c.pitch != 0;
    // The throttle is a rate: half the stick, half as fast; forward opens it.
    c.throttle = as_axis(-shape_stick(throttle_stick, s.dead_zone, StickResponse::Straight));
    c.guns = held(Action::Guns);
    c.cannons = held(Action::Cannons);
    c.heavy = held(Action::Heavy);
    c.tight = held(Action::TightTurn);
    return c;
}

InputCommand merge_commands(const InputCommand& keys, const InputCommand& pad) noexcept {
    InputCommand c = keys;
    c.turn = stronger(keys.turn, pad.turn);
    c.pitch = stronger(keys.pitch, pad.pitch);
    // The stick's angle only while the stick is what's pitching: a held key moves the nose as ever.
    c.pitch_follows = pad.pitch_follows && std::abs(static_cast<int>(pad.pitch)) >
                                               std::abs(static_cast<int>(keys.pitch));
    c.throttle = stronger(keys.throttle, pad.throttle);
    c.guns = keys.guns || pad.guns;
    c.cannons = keys.cannons || pad.cannons;
    c.heavy = keys.heavy || pad.heavy;
    c.tight = keys.tight || pad.tight;
    return c;
}

HoldTimer::Result HoldTimer::update(bool down, float dt) noexcept {
    Result r;
    if (down) {
        held_s += dt;
        // A hair under: sixty ticks of a sixtieth don't quite make one.
        if (!fired && held_s >= kHoldS - 0.001f) {
            fired = true;
            r.hold = true;
        }
        return r;
    }
    r.tap = held_s > 0.0f && !fired;
    held_s = 0.0f;
    fired = false;
    return r;
}

std::optional<float> HoldTimer::share() const noexcept {
    if (fired || held_s < kHoldShowS) {
        return std::nullopt;
    }
    return std::min(1.0f, held_s / kHoldS);
}

SettingNotice cycle_aim(Settings& s, std::optional<HeightRule> forced) {
    if (forced) { // the page's name for it: None (auto-aim), Loose or Tight
        const char* rule = *forced == HeightRule::AutoAim ? "none" : height_rule_name(*forced);
        return {std::string("AIMING TOLERANCE: ") + rule + " (GAME RULE)", true};
    }
    s.your_aim = static_cast<HeightRule>((static_cast<int>(s.your_aim) + 1) % kHeightRules);
    return {std::string("AIMING TOLERANCE: ") + height_rule_name(s.your_aim), false};
}

SettingNotice cycle_auto_targeting(Settings& s) {
    if (!s.targeting) {
        return {"TARGETING AID OFF", true};
    }
    s.auto_targeting =
        static_cast<AutoTargeting>((static_cast<int>(s.auto_targeting) + 1) % kAutoTargetings);
    return {std::string("TARGET ASSISTANCE: ") + auto_targeting_name(s.auto_targeting), false};
}

SettingNotice toggle_targeting_aid(Settings& s) {
    s.targeting = !s.targeting;
    return {s.targeting ? "TARGETING AID: ON" : "TARGETING AID: OFF", false};
}

} // namespace wof
