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

// The two planes of a Collision event, as body numbers (-1: not there any more). With both broken
// the event names only one: the other is the one nearest to where it must have been, as far past
// the event's place as the first is short of it.
struct Colliders {
    int one = -1;
    int other = -1;
};
[[nodiscard]] Colliders colliders_of(const Event& e, std::span<const Body> bodies) noexcept;
// And what it sounds like (with one of them gone, two of the other).
[[nodiscard]] CrashKind collision_crash(const Colliders& c, std::span<const Body> bodies) noexcept;

} // namespace wof
