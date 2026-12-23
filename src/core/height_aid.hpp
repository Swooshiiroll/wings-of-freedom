#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/colour.hpp"

namespace wof {

struct World;
struct Target;
struct WeaponParams;
enum class HeightRule : std::uint8_t; // core/weapons.hpp

// The height chevrons (#394, design/dashboard.md, The targeting gauge): part of the targeting aid.
// A pair of chevrons on every plane in view, near or far (owner, 2026-12-20, #418; they were on
// those in your guns' reach), one on each side, slides up and down its sides to mark where you
// are against it: it's above you, they sit low; below you, high; level, the middle. Inside your
// gun margin they become flat bars there, red for a target at any range.

// The gun margin they turn level inside, of the rule your rounds are judged by (core/weapons.hpp
// your_height_rule): Loose band_forgiving_u, Tight band_strict_u, Auto autoaim_height_u.
[[nodiscard]] float height_aid_margin_u(const WeaponParams& w, HeightRule rule) noexcept;

// Where the chevrons sit on a plane's sides.
struct ChevronPlace {
    float share = 0.0f; // -1..1: up its sides (+1 the top: you're `full_u` or more above it)
    bool level = false; // within the margin: the flat bars at the middle (share 0)
};
// For you at `your_z` against a plane at `its_z`: straight-line travel with the gap, stopping at
// the ends at `full_u` apart (look.height_aid_full_u).
[[nodiscard]] ChevronPlace chevron_place(float your_z, float its_z, float margin_u,
                                         float full_u) noexcept;

// Whose chevrons each plane gets, by body, in arrow_sides' codes (core/radar.hpp: kEnemyArrows,
// kEscortArrows, kPlayerArrows + seat), or kNoArrow: none for you, a seat not flying, an escort
// heading home or a plane out of the fight. Range doesn't matter (#418).
[[nodiscard]] std::vector<int> height_aid_sides(const World& w, std::size_t you);

// Whether a practice target gets an enemy's chevrons: every drone, near or far (#418); never a
// ground target.
[[nodiscard]] bool drone_aided(const Target& t) noexcept;

// The targeting aid's colours: its bracket's white, and amber while auto-targeting holds; a
// target's chevrons are white, and its level bars red, which stands out from the land (owner,
// 2026-12-20, #415; they were the bracket's amber), from the players' colours and the escort's
// green.
inline constexpr Colour kTargetingWhite = rgb(255, 255, 255, 220);
inline constexpr Colour kTargetingGold = rgb(240, 188, 60);
inline constexpr Colour kTargetingLevel = rgb(255, 48, 48);

// The chevrons' colour for a side: an enemy's white, red when level; an escort's green and a
// teammate's own colour (core/mp_screens.hpp), level or not.
[[nodiscard]] Colour height_aid_colour(int side, bool level) noexcept;

} // namespace wof
