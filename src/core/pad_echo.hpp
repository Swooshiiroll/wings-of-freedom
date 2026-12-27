#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/controls.hpp"

namespace wof {

// One pad press arriving twice (design/controller.md, One press, once). With Steam running and the
// game started outside it, Steam's desktop layout types a key for each of the pad's buttons while
// the game reads the same pad itself. The pad's press counts; the key that echoes it doesn't.

// The keys and clicks Steam's desktop layouts type for a pad.
enum class EchoKey : std::uint8_t {
    Up, // the D-pad and the left stick
    Down,
    Left,
    Right,
    Enter,      // A
    Escape,     // B, Start
    Space,      // Y; B on Steam's PlayStation and Xbox layouts
    Tab,        // Back
    LeftCtrl,   // LB
    LeftAlt,    // RB
    LeftShift,  // the right stick's click, on Steam's PlayStation and Xbox layouts
    PageUp,     // X there
    PageDown,   // Y there
    LeftClick,  // RT; the right stick's click on the Steam Controller's and the Deck's
    RightClick, // LT
};
inline constexpr std::size_t kEchoKeys = 15;

inline constexpr std::uint64_t kEchoNs = 200'000'000; // a key this close to its pad press echoes it
// A key that acted before its pad press did keeps that press from acting for this long: a stick
// takes a moment from where Steam counts it to where the menus do.
inline constexpr std::uint64_t kSpentNs = 1'000'000'000;
// Steam may count a stick or trigger much sooner than the game does (its PlayStation layout from 6%
// of the stick's travel), so the least push tells. It has to be moving, so a stick that rests off
// centre never takes the keyboard's arrows away.
inline constexpr float kEchoLean = 0.06f;
inline constexpr float kEchoMove = 0.03f;

class PadEcho {
  public:
    // Before a frame's first look at the pad. Its presses are told again at each look, and are new
    // only once.
    void new_frame() noexcept { told_ = 0; }
    // Your pad now, and the buttons pressed since the last frame, let go again or not: each frame,
    // and before a key. The presses still queued behind that key count too, or a tap shorter than
    // the frame would look like no press.
    void see(const PadState& pad, std::uint32_t pressed, std::uint64_t now_ns) noexcept;

    // A real key or click went down at `at_ns`: true if it echoes the pad, so it isn't a press.
    [[nodiscard]] bool key_down(EchoKey k, std::uint64_t at_ns) noexcept;
    // The same key, where it's the one that counts: its pad press is spent instead.
    void key_acts(EchoKey k, std::uint64_t at_ns) noexcept;
    void key_up(EchoKey k) noexcept { of(k).down = of(k).echo = false; }
    // Whether a key held now is the pad's echo: nothing should read it as held.
    [[nodiscard]] bool echoing(EchoKey k) const noexcept {
        return twins_[static_cast<std::size_t>(k)].echo;
    }

    // Whether the pad press a key goes with was the stick's, not a button's: where the stick has no
    // job, the event counts, but the key held on is still the pad's.
    [[nodiscard]] bool by_stick(EchoKey k) const noexcept {
        return twins_[static_cast<std::size_t>(k)].stick;
    }

    // The key came first and has acted already: true once, for the pad press it goes with.
    [[nodiscard]] bool spent(EchoKey k) noexcept;
    // A menu came up: nothing before it spends a press in it.
    void forget_spent() noexcept;

  private:
    struct Twin {
        bool pressed = false;    // the pad has pressed it, between:
        std::uint64_t from = 0;  // when the pad was last seen without the press
        std::uint64_t to = 0;    // and when it was seen with it
        std::uint64_t acted = 0; // when a key of its own last went down
        bool fresh = false;      // that key has no pad press to go with it so far
        bool stick = false;      // the pad's press was the stick's
        bool down = false;
        bool echo = false;
        std::uint64_t spent_to = 0; // the pad press is spent until then
    };
    [[nodiscard]] static bool matches(const Twin& t, std::uint64_t at_ns) noexcept {
        return t.pressed && at_ns + kEchoNs >= t.from && at_ns <= t.to + kEchoNs;
    }
    [[nodiscard]] Twin& of(EchoKey k) noexcept { return twins_[static_cast<std::size_t>(k)]; }

    std::array<Twin, kEchoKeys> twins_{};
    PadState rest_;             // where the sticks and triggers last came to rest
    std::uint32_t buttons_ = 0; // held when last seen
    std::uint32_t told_ = 0;    // pressed this frame, and seen already
    std::uint64_t seen_ = 0;
};

} // namespace wof
