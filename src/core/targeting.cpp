#include "core/targeting.hpp"

#include "core/hitbox.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>
#include <vector>

#include "core/world.hpp"

namespace wof {
namespace {

constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;
constexpr float kToDeg = 180.0f / std::numbers::pi_v<float>;

[[nodiscard]] float wrap180(float deg) noexcept {
    float w = std::fmod(deg + 180.0f, 360.0f);
    if (w < 0.0f) {
        w += 360.0f;
    }
    return w - 180.0f;
}

// An enemy plane that can be locked: an AI pilot's, flying and not going down.
[[nodiscard]] bool lockable(const World& w, std::size_t me, int body) noexcept {
    if (body < 0 || static_cast<std::size_t>(body) >= w.bodies.size() ||
        static_cast<std::size_t>(body) == me) {
        return false;
    }
    const Body& b = w.bodies[static_cast<std::size_t>(body)];
    return b.outcome == Outcome::Flying && !b.damage.going_down &&
           std::any_of(w.pilots.begin(), w.pilots.end(),
                       [body](const Pilot& p) { return p.body == body; });
}

[[nodiscard]] float off_nose(const Body& me, const Body& other) noexcept {
    return std::abs(wrap180(std::atan2(other.x - me.x, other.y - me.y) * kToDeg - me.heading_deg));
}

} // namespace

void update_lock(TargetLock& lock, const World& w, std::size_t me, bool next) {
    if (me >= w.bodies.size()) {
        lock.body = -1;
        return;
    }
    const bool held = lockable(w, me, lock.body);
    if (held && !next) {
        return;
    }
    // The enemies, from the nose outwards (nearer first when equally far off it).
    std::vector<std::pair<std::pair<float, float>, int>> order;
    const Body& self = w.bodies[me];
    for (const Pilot& p : w.pilots) {
        if (!lockable(w, me, p.body)) {
            continue;
        }
        const Body& o = w.bodies[static_cast<std::size_t>(p.body)];
        order.push_back({{off_nose(self, o), std::hypot(o.x - self.x, o.y - self.y)}, p.body});
    }
    if (order.empty()) {
        lock.body = -1;
        return;
    }
    std::sort(order.begin(), order.end());
    std::size_t take = 0;
    if (held) {
        for (std::size_t i = 0; i < order.size(); ++i) {
            if (order[i].second == lock.body) {
                take = (i + 1) % order.size();
            }
        }
    }
    lock.body = order[take].second;
}

AimSolution aim_at(const World& w, const Rules& rules, std::size_t me, int target) {
    AimSolution s;
    if (me >= w.bodies.size() || !lockable(w, me, target)) {
        return s;
    }
    const Body& self = w.bodies[me];
    const Body& them = w.bodies[static_cast<std::size_t>(target)];
    const PlaneRules& mine = plane_of(rules, self);
    s.locked = true;
    s.range_u = std::hypot(them.x - self.x, them.y - self.y);

    // Your first gun's rounds: how fast, and how long they last.
    const auto calibre =
        static_cast<std::size_t>(mine.gun_count > 0 ? mine.guns[0].calibre : Calibre::Rifle);
    const CalibreParams& gun = rules.weapon.calibres[calibre];
    const float speed = std::max(1.0f, gun.speed_u_s + self.speed_u_s);

    // Where the enemy will be when a round gets there (the sum the enemy pilots use), refined once.
    const float h = them.heading_deg * kToRad;
    const float pitch = them.pitch_deg * kToRad;
    const float level = them.speed_u_s * std::cos(pitch);
    const float vx = std::sin(h) * level;
    const float vy = std::cos(h) * level;
    const float vz = them.speed_u_s * std::sin(pitch) * plane_of(rules, them).flight.height_share;
    float lx = them.x;
    float ly = them.y;
    float lz = them.z;
    float flight_s = 0.0f;
    for (int i = 0; i < 3; ++i) {
        const float across = std::hypot(lx - self.x, ly - self.y);
        const float path = std::hypot(across, lz - self.z);
        flight_s = std::max(0.0f, path - rules.weapon.muzzle_u) / speed;
        lx = them.x + vx * flight_s;
        ly = them.y + vy * flight_s;
        lz = them.z + vz * flight_s;
    }
    s.lead = flight_s <= gun.life_s;
    const float ax = s.lead ? lx : them.x;
    const float ay = s.lead ? ly : them.y;
    const float az = s.lead ? lz : them.z;
    const float across = std::max(1.0f, std::hypot(ax - self.x, ay - self.y));
    s.turn_deg = wrap180(std::atan2(ax - self.x, ay - self.y) * kToDeg - self.heading_deg);
    s.pitch_deg = std::atan2(az - self.z, across) * kToDeg - self.pitch_deg;
    if (!s.lead || std::abs(s.turn_deg) >= 90.0f) {
        return s;
    }

    // Would a round fired now hit? It runs along the nose: how far it passes beside the spot, and
    // above or below it, against the gunnery height rule.
    Body there_it_is = them;
    there_it_is.x = ax;
    there_it_is.y = ay;
    const float reach = across + 60.0f; // past the far wingtip
    const float nose = self.heading_deg * kToRad;
    if (!plane_hit(there_it_is, rules.weapon, self.x, self.y, self.x + std::sin(nose) * reach,
                   self.y + std::cos(nose) * reach)) {
        return s;
    }
    if (rules.height_rule == HeightRule::AutoAim) {
        s.on_target = std::abs(s.turn_deg) <= rules.weapon.autoaim_cone_deg &&
                      std::abs(them.z - self.z) <= rules.weapon.autoaim_height_u;
        return s;
    }
    const float band = rules.height_rule == HeightRule::Strict ? rules.weapon.band_strict_u
                                                               : rules.weapon.band_forgiving_u;
    const float there = self.z + std::tan(self.pitch_deg * kToRad) * across;
    s.on_target = std::abs(there - az) <= band;
    return s;
}

} // namespace wof
