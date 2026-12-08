#pragma once

#include <vector>

#include "core/planes.hpp"
#include "core/range_setup.hpp"

namespace wof {

struct World;
struct Rules;

// The training range (design/training.md): a world with your plane and whatever you chose around
// you, enemies and flak that come back, and counts of how you're doing. No points, no progress.
// The front end builds your plane as body 0, calls range_start, then range_tick after each step.

inline constexpr float kRangeStartY = 480.0f;       // a flight starts as a mission does
inline constexpr float kRangeSpawnAheadU = 2000.0f; // enemies appear this far ahead of you
inline constexpr float kRangeReturnS = 5.0f;        // and come back this long after they're gone
inline constexpr float kRangeFlakAheadU = 2500.0f;  // the battery is this far north of the start

// The plane you fly: the one chosen, or the hangar nation's first fighter.
[[nodiscard]] PlaneId range_plane(const RangeSetup& s, Nation home) noexcept;
// The nations you may fight: the playable ones on the other side from your plane. With more than
// one, "their nation" can be chosen (design/aircraft_roster.md, training).
[[nodiscard]] Foes range_foes(const RangeSetup& s, Nation home) noexcept;
// The enemy's nation, for its flak: the one chosen if it's a foe, else the first foe.
[[nodiscard]] Nation range_enemy(const RangeSetup& s, Nation home) noexcept;
// What "their plane" and "their bomber" offer: the planes of the nation chosen, or (mixed) of
// every foe.
[[nodiscard]] std::vector<PlaneId> range_fighters(const RangeSetup& s, Nation home);
[[nodiscard]] std::vector<PlaneId> range_bombers(const RangeSetup& s, Nation home);
// The chosen enemy fighter or bomber, if it's one of those offered; -1: mixed.
[[nodiscard]] int range_choice(int chosen, const std::vector<PlaneId>& offered) noexcept;

struct RangeStats {
    int fired = 0;              // your rounds
    int hits = 0;               // of them, on planes and targets
    int taken = 0;              // hits and blasts on you, even when they can't hurt
    int downed = 0;             // enemies you've shot down
    float group_s = 0.0f;       // how long the enemies up now have been up
    float last_group_s = -1.0f; // how long the last lot lasted; -1: none yet
    float last_miss_u = -1.0f;  // your last bomb's miss from a ground target; -1: none
    float best_miss_u = -1.0f;

    friend constexpr bool operator==(const RangeStats&, const RangeStats&) = default;
};

struct Range {
    RangeStats stats;
    float enemy_wait_s = 0.0f; // with none up, until the next lot
    float flak_wait_s = 0.0f;
};

// Puts the chosen targets, flak and enemies round body 0, and sets its switches (unhurt,
// endless). Any of them already in the world go first, so it also applies a changed setup
// mid-flight; your plane and the counts stay.
void range_start(Range& range, World& w, const Rules& rules, const RangeSetup& s, Nation home);

// After a step: counts what happened, and brings back enemies and flak that are all gone.
void range_tick(Range& range, World& w, const Rules& rules, const RangeSetup& s, Nation home);

} // namespace wof
