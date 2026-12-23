#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "core/body.hpp"
#include "core/flak.hpp"
#include "core/hit_model.hpp"
#include "core/planes.hpp"
#include "core/weapons.hpp"

namespace wof {

struct World; // core/world.hpp
struct Rules;

// What a hit on a plane sounds like (#408 build plan D; design/sound_guns.md, Construction by part,
// Armour, and The events F4): what each plane's parts are made of, and what an event's hit is: the
// round's calibre, the surface it struck and whether armour lay behind it. Pure: it reads the
// world, the fits and the events, and never changes them.

// A plane's construction: one surface a part, its main covering by area (decided 13). Its engines
// are always HitSurface::Engine.
struct Construction {
    PlaneId plane = PlaneId::P26A;
    HitSurface wings = HitSurface::Metal;
    HitSurface fuselage = HitSurface::Metal;
    HitSurface tail = HitSurface::Metal;
    // The pilot's part of the fuselage and the nose gunner's, and the dorsal and ventral gunners':
    // the fuselage's own but on the Heyford (metal forward, fabric aft).
    HitSurface forward = HitSurface::Metal;
    HitSurface aft = HitSurface::Metal;
    // Each this-many-th hit on its wings is fabric (0: none): the F4U's outer wings aft of the
    // spar.
    int fabric_wing_every = 0;
};
// Every plane's row, by PlaneId (a test fails on a plane without one), and one's: nullptr for none.
// A new plane gets its row as it gets its engine's (core/engine_sound.hpp).
[[nodiscard]] std::span<const Construction> constructions() noexcept;
[[nodiscard]] const Construction* construction_of(PlaneId plane) noexcept;

// What a round strikes on `part` of a plane (metal for one with no row). `wing_hits`: how many its
// wings have taken before this one.
[[nodiscard]] HitSurface struck_surface(PlaneId plane, Part part, int wing_hits = 0) noexcept;

// The calibre a light flak gun's rounds are heard at, by its kind and whose it is
// (design/planes.md, Flak): the MG 34 and the Vickers .303 rifle, the .50 and the 13 mm heavy, the
// Flak 30 and the Type 98 20 mm, the M1 37 mm. The 2-pounder's 40 mm shell bursts, so it's heard as
// the 37 mm, not as the Vickers S's solid 40 mm shot. (A heavy gun's shells burst and hit nothing.)
[[nodiscard]] Calibre flak_calibre(Nation nation, FlakKind kind) noexcept;

// The gun a calibre's hits are heard landing from on the sound sheet and the board (its rate,
// core/gun_listen.hpp gun_sheet_rpm).
[[nodiscard]] GunType usual_gun(Calibre c) noexcept;

// The calibre of a hit by `by` (Event::by: a body, or -2 less a flak gun) from its gun slot `gun`,
// as the world and its fits are now. In a joined game that's the host's word, and the shooter may
// have gone or changed planes since: whatever isn't there is a rifle round.
[[nodiscard]] Calibre hit_calibre(const World& world, const Rules& rules, int by, int gun) noexcept;

// A gun's hit on a plane.
struct PlaneHit {
    int body = -1; // the plane struck
    int by = -1;   // Event::by
    Part part = Part::Fuselage;
    Calibre calibre = Calibre::Rifle;
    HitSurface surface = HitSurface::Metal; // its own skin
    // The game's armour covers the part (armour_share below 1: its damage was cut), so it's
    // heard as plate behind the skin (decided 14: field plates too).
    bool armour = false;

    friend constexpr bool operator==(const PlaneHit&, const PlaneHit&) = default;
};
// What `e` is: nothing unless a gun's round hit a plane there is (a test key's damage has no gun,
// and blasts, collisions and drones are other events). `wing_hits` as struck_surface's.
[[nodiscard]] std::optional<PlaneHit> plane_hit_of(const Event& e, const World& world,
                                                   const Rules& rules, int wing_hits = 0) noexcept;

} // namespace wof
