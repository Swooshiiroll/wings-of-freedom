#include "core/height_aid.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/body.hpp"
#include "core/mp_screens.hpp"
#include "core/radar.hpp"
#include "core/targeting.hpp"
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

std::vector<int> height_aid_sides(const World& w, const Rules& rules, std::size_t you) {
    std::vector<int> side = arrow_sides(w, you);
    if (you >= w.bodies.size()) {
        std::fill(side.begin(), side.end(), kNoArrow);
        return side;
    }
    const Body& self = w.bodies[you];
    for (std::size_t i = 0; i < side.size(); ++i) {
        if (side[i] == kNoArrow) {
            continue;
        }
        const Body& b = w.bodies[i];
        // A teammate only while their seat is flying (not joining, at base or down), as their
        // name tag and radar blip.
        const bool grounded = i < w.seats.size() && w.seats[i].state != SeatState::Flying;
        if (grounded || !in_the_fight(b) || !lead_on(rules, self, b).reach) {
            side[i] = kNoArrow;
        }
    }
    return side;
}

bool drone_in_reach(const Rules& rules, const Body& self, const Target& t) noexcept {
    if (t.kind != TargetKind::Drone) {
        return false;
    }
    const float h = t.heading_deg * std::numbers::pi_v<float> / 180.0f;
    const float speed = rules.targets.drone_speed_u_s;
    return lead_of(rules, self, t.x, t.y, t.z, std::sin(h) * speed, std::cos(h) * speed, 0.0f)
        .reach;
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
