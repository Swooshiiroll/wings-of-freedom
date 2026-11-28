#pragma once

#include <cstddef>

namespace wof {

struct World;
struct Rules;

// The targeting gauge (design/dashboard.md): which enemy it has locked, and how to line up on it.
// It only reads the world; it never steers your plane. Each player has their own lock.

struct TargetLock {
    int body = -1; // the enemy plane locked, or -1
};

// Keeps the lock on a flying enemy plane: while it can't, it takes the one nearest the nose of
// body `me`. `next` moves to the next one outwards from the nose, going round.
void update_lock(TargetLock& lock, const World& w, std::size_t me, bool next);

struct AimSolution {
    bool locked = false;
    float turn_deg = 0.0f;  // turn this much right (positive) or left to line up
    float pitch_deg = 0.0f; // raise (positive) or lower the nose this much
    float range_u = 0.0f;   // to the enemy, across the ground
    bool lead = false;      // in gun reach: lined up means on where it will be
    bool on_target = false; // firing now would hit
};

// How body `me` lines up on body `target` (-1 or gone: nothing locked). Out of gun reach it points
// at the plane; in reach, at where the plane will be when a round gets there.
[[nodiscard]] AimSolution aim_at(const World& w, const Rules& rules, std::size_t me, int target);

} // namespace wof
