#include "core/pad_echo.hpp"

#include <cmath>
#include <initializer_list>

namespace wof {
namespace {

[[nodiscard]] constexpr std::uint32_t bits(std::initializer_list<PadButton> list) noexcept {
    std::uint32_t out = 0;
    for (const PadButton b : list) {
        out |= 1u << static_cast<unsigned>(b);
    }
    return out;
}

// The buttons Steam's desktop layouts type each key for (controller_base/desktop_*.vdf), in
// EchoKey's order.
constexpr std::array<std::uint32_t, kEchoKeys> kButtons = {
    bits({PadButton::DpadUp}),
    bits({PadButton::DpadDown}),
    bits({PadButton::DpadLeft}),
    bits({PadButton::DpadRight}),
    bits({PadButton::A}),
    bits({PadButton::B, PadButton::Start}),
    bits({PadButton::Y, PadButton::B}),
    bits({PadButton::Back}),
    bits({PadButton::LeftShoulder}),
    bits({PadButton::RightShoulder}),
    bits({PadButton::RightStick}),
    bits({PadButton::X}),
    bits({PadButton::Y}),
    bits({PadButton::RightTrigger, PadButton::RightStick}),
    bits({PadButton::LeftTrigger}),
};

// How far the stick or trigger that types this key is pushed its way.
[[nodiscard]] float lean_of(EchoKey k, const PadState& pad) noexcept {
    switch (k) {
    case EchoKey::Up:
        return -pad.left_y;
    case EchoKey::Down:
        return pad.left_y;
    case EchoKey::Left:
        return -pad.left_x;
    case EchoKey::Right:
        return pad.left_x;
    case EchoKey::LeftClick:
        return pad.right_trigger;
    case EchoKey::RightClick:
        return pad.left_trigger;
    default:
        return 0.0f;
    }
}

[[nodiscard]] bool moved(float& rest, float v) noexcept {
    if (std::abs(v - rest) < kEchoMove) {
        return false;
    }
    rest = v;
    return true;
}

} // namespace

void PadEcho::see(const PadState& pad, std::uint32_t pressed, std::uint64_t now_ns) noexcept {
    const std::uint32_t held = pad.buttons | pressed;
    const std::uint32_t new_buttons = held & ~buttons_ & ~told_;
    // Both ways at once: rolled round, the stick presses a direction it was leaning in already.
    const bool stick_x = moved(rest_.left_x, pad.left_x);
    const bool stick_y = moved(rest_.left_y, pad.left_y);
    const bool left_trigger = moved(rest_.left_trigger, pad.left_trigger);
    const bool right_trigger = moved(rest_.right_trigger, pad.right_trigger);
    for (std::size_t i = 0; i < kEchoKeys; ++i) {
        const auto key = static_cast<EchoKey>(i);
        Twin& t = twins_[i];
        const bool leans = lean_of(key, pad) > kEchoLean;
        const bool moving = key == EchoKey::LeftClick    ? right_trigger
                            : key == EchoKey::RightClick ? left_trigger
                                                         : stick_x || stick_y;
        if (!leans && (held & kButtons[i]) == 0u) {
            t.spent_to = 0; // let go: the next press is a new one
        }
        const bool button = (new_buttons & kButtons[i]) != 0u;
        if (!button && !(leans && moving)) {
            continue;
        }
        t.stick = (held & kButtons[i]) == 0u; // not while its button is held too
        t.pressed = true;
        t.from = seen_ != 0 ? seen_ : now_ns;
        t.to = now_ns;
        if (t.fresh && t.acted + kEchoNs >= t.from) { // the key came first
            t.spent_to = now_ns + kSpentNs;
            t.echo = t.down;
        }
        t.fresh = false;
    }
    buttons_ = pad.buttons;
    told_ |= pressed;
    seen_ = now_ns;
}

bool PadEcho::key_down(EchoKey k, std::uint64_t at_ns) noexcept {
    Twin& t = of(k);
    if (matches(t, at_ns)) {
        t.down = true;
        t.echo = true;
        return true;
    }
    key_acts(k, at_ns);
    return false;
}

void PadEcho::key_acts(EchoKey k, std::uint64_t at_ns) noexcept {
    Twin& t = of(k);
    t.down = true;
    t.echo = false;
    t.fresh = !matches(t, at_ns);
    t.acted = at_ns;
    if (!t.fresh) {
        t.spent_to = seen_ + kSpentNs;
    }
}

bool PadEcho::spent(EchoKey k) noexcept {
    const bool was = seen_ < of(k).spent_to;
    of(k).spent_to = 0;
    return was;
}

void PadEcho::forget_spent() noexcept {
    for (Twin& t : twins_) {
        t.spent_to = 0;
    }
}

} // namespace wof
