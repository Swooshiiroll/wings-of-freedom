#pragma once

#include <cstdint>
#include <span>

#include "core/body.hpp"
#include "core/crash_model.hpp"
#include "core/planes.hpp"
#include "core/weapons.hpp"

namespace wof {

// What a crash in the game sounds like (#409 step 2; design/sound_blasts.md, Crashes): how heavy
// each plane is, what it's made of (the hits' construction table, core/hit_sound.hpp), and what a
// plane reaching the ground, or a Collision event, is as the crash model has it
// (core/crash_model.hpp). Pure: it reads the bodies and the events, and never changes them.

// A plane's real loaded weight, kg: only its crash's sound goes by it (the game's own `size` is 1
// for every single-engined fighter). Every plane has a row, and a test fails on one without
// (design/sound_blasts.md, The planes' weights).
struct PlaneWeight {
    PlaneId plane = PlaneId::P26A;
    std::int32_t kg = 3000;
};
[[nodiscard]] std::span<const PlaneWeight> plane_weights() noexcept;

// A plane as the crash model breaks it: its weight, its fuselage's stuff and its wings'.
[[nodiscard]] CrashPlane crash_plane(PlaneId plane) noexcept;

// The crash of a plane that a tick brought down onto the ground (hit_the_ground(before, after),
// core/wreck_site.hpp), by the look its crash site takes: the same split (look.wreck_steep_deg and
// wreck_shallow_deg).
[[nodiscard]] CrashKind ground_crash(const Body& before, const Body& after, float steep_deg,
                                     float shallow_deg) noexcept;

// How near two planes collide (core/world.cpp; DamageParams::collision_radius_u, times both planes'
// sizes, and collision_height_u).
struct CollisionReach {
    float radius_u = 7.0f;
    float height_u = 6.0f;
};
// The planes may have flown on this long since the event (a joined game shows its events a tick or
// two from the planes), and no more: after a hitch old events meet planes far from where they were.
inline constexpr int kCollisionSlackTicks = 6;
// Where your own plane has been lately, in a joined game: it flies ahead of the host's news, by the
// news' way here and back and the ticks the events are shown behind it, so an event of yours finds
// it well past the place. Which tick it was there isn't known, only that it was.
struct PathSpot {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};
struct OwnPath {
    int body = -1; // yours
    std::span<const PathSpot> spots;
};
// Your plane was within reach of the place to this many ticks' flight, on that path (its spots are
// a tick apart, and a small correction can move them).
inline constexpr int kPathSlackTicks = 2;
// The two planes of a Collision event, as body numbers (-1: not there any more, or not known). With
// both broken the event names only one. Its place is halfway between them, so the other is the one
// nearest to as far past it as the first is short of it, with both still within half a collision's
// reach of the place, and what each can have flown since. With none, nobody else is taken for it.
// Your own plane, with a `path` (a joined game's), counts by where it has been instead, and only if
// it's broken: both were, and your game has the host's news of that before it shows the event.
struct Colliders {
    int one = -1;
    int other = -1;
};
[[nodiscard]] Colliders colliders_of(const Event& e, std::span<const Body> bodies,
                                     const CollisionReach& reach = {},
                                     const OwnPath& path = {}) noexcept;
// And what it sounds like (with one of them gone, two of the other).
[[nodiscard]] CrashKind collision_crash(const Colliders& c, std::span<const Body> bodies) noexcept;

} // namespace wof
