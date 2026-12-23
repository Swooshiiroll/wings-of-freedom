#include "core/menu_nav.hpp"

#include <cmath>
#include <cstddef>
#include <utility>

namespace wof {
namespace {

// The steps due by `held` seconds after the press, the press's own one not counted.
[[nodiscard]] int repeats_by(float held) noexcept {
    // A little slack, so 0.5 s counts as two steps however the frames add up.
    constexpr float kSlack = 1e-4f;
    if (held + kSlack < kRepeatFirstS) {
        return 0;
    }
    return static_cast<int>(std::floor((held - kRepeatFirstS + kSlack) / kRepeatEveryS)) + 1;
}

constexpr std::array<NavKey, 4> kDirs = {NavKey::Up, NavKey::Down, NavKey::Left, NavKey::Right};

[[nodiscard]] PadButton dpad_of(NavKey dir) noexcept {
    switch (dir) {
    case NavKey::Up:
        return PadButton::DpadUp;
    case NavKey::Down:
        return PadButton::DpadDown;
    case NavKey::Left:
        return PadButton::DpadLeft;
    default:
        return PadButton::DpadRight;
    }
}

[[nodiscard]] bool bit(std::uint32_t bits, PadButton b) noexcept {
    return ((bits >> static_cast<unsigned>(b)) & 1u) != 0u;
}

} // namespace

int RepeatTimer::update(bool held, float dt) noexcept {
    if (!held) {
        *this = RepeatTimer{};
        return 0;
    }
    if (!down) {
        down = true;
        held_s = 0.0f;
        return 1;
    }
    const int before = repeats_by(held_s);
    held_s += dt;
    return repeats_by(held_s) - before;
}

void PadGate::settle(bool busy, std::uint32_t held, std::uint32_t pressed) noexcept {
    if (!busy && was_busy) {
        blocked |= held | pressed;
    }
    was_busy = busy;
}

void ClickWait::moved(float x, float y) noexcept {
    if (std::hypot(x - from_x, y - from_y) >= kClickMovePx) {
        on = false;
    }
}

bool pad_dir_held(const PadState& pad, NavKey dir) noexcept {
    const bool upright = std::abs(pad.left_y) >= std::abs(pad.left_x);
    switch (dir) {
    case NavKey::Up:
        return pad.down(PadButton::DpadUp) || (upright && pad.left_y < -kStickMenu);
    case NavKey::Down:
        return pad.down(PadButton::DpadDown) || (upright && pad.left_y > kStickMenu);
    case NavKey::Left:
        return pad.down(PadButton::DpadLeft) || (!upright && pad.left_x < -kStickMenu);
    case NavKey::Right:
        return pad.down(PadButton::DpadRight) || (!upright && pad.left_x > kStickMenu);
    default:
        return false;
    }
}

void nav_hold_off(PadNav& nav, const PadState& pad) noexcept {
    nav = PadNav{};
    for (std::size_t i = 0; i < kDirs.size(); ++i) {
        if (pad_dir_held(pad, kDirs[i])) {
            nav.blocked = static_cast<std::uint8_t>(nav.blocked | (1u << i));
        }
    }
}

std::vector<NavKey> pad_nav(PadNav& nav, const PadState& pad, std::uint32_t pressed, float dt) {
    std::vector<NavKey> out;
    for (std::size_t i = 0; i < kDirs.size(); ++i) {
        const NavKey dir = kDirs[i];
        // A D-pad tap shorter than a frame still counts once.
        const bool held = pad_dir_held(pad, dir) || bit(pressed, dpad_of(dir));
        const auto mask = static_cast<std::uint8_t>(1u << i);
        if (!held) {
            nav.blocked = static_cast<std::uint8_t>(nav.blocked & ~mask);
        }
        const bool live = held && (nav.blocked & mask) == 0u;
        for (int n = nav.dirs[i].update(live, dt); n > 0; --n) {
            out.push_back(dir);
        }
    }
    constexpr std::array<std::pair<PadButton, NavKey>, 7> kButtons = {{
        {PadButton::A, NavKey::Select},
        {PadButton::B, NavKey::Back},
        {PadButton::X, NavKey::Clear},
        {PadButton::LeftTrigger, NavKey::PrevNation},
        {PadButton::RightTrigger, NavKey::NextNation},
        {PadButton::LeftShoulder, NavKey::PrevPage},
        {PadButton::RightShoulder, NavKey::NextPage},
    }};
    for (const auto& [button, key] : kButtons) {
        if (bit(pressed, button)) {
            out.push_back(key);
        }
    }
    return out;
}

bool PadCode::feed(std::uint32_t held, std::uint32_t pressed) noexcept {
    constexpr std::array<PadButton, 8> kCode{PadButton::RightTrigger,  PadButton::A,
                                             PadButton::LeftStick,     PadButton::B,
                                             PadButton::LeftShoulder,  PadButton::LeftShoulder,
                                             PadButton::RightShoulder, PadButton::DpadUp};
    const auto bit = [](PadButton b) { return 1u << static_cast<unsigned>(b); };
    if ((held & bit(PadButton::Back)) == 0u) {
        step = 0;
        return false;
    }
    const std::uint32_t now = pressed & ~bit(PadButton::Back);
    if (now == 0u) {
        return false;
    }
    if (now == bit(kCode[step])) {
        ++step;
    } else {
        step = now == bit(kCode[0]) ? 1 : 0;
    }
    if (step < kCode.size()) {
        return false;
    }
    step = 0;
    return true;
}

} // namespace wof
