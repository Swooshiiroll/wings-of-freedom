#include "core/targeting.hpp"

#include "core/hitbox.hpp"
#include "core/units.hpp"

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
    return in_the_fight(b) && std::any_of(w.pilots.begin(), w.pilots.end(), [body](const Pilot& p) {
               return p.body == body && !p.friendly;
           });
}

[[nodiscard]] float off_nose(const Body& me, const Body& other) noexcept {
    return std::abs(wrap180(std::atan2(other.x - me.x, other.y - me.y) * kToDeg - me.heading_deg));
}

} // namespace

void update_lock(TargetLock& lock, const World& w, std::size_t me, bool next, bool sighted) {
    if (me >= w.bodies.size()) {
        lock.body = -1;
        return;
    }
    const bool held = lockable(w, me, lock.body);
    if (held && !next && !sighted) {
        return;
    }
    // By distance (#396): the closest first, with none locked or the one you had down or gone,
    // and a tap steps to the next one further out (nearer the nose first when equally far).
    // Held, the one nearest the nose (nearer first when equally far off it).
    std::vector<std::pair<std::pair<float, float>, int>> order;
    const Body& self = w.bodies[me];
    for (const Pilot& p : w.pilots) {
        if (!lockable(w, me, p.body)) {
            continue;
        }
        const Body& o = w.bodies[static_cast<std::size_t>(p.body)];
        const float off = off_nose(self, o);
        const float away = std::hypot(o.x - self.x, o.y - self.y);
        order.push_back({{sighted ? off : away, sighted ? away : off}, p.body});
    }
    if (order.empty()) {
        lock.body = -1;
        return;
    }
    std::sort(order.begin(), order.end());
    std::size_t take = 0;
    if (held && !sighted) {
        for (std::size_t i = 0; i < order.size(); ++i) {
            if (order[i].second == lock.body) {
                take = (i + 1) % order.size();
            }
        }
    }
    lock.body = order[take].second;
}

Lead lead_of(const Rules& rules, const Body& self, float x, float y, float z, float vx, float vy,
             float vz) noexcept {
    const PlaneRules& mine = plane_of(rules, self);
    // Your first gun's rounds: how fast, and how long they last.
    const auto calibre =
        static_cast<std::size_t>(mine.gun_count > 0 ? mine.guns[0].calibre : Calibre::Rifle);
    const CalibreParams& gun = rules.weapon.calibres[calibre];
    const float speed = std::max(1.0f, gun.speed_u_s + self.speed_u_s);

    // Where the enemy will be when a round gets there, refined three times.
    Lead l{x, y, z, 0.0f, false};
    for (int i = 0; i < 3; ++i) {
        const float across = std::hypot(l.x - self.x, l.y - self.y);
        const float path = std::hypot(across, l.z - self.z);
        l.flight_s = std::max(0.0f, path - rules.weapon.muzzle_u) / speed;
        l.x = x + vx * l.flight_s;
        l.y = y + vy * l.flight_s;
        l.z = z + vz * l.flight_s;
    }
    l.reach = l.flight_s <= gun.life_s;
    return l;
}

Lead lead_on(const Rules& rules, const Body& self, const Body& them) noexcept {
    const float h = them.heading_deg * kToRad;
    const float pitch = them.pitch_deg * kToRad;
    const float level = them.speed_u_s * std::cos(pitch);
    const float vx = std::sin(h) * level;
    const float vy = std::cos(h) * level;
    const float vz = them.speed_u_s * std::sin(pitch) * plane_of(rules, them).flight.height_share;
    return lead_of(rules, self, them.x, them.y, them.z, vx, vy, vz);
}

AimSolution aim_at(const World& w, const Rules& rules, std::size_t me, int target) {
    return aim_at(w, rules, me, target, rules.height_rule);
}

AimSolution aim_at(const World& w, const Rules& rules, std::size_t me, int target,
                   HeightRule rule) {
    if (me >= w.bodies.size() || !lockable(w, me, target)) {
        return {};
    }
    return aim_on(rules, w.bodies[me], w.bodies[static_cast<std::size_t>(target)], rule);
}

AimSolution aim_on(const Rules& rules, const Body& self, const Body& them, HeightRule rule) {
    AimSolution s;
    s.locked = true;
    s.range_u = std::hypot(them.x - self.x, them.y - self.y);

    // Where the enemy will be when a round gets there (lead_on).
    const Lead l = lead_on(rules, self, them);
    s.lead = l.reach;
    const float ax = s.lead ? l.x : them.x;
    const float ay = s.lead ? l.y : them.y;
    const float az = s.lead ? l.z : them.z;
    s.aim_z = az;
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
    if (rule == HeightRule::AutoAim) {
        s.on_target = std::abs(s.turn_deg) <= rules.weapon.autoaim_cone_deg &&
                      std::abs(them.z - self.z) <= rules.weapon.autoaim_height_u;
        return s;
    }
    const float band =
        rule == HeightRule::Strict ? rules.weapon.band_strict_u : rules.weapon.band_forgiving_u;
    const float there = self.z + std::tan(self.pitch_deg * kToRad) * across;
    s.on_target = std::abs(there - az) <= band;
    return s;
}

namespace {

// An axis with `add` (-1..1) on top of what's already asked.
[[nodiscard]] std::int8_t added(std::int8_t asked, float add) noexcept {
    const int sum = asked + static_cast<int>(std::lround(add * static_cast<float>(kAxisFull)));
    return static_cast<std::int8_t>(std::clamp(sum, -kAxisFull, kAxisFull));
}

// Hard's throttle, -1..1: toward the enemy's speed along your way, faster the further it is past
// the range to hold and slower the closer.
[[nodiscard]] float follow_throttle(const Rules& rules, const Body& self, const Body& them,
                                    float range_u) noexcept {
    const AutoTargetParams& p = rules.autotarget;
    const float apart = wrap180(them.heading_deg - self.heading_deg);
    if (std::abs(apart) > p.throttle_heading_deg) {
        return 0.0f; // coming the other way: there's no range to hold
    }
    const PlaneRules& mine = plane_of(rules, self);
    const auto calibre =
        static_cast<std::size_t>(mine.gun_count > 0 ? mine.guns[0].calibre : Calibre::Rifle);
    const CalibreParams& gun = rules.weapon.calibres[calibre];
    const float hold_u = (gun.speed_u_s + self.speed_u_s) * gun.life_s * p.hold_range_share;
    const float theirs =
        them.speed_u_s * std::cos(them.pitch_deg * kToRad) * std::cos(apart * kToRad);
    const float slowest = mine.flight.stall_u_s * p.stall_margin;
    const float wanted = std::max(slowest, theirs + (range_u - hold_u) * p.closing_per_s);
    return std::clamp((wanted - self.speed_u_s) / std::max(0.1f, p.full_throttle_u_s), -1.0f, 1.0f);
}

} // namespace

InputCommand assist(AssistState& state, const World& w, const Rules& rules, std::size_t me,
                    int target, AutoTargeting mode, InputCommand in) {
    const AutoTargetParams& p = rules.autotarget;
    if (target != state.target) {
        state.holding = false; // another enemy has to be lined up afresh
        state.target = target;
    }
    const auto sign = [](std::int8_t key) { return key > 0 ? 1 : key < 0 ? -1 : 0; };
    const bool new_turn = sign(in.turn) != 0 && sign(in.turn) != state.last_turn;
    const bool new_pitch = sign(in.pitch) != 0 && sign(in.pitch) != state.last_pitch;
    state.last_turn = sign(in.turn);
    state.last_pitch = sign(in.pitch);
    if (mode == AutoTargeting::Off || me >= w.bodies.size()) {
        state.holding = false;
        state.taken = false;
        state.away_s = 0.0f;
        return in;
    }
    // You've taken the plane back from Hard: it stands off while you steer, and a moment after.
    const bool steering = in.turn != 0 || in.pitch != 0;
    if (mode == AutoTargeting::Hard && state.taken) {
        state.wait_s = steering ? p.resume_s : state.wait_s - kTickSeconds;
        if (steering || state.wait_s > 0.0f) {
            state.holding = false;
            return in;
        }
        state.taken = false;
    }
    const Body& self = w.bodies[me];
    const AimSolution aim = aim_at(w, rules, me, target);
    const float floor_u = p.floor_ft / kFeetPerU;
    const bool can = self.outcome == Outcome::Flying && !self.damage.going_down &&
                     self.edge_countdown_s < 0.0f && aim.locked && aim.lead && aim.aim_z >= floor_u;
    const bool hard = mode == AutoTargeting::Hard;
    const float release = hard ? p.hard_release_deg : p.slight_release_deg;
    const float turn_limit = state.holding ? release : p.engage_turn_deg;
    const float pitch_limit = state.holding ? release : p.engage_pitch_deg;
    const bool held_before = state.holding;
    state.holding =
        can && std::abs(aim.turn_deg) <= turn_limit && std::abs(aim.pitch_deg) <= pitch_limit;
    if (!state.holding) {
        state.has_error = false;
        return in;
    }

    // Hard takes hold while you steer onto the target. A key pressed away from it takes the plane
    // back at once; one you were already holding that carries you past does after takeover_s
    // (design/dashboard.md). Slight only ever adds to what you do.
    if (hard) {
        const auto away = [](std::int8_t key, float need_deg) {
            return key != 0 && static_cast<float>(key > 0 ? 1 : -1) * need_deg < 1.0f;
        };
        const bool pushing =
            held_before && (away(in.turn, aim.turn_deg) || away(in.pitch, aim.pitch_deg));
        const bool pressed = held_before && ((new_turn && away(in.turn, aim.turn_deg)) ||
                                             (new_pitch && away(in.pitch, aim.pitch_deg)));
        state.away_s = pushing ? state.away_s + kTickSeconds : 0.0f;
        if (pressed || (pushing && state.away_s >= p.takeover_s)) {
            state.away_s = 0.0f;
            state.taken = true;
            state.wait_s = p.resume_s;
            state.holding = false;
            return in;
        }
    }

    const float strength = hard ? p.hard_strength : p.slight_strength;
    // It leads how fast the aim point is moving off its nose, as the plane takes a moment to
    // roll: that both gets it turning early and eases it off before it overshoots.
    const float moving = held_before && state.has_error
                             ? wrap180(aim.turn_deg - state.turn_error_deg) / kTickSeconds
                             : 0.0f;
    state.turn_error_deg = aim.turn_deg;
    state.has_error = true;
    const float turn = std::clamp(
        (aim.turn_deg + p.turn_lead_s * moving) / std::max(0.1f, p.full_turn_deg), -1.0f, 1.0f);
    float pitch = std::clamp(aim.pitch_deg / std::max(0.1f, p.full_pitch_deg), -1.0f, 1.0f);
    // Your throttle keys take the throttle back; the aim stays held.
    float throttle =
        hard && in.throttle == 0
            ? follow_throttle(rules, self, w.bodies[static_cast<std::size_t>(target)], aim.range_u)
            : 0.0f;
    // The margin over the level stall speed covers the turns it flies.
    const FlightParams& flight = plane_of(rules, self).flight;
    const bool slow = self.stalled || self.speed_u_s < flight.stall_u_s * p.stall_margin;
    if (slow) {
        pitch = std::min(pitch, 0.0f);       // no climbing into a stall,
        throttle = std::max(throttle, 0.0f); // nor throttling back (its own)
    }
    if (self.z < floor_u) {
        pitch = std::max(pitch, 0.0f);
    }

    InputCommand out = in;
    out.tight = in.tight && in.turn != 0; // only a turn of your own goes tight
    out.turn = added(in.turn, turn * strength);
    out.pitch = added(in.pitch, pitch * strength);
    out.throttle = added(in.throttle, throttle);
    // The nose stays where it's put between corrections; slow and with the stall warning on, your
    // own setting stands, so it can ease down.
    if (!slow || !(self.stalled || stall_warning(self, flight))) {
        out.level = AutoLevel::Off;
    }
    return out;
}

} // namespace wof
