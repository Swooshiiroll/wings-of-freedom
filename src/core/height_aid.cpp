#include "core/height_aid.hpp"

#include <algorithm>
#include <cmath>

#include "core/body.hpp"
#include "core/mp_screens.hpp"
#include "core/radar.hpp"
#include "core/targets.hpp"
#include "core/weapons.hpp"
#include "core/world.hpp"

namespace wof {

float height_aid_margin_u(const WeaponParams& w, HeightRule rule) noexcept {
    switch (rule) {
    case HeightRule::Strict:
        return w.band_strict_u;
    case HeightRule::AutoAim:
        return w.autoaim_height_u;
    case HeightRule::Forgiving:
        break;
    }
    return w.band_forgiving_u;
}

ChevronPlace chevron_place(float your_z, float its_z, float margin_u, float full_u) noexcept {
    const float gap = your_z - its_z;
    if (std::abs(gap) <= margin_u) {
        return {0.0f, true};
    }
    return {std::clamp(gap / std::max(1.0f, full_u), -1.0f, 1.0f), false};
}

std::vector<int> height_aid_sides(const World& w, std::size_t you) {
    std::vector<int> side = arrow_sides(w, you);
    if (you >= w.bodies.size()) {
        std::fill(side.begin(), side.end(), kNoArrow);
        return side;
    }
    for (std::size_t i = 0; i < side.size(); ++i) {
        if (side[i] == kNoArrow) {
            continue;
        }
        // A teammate only while their seat is flying (not joining, at base or down), as their
        // name tag and radar blip. Near or far: no reach check (owner, 2026-12-20, #418).
        const bool grounded = i < w.seats.size() && w.seats[i].state != SeatState::Flying;
        if (grounded || !in_the_fight(w.bodies[i])) {
            side[i] = kNoArrow;
        }
    }
    return side;
}

bool drone_aided(const Target& t) noexcept {
    return t.kind == TargetKind::Drone;
}

Colour height_aid_colour(int side, bool level) noexcept {
    if (side == kEscortArrows) {
        return kEscortArrow;
    }
    if (side >= kPlayerArrows) {
        return player_colour(side - kPlayerArrows);
    }
    return level ? kTargetingLevel : kTargetingWhite;
}

} // namespace wof
