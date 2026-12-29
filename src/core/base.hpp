#pragma once

#include <cstddef>
#include <cstdint>

#include "core/planes.hpp"

namespace wof {

struct World;
struct Rules;
enum class TakeOff : std::uint8_t;

// The SOS escort's fighter for a pilot of `mine`: two steps above it in its nation's line, the
// line's last past its end, and for a plane outside the line (the secret planes) too
// (design/aircraft_roster.md).
[[nodiscard]] PlaneId escort_type(PlaneId mine) noexcept;

// Base visits (design/base.md): flying off the south edge lands you, the runway then stays closed
// for a while, and an SOS opens it and calls an escort. The runway's clock and the escort are part
// of the world, so a host runs them for every client in co-op later.

// tuning.txt `base.*`, all (start) values.
struct BaseParams {
    float bomber_delay_s = 30.0f;   // each bomber through to your base adds this to a cooldown
    float warning_s = 20.0f;        // the strip warns this many seconds' flying from the edge
    float sos_escort_s = 20.0f;     // the escort arrives this long after the SOS
    float escort_after_s = 30.0f;   // and stays this long after an SOS landing's take-off
    float escort_behind_u = 800.0f; // where it appears: this far south of you
    float cover_range_u = 1500.0f;  // it goes for enemies within this of you
    float takeoff_u = 300.0f;       // you take off this far north of the south edge
    int escorts = 4;

    friend constexpr bool operator==(const BaseParams&, const BaseParams&) = default;
};

// Where the runway and the SOS are up to, by the game rules' Runway Usage and SOS rows
// (design/bots_and_rules.md, #361). The runway is shut while any of closed_s, shut_for_wave or
// pending says so (runway_shut).
struct BaseState {
    // Shut for this much longer: a cooldown, or (pending) the longest the wait can still be.
    float closed_s = 0.0f;
    bool shut_for_wave = false; // Runway Usage Once: shut until the next wave's clear
    // Multiplayer: a window ran out with planes that landed in it still at base: the runway is
    // shut, and its cooldown starts at the last of their take-offs.
    bool pending = false;
    // Multiplayer: the Return Window, or the SOS Window, running out (negative: none); the seats
    // that landed in it still at base, and every seat that landed in it (a bit each).
    float window_s = -1.0f;
    bool window_sos = false;
    std::uint32_t landers = 0;
    std::uint32_t landed = 0;
    // While a window runs with every lander off again: how long since the last took off (negative:
    // one is still at base). With nobody flying left who hasn't landed in it, the window closes and
    // its cooldown counts from that take-off (owner, #361).
    float out_s = -1.0f;
    bool window_cleared = false;  // a wave's clear came while it ran: under Once it counts (owner)
    bool sos_used = false;        // the team's SOS: this wave (Every Wave), or this game
    bool sos_open = false;        // the SOS opened it: landings are SOS landings
    float escort_in_s = -1.0f;    // until the escort arrives; negative: none coming
    bool escort_waiting = false;  // you landed first: it meets you at take-off
    float escort_leave_s = -1.0f; // after a take-off: until it heads home

    friend constexpr bool operator==(const BaseState&, const BaseState&) = default;
};

// Training keeps today's runway (owner, #361): shut this long after each take-off.
inline constexpr float kTrainingRunwayS = 120.0f;

// Whether the runway is shut: landing turns you back, and an SOS can open it.
[[nodiscard]] bool runway_shut(const BaseState& s) noexcept;
// The dashboard's runway dial (#361): how long the runway is still shut (0: open), and the
// needle's whole turn. Its full mark is the Runway Cooldown, or more while a window's landers are
// still at base (the longest the wait can still be); under Once it reads full until the clear.
struct RunwayDial {
    float closed_s = 0.0f;
    float full_s = 0.0f;
};
[[nodiscard]] RunwayDial runway_dial(const World& w) noexcept;
// Whether an SOS can be called for seat `seat` (singleplayer: 0) by the SOS rule: not Disabled,
// the team's unused (Every Wave, Once per Game) or that player's (Once per Player), or any time
// (Unlimited). The runway must also be shut (call_sos).
[[nodiscard]] bool sos_available(const World& w, int seat) noexcept;

// Calls the SOS if it can be: the runway is shut, an SOS is available for `user` (the player who
// asked for it; -1: the caller) and the caller's plane (body `caller`; singleplayer's is 0) is
// flying. True if called.
bool call_sos(World& w, const Rules& rules, int caller = 0, int user = -1);

// One tick: the runway's clock and the escort's arrival and leaving. Singleplayer's waits while
// you're not flying; multiplayer's runway clock always runs, and the escort's arrival waits only
// while nobody is flying (core/seats.hpp).
void base_tick(World& w, const Rules& rules, float dt);

// Body `body` has landed (singleplayer's is 0). True if it was an SOS landing. In singleplayer an
// escort not yet arrived waits for your take-off; in multiplayer it comes on for the others, and
// the first landing while the runway is open starts the Return Window (or, under the SOS, the
// SOS Window).
bool land(World& w, int body = 0) noexcept;

// Takes off again: a serviced plane (body 0, with fit `fit`) just north of the south edge, the
// runway shut behind it by Runway Usage (Cooldown: for the cooldown; Once: until the next wave's
// clear; Open: never), and after an SOS landing the escort for a while longer. `training_s`, when
// positive, is Training's own fixed cooldown (it keeps today's runway).
void take_off(World& w, const Rules& rules, int fit, float training_s = 0.0f);

// Multiplayer's take-off (core/seats.hpp): seat `body`'s plane, fit `body`, from its formation
// spot. A take-off never shuts the runway (the windows run their full time, owner); a lander's
// is counted toward the cooldown, and the first from an SOS landing starts the escort's leaving.
// Rounds and bombs in the air fly on.
void take_off(World& w, const Rules& rules, int body, TakeOff kind);

// The escort fighters still flying and with you.
[[nodiscard]] int escorts_flying(const World& w) noexcept;

} // namespace wof
