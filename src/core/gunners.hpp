#pragma once

#include <array>
#include <cstddef>

#include "core/body.hpp"

namespace wof {

struct World;
struct Rules;
struct PlaneType;

// Gunners (design/flight.md, Bombers; Your rear gunner): a bomber's nose, dorsal and ventral ones,
// and a fighter's rear gunner (the Bf 110C's, the Ju 87D's), each firing the real gun at its real
// rate in short bursts at the nearest plane of the other side within range in its arc. An AI
// pilot's aim as well as their pilot; a player's at a fixed middling skill. Their rounds carry the
// plane's own motion, as the pilot's do, and they lead the target for the round's real flight:
// where its seen motion, climb or dive included, takes it by the time the round gets there.

// The gunners' numbers (tuning.txt `gunner.*`), all (start) values.
struct GunnerParams {
    float range_u = 160.0f;
    float burst_s = 0.6f;          // fire this long
    float pause_s = 0.6f;          // then wait this long
    float nose_arc_deg = 60.0f;    // each side of straight ahead
    float dorsal_arc_deg = 120.0f; // each side of the tail, level or above
    float ventral_arc_deg = 60.0f; // each side of the tail, level or below
    float level_u = 5.0f;          // how far above or below still counts as level

    friend constexpr bool operator==(const GunnerParams&, const GunnerParams&) = default;
};

// One gunner's state between ticks.
struct GunnerState {
    float look_s = 0.0f; // until the next look
    float seen_age_s = 0.0f;
    float seen_x = 0.0f;
    float seen_y = 0.0f;
    float seen_z = 0.0f;
    float seen_vx = 0.0f;
    float seen_vy = 0.0f;
    float seen_vz = 0.0f;
    float off_deg = 0.0f; // the current aim error, across and up or down
    float off_pitch_deg = 0.0f;
    float burst_s = 0.0f; // left of the burst or the pause
    bool firing = false;

    friend constexpr bool operator==(const GunnerState&, const GunnerState&) = default;
};

// The gunners of a player's plane, which has no AI pilot to keep them: one per body, so each
// player in co-op has their own (World::crews).
struct Crew {
    int body = -1;
    std::array<GunnerState, kGunners> gunners{};

    friend constexpr bool operator==(const Crew&, const Crew&) = default;
};

// Whether a target at (dx, dy, dz) from a plane heading `heading_deg` is in gunner `gunner`'s arc
// (0 nose, 1 dorsal, 2 ventral) and range, by the bombers' arcs.
[[nodiscard]] bool in_gunner_arc(int gunner, float heading_deg, float dx, float dy, float dz,
                                 const GunnerParams& p) noexcept;
// The same on a plane of type `t`: a rear gunner of a plane with its own arc (a fighter's,
// PlaneType::gunner_arc_deg > 0) fires within that each side of the tail, from gunner_down_deg
// below level to gunner_up_deg above (within level_u of level always counts); every other gunner
// has the bombers' arcs.
[[nodiscard]] bool in_gunner_arc(int gunner, const PlaneType& t, float heading_deg, float dx,
                                 float dy, float dz, const GunnerParams& p) noexcept;

// The crew of body `body`, a player's plane: made the first time it's asked for.
[[nodiscard]] Crew& crew_of(World& w, std::size_t body);

// One tick of a plane's gunners, whoever flies it: each one in action tracks the nearest plane of
// the other side in its arc and fires into the world, holding fire rather than hit its own side.
// An AI pilot's gunners aim as well as it does, and hold fire with it (training); a player's at
// gunner_skill (core/ai.hpp).
void fire_gunners(World& w, std::size_t body, const Rules& rules);

} // namespace wof
