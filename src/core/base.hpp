#pragma once

#include <cstddef>
#include <cstdint>

#include "core/planes.hpp"

namespace wof {

struct World;
struct Rules;
enum class TakeOff : std::uint8_t;

// The SOS escort's fighter for a pilot of `mine`: two steps above it in its nation's line, the
// line's last past its end, and for a plane outside the line (the secret one) too
// (design/aircraft_roster.md).
[[nodiscard]] PlaneId escort_type(PlaneId mine) noexcept;

// Base visits (design/base.md): flying off the south edge lands you, the runway then stays closed
// for a while, and an SOS opens it and calls an escort. The runway's clock and the escort are part
// of the world, so a host runs them for every client in co-op later.

// tuning.txt `base.*`, all (start) values.
struct BaseParams {
    float closed_s = 120.0f;        // the runway stays closed this long after a take-off
    float bomber_delay_s = 30.0f;   // and each bomber through to your base adds this while it is
    float warning_s = 20.0f;        // the strip warns this many seconds' flying from the edge
    float sos_escort_s = 20.0f;     // the escort arrives this long after the SOS
    float escort_after_s = 30.0f;   // and stays this long after an SOS landing's take-off
    float escort_behind_u = 800.0f; // where it appears: this far south of you
    float cover_range_u = 1500.0f;  // it goes for enemies within this of you
    float takeoff_u = 300.0f;       // you take off this far north of the south edge
    int escorts = 4;

    friend constexpr bool operator==(const BaseParams&, const BaseParams&) = default;
};

// Where the runway and the SOS are up to. Closed at 0 means open.
struct BaseState {
    float closed_s = 0.0f;        // closed for this much longer
    bool sos_used = false;        // this wave
    bool sos_open = false;        // the SOS opened it: the next landing is an SOS landing
    float escort_in_s = -1.0f;    // until the escort arrives; negative: none coming
    bool escort_waiting = false;  // you landed first: it meets you at take-off
    float escort_leave_s = -1.0f; // after a take-off: until it heads home

    friend constexpr bool operator==(const BaseState&, const BaseState&) = default;
};

// Calls the SOS if it can be: the runway is closed, this wave's SOS is unused and the caller's
// plane (body `caller`; singleplayer's is 0) is flying. True if called.
bool call_sos(World& w, const Rules& rules, int caller = 0);

// One tick: the runway's clock and the escort's arrival and leaving. Singleplayer's waits while
// you're not flying; multiplayer's runway clock always runs, and the escort's arrival waits only
// while nobody is flying (core/seats.hpp).
void base_tick(World& w, const Rules& rules, float dt);

// Body `body` has landed (singleplayer's is 0). True if it was an SOS landing. In singleplayer an
// escort not yet arrived waits for your take-off; in multiplayer it comes on for the others.
bool land(World& w, int body = 0) noexcept;

// Takes off again: a serviced plane (body 0, with fit `fit`) just north of the south edge, the
// runway closed behind it, and after an SOS landing the escort for a while longer.
void take_off(World& w, const Rules& rules, int fit);

// Multiplayer's take-off (core/seats.hpp): seat `body`'s plane, fit `body`, from its formation
// spot. Only a take-off after a landing closes the runway; the one that does after an SOS
// landing ends the SOS, and the escort stays escort_after_s more. Rounds and bombs in the air fly
// on.
void take_off(World& w, const Rules& rules, int body, TakeOff kind);

// The escort fighters still flying and with you.
[[nodiscard]] int escorts_flying(const World& w) noexcept;

} // namespace wof
