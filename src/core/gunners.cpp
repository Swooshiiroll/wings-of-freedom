#include "core/gunners.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/ai.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

constexpr float kToDeg = 180.0f / std::numbers::pi_v<float>;
constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;

[[nodiscard]] float wrap180(float deg) noexcept {
    float w = std::fmod(deg + 180.0f, 360.0f);
    if (w < 0.0f) {
        w += 360.0f;
    }
    return w - 180.0f;
}

// A plane of the gunner's own side between the gun and the target: it holds fire rather than hit
// it. (Not one its rounds would pass through, as a player's do their escort.)
[[nodiscard]] bool friend_in_way(const World& w, const Rules& rules, std::size_t self, float tx,
                                 float ty, float tz) noexcept {
    const Body& b = w.bodies[self];
    const float dx = tx - b.x;
    const float dy = ty - b.y;
    const float len2 = dx * dx + dy * dy;
    if (len2 <= 0.0f) {
        return false;
    }
    for (std::size_t i = 0; i < w.bodies.size(); ++i) {
        const Body& o = w.bodies[i];
        if (i == self || o.outcome != Outcome::Flying ||
            opposed(w, static_cast<int>(self), static_cast<int>(i)) ||
            spared(w, static_cast<int>(self), static_cast<int>(i))) {
            continue;
        }
        const float t = ((o.x - b.x) * dx + (o.y - b.y) * dy) / len2;
        if (t <= 0.0f || t >= 1.0f) {
            continue;
        }
        const float reach = rules.weapon.hit_radius_u * plane_type(o.type).size;
        if (std::hypot(b.x + dx * t - o.x, b.y + dy * t - o.y) <= reach &&
            std::abs(b.z + (tz - b.z) * t - o.z) <= rules.weapon.band_forgiving_u) {
            return true;
        }
    }
    return false;
}

// How a body moves: along its heading at v cos(pitch), and up or down at its climb rate (where the
// nose points, or a stall's sink) times the height share, as core/flight moves it.
struct Motion {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};
[[nodiscard]] Motion motion_of(const Body& b, const Rules& rules) noexcept {
    const float h = b.heading_deg * kToRad;
    const float pitch = b.pitch_deg * kToRad;
    const float across = b.speed_u_s * std::cos(pitch);
    const float climb = b.sinking ? b.climb_u_s : b.speed_u_s * std::sin(pitch);
    return {std::sin(h) * across, std::cos(h) * across,
            climb * plane_of(rules, b).flight.height_share};
}

// How long a round fired now takes to meet a target at (rx, ry, rz) from the gun moving at
// (vx, vy, vz), both relative to the gunner's plane. The round starts `muzzle` out and carries the
// plane's own motion, as the pilot's rounds do, so relative to the plane it flies straight out at
// `speed`: the soonest t with |r + v t| = muzzle + speed t. Negative if it can't catch the target.
[[nodiscard]] float intercept_s(float rx, float ry, float rz, float vx, float vy, float vz,
                                float muzzle, float speed) noexcept {
    const float a = vx * vx + vy * vy + vz * vz - speed * speed;
    const float b = 2.0f * (rx * vx + ry * vy + rz * vz - muzzle * speed);
    const float c = rx * rx + ry * ry + rz * rz - muzzle * muzzle;
    if (c <= 0.0f) {
        return 0.0f; // inside the muzzle's reach already
    }
    if (std::abs(a) < 1e-3f) {
        return b < 0.0f ? -c / b : -1.0f;
    }
    const float disc = b * b - 4.0f * a * c;
    if (disc < 0.0f) {
        return -1.0f;
    }
    const float root = std::sqrt(disc);
    const float t1 = (-b - root) / (2.0f * a);
    const float t2 = (-b + root) / (2.0f * a);
    const float soon = std::min(t1, t2);
    const float late = std::max(t1, t2);
    return soon >= 0.0f ? soon : late;
}

// One tick of body `body`'s gunners, kept in `crew`, aiming with `skill`.
void fire_crew(World& w, std::size_t body, std::array<GunnerState, kGunners>& crew,
               const Skill& skill, const Rules& rules) {
    const PlaneRules& plane = plane_of(rules, w.bodies[body]);
    const PlaneType& type = plane_type(w.bodies[body].type);
    const GunnerParams& p = rules.gunner;
    for (int g = 0; g < std::min(plane.gun_count, kGunSlots); ++g) {
        const GunSpec& spec = plane.guns[static_cast<std::size_t>(g)];
        if (spec.mount == Mount::Fixed) {
            continue;
        }
        Body& self = w.bodies[body];
        GunState& gun = self.loadout.guns[static_cast<std::size_t>(g)];
        const int slot = static_cast<int>(spec.mount) - static_cast<int>(Mount::Nose);
        GunnerState& s = crew[static_cast<std::size_t>(slot)];
        if (gunner_out(self, slot, plane.damage)) {
            continue;
        }
        gun.wait_s -= kTickSeconds;
        s.burst_s -= kTickSeconds;
        if (s.burst_s <= 0.0f) {
            s.firing = !s.firing;
            s.burst_s += std::max(kTickSeconds, s.firing ? p.burst_s : p.pause_s);
        }

        // The nearest plane of the other side in the arc.
        int target = -1;
        float nearest = 0.0f;
        for (std::size_t j = 0; j < w.bodies.size(); ++j) {
            const Body& o = w.bodies[j];
            if (j == body || o.outcome != Outcome::Flying ||
                !opposed(w, static_cast<int>(body), static_cast<int>(j)) ||
                neutral_bot(w, static_cast<int>(j))) { // (no target: #361 step 3C)
                continue;
            }
            const float dx = o.x - self.x;
            const float dy = o.y - self.y;
            const float dz = o.z - self.z;
            const float d = dx * dx + dy * dy + dz * dz;
            if (in_gunner_arc(slot, type, self.heading_deg, dx, dy, dz, p) &&
                (target < 0 || d < nearest)) {
                target = static_cast<int>(j);
                nearest = d;
            }
        }
        if (target < 0) {
            gun.wait_s = std::max(0.0f, gun.wait_s);
            s.look_s = 0.0f; // the next target is looked at afresh
            continue;
        }
        const Body& o = w.bodies[static_cast<std::size_t>(target)];

        // A look now and then; between looks the target is where it was heading.
        s.look_s -= kTickSeconds;
        s.seen_age_s += kTickSeconds;
        if (s.look_s <= 0.0f) {
            s.look_s = skill.reaction_s;
            s.seen_age_s = 0.0f;
            const Motion seen = motion_of(o, rules);
            s.seen_x = o.x;
            s.seen_y = o.y;
            s.seen_z = o.z;
            s.seen_vx = seen.x;
            s.seen_vy = seen.y;
            s.seen_vz = seen.z;
            s.off_deg = (w.rng.next_float() * 2.0f - 1.0f) * skill.aim_error_deg;
            s.off_pitch_deg = (w.rng.next_float() * 2.0f - 1.0f) * skill.aim_error_deg * 0.5f;
        }
        if (!s.firing || gun.wait_s > 0.0f || gun.rounds <= 0) {
            gun.wait_s = std::max(0.0f, gun.wait_s);
            continue;
        }

        // Where the target will be when a round gets there: from where it was seen, along its
        // seen motion, met by a round that carries this plane's motion. A plane earlier in the
        // world has already moved this tick, and the round only moves after everything has, so
        // it is a tick ahead of the round.
        const CalibreParams& cal = rules.weapon.calibres[static_cast<std::size_t>(spec.calibre)];
        const float speed = std::max(1.0f, cal.speed_u_s);
        const Motion mine = motion_of(self, rules);
        const float ahead_s =
            s.seen_age_s - (target < static_cast<int>(body) ? kTickSeconds : 0.0f);
        const float rx = s.seen_x + s.seen_vx * ahead_s - self.x;
        const float ry = s.seen_y + s.seen_vy * ahead_s - self.y;
        const float rz = s.seen_z + s.seen_vz * ahead_s - self.z;
        const float vx = s.seen_vx - mine.x;
        const float vy = s.seen_vy - mine.y;
        const float vz = s.seen_vz - mine.z;
        const float t =
            std::max(0.0f, intercept_s(rx, ry, rz, vx, vy, vz, rules.weapon.muzzle_u, speed));
        const float ax = rx + vx * t; // the aim, from this plane
        const float ay = ry + vy * t;
        const float az = rz + vz * t;
        if (friend_in_way(w, rules, body, self.x + ax, self.y + ay, self.z + az)) {
            gun.wait_s = 0.0f; // still ready, but it can't save shots up while it holds its fire
            continue;
        }
        const float across = std::max(1.0f, std::hypot(ax, ay));
        const float heading = (std::atan2(ax, ay) * kToDeg + s.off_deg) * kToRad;
        const float elevation = std::atan2(az, across) + s.off_pitch_deg * kToRad;
        const float dx = std::sin(heading) * std::cos(elevation);
        const float dy = std::cos(heading) * std::cos(elevation);
        const float dz = std::sin(elevation);
        Round r;
        r.x = self.x + dx * rules.weapon.muzzle_u;
        r.y = self.y + dy * rules.weapon.muzzle_u;
        r.z = self.z + dz * rules.weapon.muzzle_u;
        r.vx = mine.x + dx * speed;
        r.vy = mine.y + dy * speed;
        r.vz = mine.z + dz * speed;
        r.life_s = cal.life_s;
        r.owner = static_cast<int>(body); // a player's gunner's rounds are that player's
        r.tracer = cal.all_tracers ||
                   (rules.weapon.tracer_every > 0 && gun.fired % rules.weapon.tracer_every == 0);
        r.damage = cal.damage;
        r.born = static_cast<std::uint32_t>(w.tick);
        r.gunner = true;
        r.gun = static_cast<std::uint8_t>(g);
        w.rounds.push_back(r);
        --gun.rounds;
        ++gun.fired;
        gun.wait_s += 60.0f / std::max(1.0f, spec.rpm);
    }
}

} // namespace

bool in_gunner_arc(int gunner, float heading_deg, float dx, float dy, float dz,
                   const GunnerParams& p) noexcept {
    if (dx * dx + dy * dy + dz * dz > p.range_u * p.range_u) {
        return false;
    }
    const float off = std::abs(wrap180(std::atan2(dx, dy) * kToDeg - heading_deg));
    const float off_tail = 180.0f - off;
    switch (gunner) {
    case 0:
        return off <= p.nose_arc_deg;
    case 1:
        return off_tail <= p.dorsal_arc_deg && dz >= -p.level_u;
    case 2:
        return off_tail <= p.ventral_arc_deg && dz <= p.level_u;
    default:
        return false;
    }
}

bool in_gunner_arc(int gunner, const PlaneType& t, float heading_deg, float dx, float dy, float dz,
                   const GunnerParams& p) noexcept {
    if (t.gunner_arc_deg <= 0.0f || (gunner != 1 && gunner != 2)) {
        return in_gunner_arc(gunner, heading_deg, dx, dy, dz, p);
    }
    if (dx * dx + dy * dy + dz * dz > p.range_u * p.range_u) {
        return false;
    }
    const float off_tail = 180.0f - std::abs(wrap180(std::atan2(dx, dy) * kToDeg - heading_deg));
    if (off_tail > t.gunner_arc_deg) {
        return false;
    }
    // Up and down from level, as the bombers' gunners judge level.
    const float elevation = std::atan2(dz, std::hypot(dx, dy)) * kToDeg;
    const bool under_top = dz <= p.level_u || elevation <= t.gunner_up_deg;
    const bool over_bottom = dz >= -p.level_u || elevation >= -t.gunner_down_deg;
    return under_top && over_bottom;
}

Crew& crew_of(World& w, std::size_t body) {
    for (Crew& c : w.crews) {
        if (c.body == static_cast<int>(body)) {
            return c;
        }
    }
    w.crews.push_back(Crew{static_cast<int>(body), {}});
    return w.crews.back();
}

void fire_gunners(World& w, std::size_t body, const Rules& rules) {
    for (Pilot& pilot : w.pilots) {
        if (pilot.body == static_cast<int>(body)) {
            if (!pilot.hold_fire) {
                fire_crew(w, body, pilot.gunners, pilot.skill, rules);
            }
            return;
        }
    }
    // A player's plane: its own crew, at the gunners' fixed skill.
    fire_crew(w, body, crew_of(w, body).gunners, gunner_skill(rules.ai), rules);
}

} // namespace wof
