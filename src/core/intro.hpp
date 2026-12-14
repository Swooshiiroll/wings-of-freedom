#pragma once

#include <cstdint>

#include "core/body.hpp"
#include "core/view_xf.hpp"

namespace wof {

// The mission intro (design/flight.md, A run's opening; #233): a run opens with a second's wait,
// then your plane flies in from below the screen to its spot over ground that fills the panel's
// strip. There the dashboard slides up from the bottom; its damage diagram flickers alive and its
// needles swing up from zero while your plane flies on, with no controls; then your controls go
// live and the world starts moving. Until then the world holds still (no wave clock, enemies, flak
// or drones): in the fly-in the plane isn't really travelling, only drawn sliding in; after it your
// plane really flies and nothing else does. A run's start plays it (a new run, Fly again, Restart,
// the training range); a take-off from base starts live.
//
// The intro's clock is here, pure, one for each player. It reads no input: the front end asks
// intro_tick whether the world takes the tick, and draws what the phase says.
//
// Co-op has its own opening (design/multiplayer.md, The co-op opening): at the game's start the
// formation really flies in, hands-off, timed for the furthest view (a fixed fly-in), with the
// camera on the leader; then the camera glides to your plane (the Glide phase) before your
// dashboard comes up. A network game never pauses, so its world isn't held: everyone flies
// hands-off and the first wave waits the opening's length.

// tuning.txt `intro.*`, all (start) values.
struct IntroParams {
    float delay_s = 1.0f;      // the wait before your plane appears
    float slide_s = 1.0f;      // the dashboard sliding up from the bottom of the screen
    float flicker_s = 0.5f;    // the damage diagram flickering alive, over the start of the swing
    float swing_s = 2.0f;      // the needles swinging up from zero
    float title_fade_s = 0.3f; // the title fading once your controls are live
    float dark_share = 0.5f;   // how bright the diagram is while it's dark, of its lit brightness
    // Co-op (owner, 2026-12-13): the formation's fly-in, timed for a Far zoom on a 1080p window,
    // and the camera's glide from the leader to your plane.
    float co_op_fly_in_s = 6.0f;
    float co_op_glide_s = 1.0f;

    friend constexpr bool operator==(const IntroParams&, const IntroParams&) = default;
};

enum class IntroPhase : std::uint8_t {
    Wait,    // the view sits still; the plane hasn't appeared
    FlyIn,   // the plane slides up the screen to its spot, the world held (co-op: really flies)
    Glide,   // co-op only: the camera glides from the leader to your plane; the planes fly on
    SlideIn, // the dashboard slides up; your plane flies on, with no controls
    Swing,   // the needles swing up and the diagram flickers alive; your plane flies on
    Live     // your controls work and the world runs
};

struct Intro {
    float t_s = 0.0f;          // seconds since the run started, up to the end of the swing
    float fly_in_s = 0.0f;     // the fly-in's length: set from the view, until the fly-in's over
    bool fly_in_set = false;   // it has been (the clock holds at the start until it is)
    float since_live_s = 0.0f; // seconds since the controls went live (for the title's fade)
    bool live = false;         // latched: once live, always live
    bool co_op = false;        // the co-op opening: a fixed fly-in, a glide, the world not held
    float glide_s = 0.0f;      // the camera's glide (co-op; none in singleplayer)

    friend constexpr bool operator==(const Intro&, const Intro&) = default;
};

// An intro that's over already: a take-off from base, a screenshot.
[[nodiscard]] Intro intro_live_now() noexcept;

// The co-op opening, from its start: its fly-in fixed (intro_set_fly_in leaves it), and its glide.
[[nodiscard]] Intro intro_co_op(const IntroParams& p) noexcept;

// Whether the intro holds the world still: singleplayer's, until your controls are live. The co-op
// opening never does (a network game never pauses).
[[nodiscard]] bool intro_holds_world(const Intro& i) noexcept;

// The whole opening's length, from the run's start to the controls going live: what co-op's first
// wave waits on top of its own delay.
[[nodiscard]] float intro_length_s(const Intro& i, const IntroParams& p) noexcept;

// Seconds until the plane (co-op: the leader) arrives at its spot, the wait included; 0 from then.
[[nodiscard]] float to_arrival_s(const Intro& i, const IntroParams& p) noexcept;

// How far the camera's glide from the leader to your plane has got, 0 to 1, eased: 0 before it
// and 1 after (and always 1 with no glide).
[[nodiscard]] float glide_share(const Intro& i, const IntroParams& p) noexcept;

// The plane the camera frames in the co-op opening: the leader where it will be when it arrives
// (the camera waits there while the formation flies in, the leader flying level at its speed),
// then partway to yours over the glide, then yours. Outside it, and in singleplayer, yours.
[[nodiscard]] Body opening_eye(const Intro& i, const IntroParams& p, const Body& leader,
                               const Body& yours) noexcept;

// How far south of its spot, in ground units, a plane at world (x, y) and height z has to start to
// be clear of the bottom of a play area `full_h` pixels tall in the view `xf`: the further of the
// plane and its shadow, which don't move down the view as fast as each other.
[[nodiscard]] float intro_distance_u(const ViewXf& xf, float x, float y, float z,
                                     int full_h) noexcept;

// The fly-in's length in seconds: the distance the plane comes at its start speed. 0 with no speed.
[[nodiscard]] float fly_in_seconds(float distance_u, float speed_u_s) noexcept;

// Sets the fly-in's length. Until it's first set the clock holds at the start, so it makes no
// difference whether a tick or the first drawing comes first. After that it only takes effect
// before the fly-in has ended: a window resized later changes nothing, and never takes the
// controls back. The co-op opening's is fixed: this leaves it.
void intro_set_fly_in(Intro& i, const IntroParams& p, float seconds) noexcept;

// One tick (`dt` seconds). Returns whether the world takes it: false until your controls are live,
// true from the tick they go live on. Hold the clock still while paused by not calling it.
[[nodiscard]] bool intro_tick(Intro& i, const IntroParams& p, float dt) noexcept;

// Everything since the run started, past the end too: how far a screenshot's --intro has got.
[[nodiscard]] float intro_elapsed_s(const Intro& i) noexcept;

[[nodiscard]] IntroPhase intro_phase(const Intro& i, const IntroParams& p) noexcept;
[[nodiscard]] bool intro_live(const Intro& i) noexcept;

// Whether your plane really flies, with no controls, while the world still holds: from the
// dashboard's slide up (co-op: the glide) to the end of the swing.
[[nodiscard]] bool intro_flying(const Intro& i, const IntroParams& p) noexcept;

// How long the plane still has to fly in before it reaches its spot: all of the fly-in while it
// waits, 0 from then on. And as a share of the fly-in, 1 to 0.
[[nodiscard]] float fly_in_remaining_s(const Intro& i, const IntroParams& p) noexcept;
[[nodiscard]] float fly_in_share(const Intro& i, const IntroParams& p) noexcept;

// How much of the dashboard is still below the bottom of the screen, 1 to 0: all of it until the
// slide starts (after co-op's glide), easing in over `slide_s`, none from then on.
[[nodiscard]] float panel_slide(const Intro& i, const IntroParams& p) noexcept;
// Whether the dashboard is on screen at all: from its slide on.
[[nodiscard]] bool panel_shown(const Intro& i, const IntroParams& p) noexcept;
// Whether the damage diagram is lit at this moment: dark while the panel slides in, then dark and
// lit by turns over the first `flicker_s` of the swing, always lit after.
[[nodiscard]] bool diagram_lit(const Intro& i, const IntroParams& p) noexcept;

// How far the needles have swung from zero to their readings, 0 to 1, in the swing: they spring
// past the reading by `overshoot` (the wag's own, look.wag_overshoot) and settle back. 0 before
// the swing and 1 after.
[[nodiscard]] float needle_swing(const Intro& i, const IntroParams& p, float overshoot) noexcept;

// The title's opacity, 1 to 0: full until your controls are live, then fading out.
[[nodiscard]] float title_alpha(const Intro& i, const IntroParams& p) noexcept;

} // namespace wof
