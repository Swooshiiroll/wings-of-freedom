#pragma once

#include <cstdint>

#include "core/flak.hpp"
#include "core/gun_listen.hpp"
#include "core/planes.hpp"

namespace wof {

// What the enemy's guns on the ground (core/flak.hpp) are, as sounds (#409 step 3;
// design/sound_blasts.md, Flak). Only read, never changed.

// Whether a gun has fired in the last `ticks` ticks (FlakGun::since_fired_s: 0 on the tick it
// fires; a joined game has it from the flashes in the host's snapshots, core/net_play.cpp).
[[nodiscard]] bool flak_fired(const FlakGun& g, std::uint32_t ticks) noexcept;
// Whose gun `gun` is (a FlakBurst event's `who`): the field's, if it isn't there.
[[nodiscard]] Nation flak_nation(const FlakField& f, int gun) noexcept;

// A light gun as a gun voice plays it: one gun, at its real rate (flak_stats), as the plane's gun
// nearest it in energy, weight and action (assets/sound/guns/). Two are the same gun: the .50
// Browning and the Vickers .303. The others have no spec of their own: the MG 34 plays the MG 17's
// (the same round, 12.6 kg against 12.1); the 2 cm Flak 30 the Hispano II's (50 kJ against 49); the
// 37 mm M1 the BK 3,7's (217 against 191); the 2-pounder the Vickers S's (its 40 mm, 221 against
// 156); the 13 mm Type 93 the Type 3's (the same round); and the 20 mm Type 98 the Ho-3's (47 kJ
// against 47, both gas). A heavy gun is no gun voice's (core/flak_model.hpp).
[[nodiscard]] GunFit flak_gun_fit(Nation n, FlakKind kind) noexcept;

} // namespace wof
