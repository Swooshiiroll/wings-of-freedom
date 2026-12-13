#include "core/radar.hpp"

#include <algorithm>
#include <cmath>

#include "core/map.hpp"
#include "core/world.hpp"

namespace wof {

float u_per_mile(const PlaneScale& s) noexcept {
    // The scale is u/s per mph, and a mph is 5280 ft an hour: so a mile is this many u.
    return 3600.0f * std::max(0.001f, s.u_per_mph);
}

RadarPicture radar_picture(const World& w, std::size_t me, int locked, float miles,
                           const PlaneScale& scale) {
    RadarPicture picture;
    picture.miles = miles;
    if (me >= w.bodies.size()) {
        return picture;
    }
    const Body& you = w.bodies[me];
    const float half = std::max(1.0f, miles * u_per_mile(scale));
    picture.west = (0.0f - you.x) / half;
    picture.east = (static_cast<float>(kMapWidthU) - you.x) / half;
    picture.south = (0.0f - you.y) / half;
    picture.north = (static_cast<float>(kMapDepthU) - you.y) / half;

    const auto add = [&](float x, float y, float z, BlipKind kind, bool is_locked) {
        Blip b;
        b.x = (x - you.x) / half;
        b.y = (y - you.y) / half;
        if (std::abs(b.x) > 1.0f || std::abs(b.y) > 1.0f) {
            return; // off the scope
        }
        b.kind = kind;
        b.height = static_cast<std::int8_t>(z - you.z > kRadarLevelU   ? 1
                                            : you.z - z > kRadarLevelU ? -1
                                                                       : 0);
        b.locked = is_locked;
        picture.blips.push_back(b);
    };
    for (const Target& t : w.targets) {
        if (t.kind == TargetKind::Drone) {
            add(t.x, t.y, t.z, BlipKind::Fighter, false);
        }
    }
    for (const Pilot& p : w.pilots) {
        const auto i = static_cast<std::size_t>(p.body);
        if (p.body < 0 || i == me || i >= w.bodies.size() || !in_the_fight(w.bodies[i]) ||
            (p.friendly && p.leaving)) {
            continue; // going down, or your escort heading home
        }
        const Body& b = w.bodies[i];
        const BlipKind kind = p.friendly                                ? BlipKind::Escort
                              : plane_type(b.type).role == Role::Bomber ? BlipKind::Bomber
                                                                        : BlipKind::Fighter;
        add(b.x, b.y, b.z, kind, !p.friendly && p.body == locked);
    }
    // Multiplayer: your teammates (design/multiplayer.md).
    for (std::size_t s = 0; s < w.seats.size(); ++s) {
        if (s == me || w.seats[s].state != SeatState::Flying || !in_the_fight(w.bodies[s])) {
            continue;
        }
        const Body& b = w.bodies[s];
        add(b.x, b.y, b.z, BlipKind::Teammate, false);
    }
    return picture;
}

} // namespace wof

namespace wof {

std::vector<int> arrow_sides(const World& w, std::size_t you) {
    std::vector<int> side(w.bodies.size(), kEnemyArrows);
    for (const Pilot& p : w.pilots) {
        if (p.friendly && static_cast<std::size_t>(p.body) < side.size()) {
            side[static_cast<std::size_t>(p.body)] = p.leaving ? kNoArrow : kEscortArrows;
        }
    }
    for (std::size_t s = 0; s < w.seats.size() && s < side.size(); ++s) {
        side[s] =
            w.seats[s].state == SeatState::Empty ? kNoArrow : kPlayerArrows + static_cast<int>(s);
    }
    if (you < side.size()) {
        side[you] = kNoArrow;
    }
    return side;
}

} // namespace wof
