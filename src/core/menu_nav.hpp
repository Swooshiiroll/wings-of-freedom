#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/controls.hpp"

namespace wof {

// Menus by pad (design/controller.md, Menus; #320): your pad's sticks and buttons as menu keys,
// and the game's own repeat for a direction held, on the pad and the keyboard alike.

// What a pad press means in a menu. The directions, Select, Back and Clear are the keys' jobs
// (Up, Down, Left, Right, Enter, Esc, Delete); the tabs are the plane screen's (and the Hangar's)
// nation and era page, from anywhere on the screen.
enum class NavKey : std::uint8_t {
    Up,
    Down,
    Left,
    Right,
    Select,     // A / Cross
    Back,       // B / Circle
    Clear,      // X / Square: take a binding off
    PrevNation, // LT / L2
    NextNation, // RT / R2
    PrevPage,   // LB / L1
    NextPage,   // RB / R1
};

inline constexpr float kRepeatFirstS = 0.4f; // a held direction steps again after this
inline constexpr float kRepeatEveryS = 0.1f; // and then this often
inline constexpr float kStickMenu = 0.5f;    // the stick counts past half its travel

// One held direction: a step at the press, then one at 0.4 s and every 0.1 s after, while held.
// Timed by the game, not the system's key repeat.
struct RepeatTimer {
    float held_s = 0.0f;
    bool down = false;

    // The steps this frame (0 once let go).
    int update(bool held, float dt) noexcept;
};

// Your pad in the menus.
struct PadNav {
    std::array<RepeatTimer, 4> dirs{}; // Up, Down, Left, Right
    // Directions held when a menu came up: they count only once let go, so a stick pushed in
    // flight doesn't run down the pause menu.
    std::uint8_t blocked = 0;
};

// Your pad's buttons between the menus and flight (design/controller.md, In flight, other
// details): a button held, or pressed, as a menu closes is no flight input until it's let go, so
// resuming with B doesn't jump to the next target and Fly with A doesn't switch the heavy weapon.
// The mouse's buttons have one too (#445), so a click on Resume doesn't fire.
struct PadGate {
    std::uint32_t blocked = 0; // one bit a PadButton, or a mouse button (SDL_BUTTON_MASK)
    bool was_busy = true;      // a menu showed last frame (the game starts on the title)

    // Each frame, before anything reads the pad: what's been let go counts again.
    void begin(std::uint32_t held) noexcept { blocked &= held; }
    // After the frame's menu input and pause, `busy` whether a menu shows now.
    void settle(bool busy, std::uint32_t held, std::uint32_t pressed) noexcept;
    // The presses (or buttons held) that are flight input.
    [[nodiscard]] std::uint32_t flight(std::uint32_t buttons) const noexcept {
        return buttons & ~blocked;
    }
};

// The clicks that wait as a menu takes over from flying with a mouse button bound (#445, owner
// 2026-12-22): one can open by itself mid-burst, and a click meant to fire mustn't choose a row
// unseen. They count again once the pointer has clearly moved from where it was then: a nudge from
// clicking isn't enough.
inline constexpr float kClickMovePx = 12.0f; // in the window's pixels (owner: about 12)
struct ClickWait {
    bool on = false;
    float from_x = 0.0f;
    float from_y = 0.0f;

    void start(float x, float y) noexcept { *this = {true, x, y}; }
    void stop() noexcept { on = false; }
    void moved(float x, float y) noexcept; // the pointer is there now
};

// A direction held on the pad: the D-pad, or the left stick past half its travel along its
// stronger axis (a diagonal push moves one way, up or down first when it's even).
[[nodiscard]] bool pad_dir_held(const PadState& pad, NavKey dir) noexcept;

// A menu has just come up: what's held now waits to be let go.
void nav_hold_off(PadNav& nav, const PadState& pad) noexcept;

// This frame's menu keys from your pad, in order: the directions (with repeat), then the
// buttons pressed since the last frame (`pressed`, one bit a PadButton; they never repeat).
[[nodiscard]] std::vector<NavKey> pad_nav(PadNav& nav, const PadState& pad, std::uint32_t pressed,
                                          float dt);

// The pad's secret codes on the plane screen, with Select held: RAPTOR's is R2 A L3 B L1 L1 R1 Up;
// the XF-77 Starling's is the Konami sequence, Up Up Down Down Left Right Left Right. A wrong
// press, or letting Select go, starts it over.
inline constexpr std::array<PadButton, 8> kPadCodeRaptor{
    PadButton::RightTrigger,  PadButton::A,
    PadButton::LeftStick,     PadButton::B,
    PadButton::LeftShoulder,  PadButton::LeftShoulder,
    PadButton::RightShoulder, PadButton::DpadUp};
inline constexpr std::array<PadButton, 8> kPadCodeXwing{
    PadButton::DpadUp,   PadButton::DpadUp,    PadButton::DpadDown, PadButton::DpadDown,
    PadButton::DpadLeft, PadButton::DpadRight, PadButton::DpadLeft, PadButton::DpadRight};
struct PadCode {
    std::size_t step = 0;
    std::array<PadButton, 8> code = kPadCodeRaptor;

    PadCode() noexcept = default;
    explicit constexpr PadCode(std::array<PadButton, 8> c) noexcept : code(c) {}

    // This frame's held and newly pressed buttons; true as the last one goes in.
    bool feed(std::uint32_t held, std::uint32_t pressed) noexcept;
};

} // namespace wof
