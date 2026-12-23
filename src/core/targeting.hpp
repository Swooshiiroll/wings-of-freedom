#pragma once

#include <cstddef>
#include <cstdint>

#include "core/input.hpp"

namespace wof {

struct World;
struct Rules;
struct Body;
enum class HeightRule : std::uint8_t; // core/weapons.hpp

// The targeting gauge (design/dashboard.md): which enemy it has locked, and how to line up on it.
// The gauge only reads the world. Auto-targeting, an option, steers by adding to your input
// command. Each player has their own lock.

struct TargetLock {
    int body = -1; // the enemy plane locked, or -1
};

// Keeps the lock on a flying enemy plane. With none locked before, or the locked one shot down or
// gone, it takes the closest to body `me` (across the ground). `next` (T's tap) moves to the next
// one further out, going round from the farthest to the closest; `sighted` (T held) jumps to the
// one nearest the nose (#396).
void update_lock(TargetLock& lock, const World& w, std::size_t me, bool next, bool sighted = false);

struct AimSolution {
    bool locked = false;
    float turn_deg = 0.0f;  // turn this much right (positive) or left to line up
    float pitch_deg = 0.0f; // raise (positive) or lower the nose this much
    float range_u = 0.0f;   // to the enemy, across the ground
    float aim_z = 0.0f;     // the height of the point to line up on
    bool lead = false;      // in gun reach: lined up means on where it will be
    bool on_target = false; // firing now would hit
};

// How body `me` lines up on body `target` (-1 or gone: nothing locked). Out of gun reach it points
// at the plane; in reach, at where the plane will be when a round gets there. Whether a shot would
// hit is judged by Rules::height_rule, which the game sets for you (core/weapons.hpp
// your_height_rule).
[[nodiscard]] AimSolution aim_at(const World& w, const Rules& rules, std::size_t me, int target);
// The same, judged by height rule `rule`: a bot's is the Enemy Aiming Tolerance, which its rounds
// are judged by (#375).
[[nodiscard]] AimSolution aim_at(const World& w, const Rules& rules, std::size_t me, int target,
                                 HeightRule rule);
// The same sum for any plane on any other, whoever's they are: an enemy pilot's shot at you (#432).
[[nodiscard]] AimSolution aim_on(const Rules& rules, const Body& self, const Body& them,
                                 HeightRule rule);

// The lead (#375): where a plane at (x, y, z) moving at (vx, vy, vz) u/s will be when a round
// from `self`'s first gun gets there (refined three times, from muzzle_u ahead of `self`), and
// whether that's within the round's reach (its life_s). The gauge and the bots use the same sum.
struct Lead {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float flight_s = 0.0f; // the round's time to get there
    bool reach = false;    // within the round's life
};
[[nodiscard]] Lead lead_of(const Rules& rules, const Body& self, float x, float y, float z,
                           float vx, float vy, float vz) noexcept;
// The lead on plane `them` as it flies now (its heading, pitch and speed): the gauge's sum.
[[nodiscard]] Lead lead_on(const Rules& rules, const Body& self, const Body& them) noexcept;

// Auto-targeting (design/dashboard.md): each player's own choice, in Options.
enum class AutoTargeting : std::uint8_t {
    Off,
    Slight, // a gentle pull toward the aim point
    Hard,   // a firm one, and it works the throttle
};
inline constexpr int kAutoTargetings = 3;

// Auto-targeting's numbers (tuning.txt `autotarget.*`), all (start) values.
struct AutoTargetParams {
    float engage_turn_deg = 15.0f; // takes hold with the aim point within these of the nose
    float engage_pitch_deg = 10.0f;
    float slight_release_deg = 20.0f; // and lets go past this, in turn or pitch
    float hard_release_deg = 45.0f;
    float slight_strength = 0.25f; // the most of full turn and pitch it adds
    float hard_strength = 1.0f;
    float full_turn_deg = 10.0f; // this far off it steers with all its strength
    float full_pitch_deg = 5.0f;
    float hold_range_share = 0.5f;      // Hard follows at this share of your first gun's reach
    float closing_per_s = 0.5f;         // closing speed it wants per u further than that
    float full_throttle_u_s = 10.0f;    // this far off the wanted speed moves the throttle at full
    float throttle_heading_deg = 90.0f; // only when the enemy heads within this of your way
    float floor_ft = 1000.0f;           // below this it never pushes the nose down
    float stall_margin = 1.2f;          // below the stall speed times this it won't slow or climb
    float takeover_s = 0.35f;           // Hard: a held key carrying you past lets go after this
    float resume_s = 1.0f;              // and after you let go, before it holds again
    float turn_lead_s = 0.3f;           // steering leads the aim point's movement by this long

    friend constexpr bool operator==(const AutoTargetParams&, const AutoTargetParams&) = default;
};

// Auto-targeting's hold on the enemy, one per player beside their lock.
struct AssistState {
    float turn_error_deg = 0.0f; // the aim point off the nose, last tick
    bool has_error = false;
    bool holding = false;
    int target = -1;     // the enemy it holds
    float away_s = 0.0f; // Hard: how long you've been steering away from the target
    float wait_s = 0.0f; // Hard: standing back after you took the plane, until this runs out
    bool taken = false;
    int last_turn = 0; // your stick last tick, to tell a fresh press from a held key
    int last_pitch = 0;
};

// Body `me`'s command for this tick with auto-targeting's steering added to what the player asks
// (`in`). It takes hold of `target` (the lock) when that is in gun reach and nearly lined up, and
// lets go when it gets too far off, below the floor, or past the area's edge. With Off, or while
// not holding, the command comes back unchanged.
[[nodiscard]] InputCommand assist(AssistState& state, const World& w, const Rules& rules,
                                  std::size_t me, int target, AutoTargeting mode, InputCommand in);

} // namespace wof
