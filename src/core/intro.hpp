#pragma once

#include <cstdint>

#include "core/view_xf.hpp"

namespace wof {

// The mission intro (design/flight.md, A run's opening; #233): a run opens with a second's
// wait, then your plane flies in from below the screen to its spot over ground that fills the
// panel's strip; the dashboard comes up dark, flickers on, and its needles swing up from zero; then
// your controls go live and the world starts moving. Nothing else moves until then: the plane isn't
// really travelling, it's only drawn sliding in. A run's start plays it (a new run, Fly again,
// Restart, the training range); a take-off from base starts live.
//
// The intro's clock is here, pure, one for each player. It reads no input: the front end asks
// intro_tick whether the world takes the tick, and draws what the phase says.

// tuning.txt `intro.*`, all (start) values.
struct IntroParams {
    float delay_s = 1.0f;      // the wait before your plane appears
    float flicker_s = 0.5f;    // the panel flickering up from dark
    float swing_s = 0.5f;      // its needles swinging up from zero
    float title_fade_s = 0.3f; // the title fading once your controls are live
    float dark_share = 0.3f;   // how bright the panel is while it's dark, of its lit brightness

    friend constexpr bool operator==(const IntroParams&, const IntroParams&) = default;
};

enum class IntroPhase : std::uint8_t {
    Wait,    // the view sits still; the plane hasn't appeared
    FlyIn,   // the plane slides up the screen to its spot
    Flicker, // the panel is up, flickering between dark and lit
    Swing,   // lit, its needles swinging up from zero
    Live     // your controls work and the world runs
};

struct Intro {
    float t_s = 0.0f;          // seconds since the run started, up to the end of the swing
    float fly_in_s = 0.0f;     // the fly-in's length: set from the view, until the fly-in's over
    float since_live_s = 0.0f; // seconds since the controls went live (for the title's fade)
    bool live = false;         // latched: once live, always live

    friend constexpr bool operator==(const Intro&, const Intro&) = default;
};

// An intro that's over already: a take-off from base, a screenshot.
[[nodiscard]] Intro intro_live_now() noexcept;

// How far south of its spot, in ground units, a plane at world (x, y) and height z has to start to
// be clear of the bottom of a play area `full_h` pixels tall in the view `xf`: the further of the
// plane and its shadow, which don't move down the view as fast as each other.
[[nodiscard]] float intro_distance_u(const ViewXf& xf, float x, float y, float z,
                                     int full_h) noexcept;

// The fly-in's length in seconds: the distance the plane comes at its start speed. 0 with no speed.
[[nodiscard]] float fly_in_seconds(float distance_u, float speed_u_s) noexcept;

// Sets the fly-in's length. It only takes effect before the fly-in has ended: a window resized
// later changes nothing, and never takes the controls back.
void intro_set_fly_in(Intro& i, const IntroParams& p, float seconds) noexcept;

// One tick (`dt` seconds). Returns whether the world takes it: false until your controls are live,
// true from the tick they go live on. Hold the clock still while paused by not calling it.
[[nodiscard]] bool intro_tick(Intro& i, const IntroParams& p, float dt) noexcept;

// Everything since the run started, past the end too: how far a screenshot's --intro has got.
[[nodiscard]] float intro_elapsed_s(const Intro& i) noexcept;

[[nodiscard]] IntroPhase intro_phase(const Intro& i, const IntroParams& p) noexcept;
[[nodiscard]] bool intro_live(const Intro& i) noexcept;

// How long the plane still has to fly before it reaches its spot: all of the fly-in while it waits,
// 0 from then on. And as a share of the fly-in, 1 to 0.
[[nodiscard]] float slide_remaining_s(const Intro& i, const IntroParams& p) noexcept;
[[nodiscard]] float slide_share(const Intro& i, const IntroParams& p) noexcept;

// Whether the dashboard is on screen: from the flicker on. The ground fills its strip before.
[[nodiscard]] bool panel_shown(const Intro& i, const IntroParams& p) noexcept;
// Whether it's lit at this moment: dark and lit by turns through the flicker, always lit after.
[[nodiscard]] bool panel_lit(const Intro& i, const IntroParams& p) noexcept;

// How far the needles have swung from zero to their readings, 0 to 1, in the swing: they spring
// past the reading by `overshoot` (the wag's own, look.wag_overshoot) and settle back. 0 before
// the swing and 1 after.
[[nodiscard]] float needle_swing(const Intro& i, const IntroParams& p, float overshoot) noexcept;

// The title's opacity, 1 to 0: full until your controls are live, then fading out.
[[nodiscard]] float title_alpha(const Intro& i, const IntroParams& p) noexcept;

} // namespace wof
