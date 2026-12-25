#include "core/targeting.hpp"

#include "core/damage.hpp"
#include "core/flight.hpp"
#include "core/hitbox.hpp"
#include "core/iso.hpp"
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

// Your first gun's rounds, which the lead and the range to hold go by.
[[nodiscard]] const CalibreParams& first_gun(const Rules& rules, const Body& self) noexcept {
    const PlaneRules& mine = plane_of(rules, self);
    const auto calibre =
        static_cast<std::size_t>(mine.gun_count > 0 ? mine.guns[0].calibre : Calibre::Rifle);
    return rules.weapon.calibres[calibre];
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
             float vz, float turn_deg_s) noexcept {
    const CalibreParams& gun =
        first_gun(rules, self); // how fast its rounds are, and how long lived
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
        if (turn_deg_s != 0.0f) {
            // Round its turn: the arc's chord, which runs the way it heads halfway round.
            const float half = turn_deg_s * kToRad * l.flight_s * 0.5f;
            const float chord =
                l.flight_s * (std::abs(half) > 1e-3f ? std::sin(half) / half : 1.0f);
            l.x = x + (vx * std::cos(half) + vy * std::sin(half)) * chord;
            l.y = y + (vy * std::cos(half) - vx * std::sin(half)) * chord;
        }
    }
    l.reach = l.flight_s <= gun.life_s;
    return l;
}

float turning_deg_s(const Rules& rules, const Body& b) noexcept {
    const PlaneRules& plane = plane_of(rules, b);
    return turn_lean(b.bank_deg, plane.flight) * turn_rate(plane.flight, b.speed_u_s) *
           handling_of(b, plane.damage).turn_share *
           (b.stalled ? plane.flight.stall_control : 1.0f);
}

Lead lead_on(const Rules& rules, const Body& self, const Body& them, LeadBy by) noexcept {
    const float h = them.heading_deg * kToRad;
    const float pitch = them.pitch_deg * kToRad;
    const float level = them.speed_u_s * std::cos(pitch);
    const float vx = std::sin(h) * level;
    const float vy = std::cos(h) * level;
    const float vz = them.speed_u_s * std::sin(pitch) * plane_of(rules, them).flight.height_share;
    return lead_of(rules, self, them.x, them.y, them.z, vx, vy, vz,
                   by == LeadBy::Turn ? turning_deg_s(rules, them) : 0.0f);
}

AimSolution aim_at(const World& w, const Rules& rules, std::size_t me, int target) {
    if (me >= w.bodies.size() || !lockable(w, me, target)) {
        return {};
    }
    return aim_on(rules, w.bodies[me], w.bodies[static_cast<std::size_t>(target)],
                  rules.height_rule, LeadBy::Turn);
}

AimSolution aim_at(const World& w, const Rules& rules, std::size_t me, int target,
                   HeightRule rule) {
    if (me >= w.bodies.size() || !lockable(w, me, target)) {
        return {};
    }
    return aim_on(rules, w.bodies[me], w.bodies[static_cast<std::size_t>(target)], rule);
}

AimSolution aim_on(const Rules& rules, const Body& self, const Body& them, HeightRule rule,
                   LeadBy by) {
    AimSolution s;
    s.locked = true;
    s.range_u = std::hypot(them.x - self.x, them.y - self.y);

    // Where the enemy will be when a round gets there (lead_on).
    const Lead l = lead_on(rules, self, them, by);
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
    if (by == LeadBy::Turn) {
        there_it_is.heading_deg =
            wrap_heading(them.heading_deg + turning_deg_s(rules, them) * l.flight_s);
    }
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

// The speed Hard wants: the enemy's own, faster the further it is past the range to hold and slower
// the closer. In a turning fight it's never below your best turning speed (#468): going by the
// enemy's speed along your way, it took one turning across your nose for nearly stopped, and
// throttled back into a stall.
[[nodiscard]] float wanted_speed(const Rules& rules, const Body& self, const Body& them,
                                 float range_u) noexcept {
    const AutoTargetParams& p = rules.autotarget;
    const FlightParams& flight = plane_of(rules, self).flight;
    const CalibreParams& gun = first_gun(rules, self);
    const float apart = std::abs(wrap180(them.heading_deg - self.heading_deg));
    const float turning = std::abs(turning_deg_s(rules, them));
    const float fighting = std::clamp(std::max(apart / std::max(1.0f, p.fight_heading_deg),
                                               turning / std::max(1.0f, p.fight_turn_deg_s)),
                                      0.0f, 1.0f);
    const float safe = stall_speed(self, flight) * p.stall_margin;
    const float fight = std::max(safe, flight.best_turn_u_s);
    if (apart > p.throttle_heading_deg) {
        return fight; // coming the other way: no range to hold, so ready to turn after it
    }
    const float hold_u = (gun.speed_u_s + self.speed_u_s) * gun.life_s * p.hold_range_share;
    const float wanted = std::max(safe + (fight - safe) * fighting,
                                  them.speed_u_s + (range_u - hold_u) * p.closing_per_s);
    return std::min(wanted, flight.max_level_u_s);
}

// Hard's throttle key, -1..1, toward the setting that holds that speed as your plane flies now (its
// climb and its damaged engine counted in), and more or less by how far off that speed it is.
[[nodiscard]] float follow_throttle(const Rules& rules, const Body& self, const Body& them,
                                    float range_u) noexcept {
    const PlaneRules& mine = plane_of(rules, self);
    const Aero aero = aero_now(self, mine, handling_of(self, mine.damage));
    const float wanted = wanted_speed(rules, self, them, range_u);
    const float holds = (drag(aero, mine.flight, wanted) +
                         mine.flight.gravity * std::sin(self.pitch_deg * kToRad)) /
                        std::max(0.1f, thrust(aero, wanted, 1.0f));
    const float setting = std::clamp(holds + (wanted - self.speed_u_s) /
                                                 std::max(0.1f, rules.autotarget.full_throttle_u_s),
                                     0.0f, 1.0f);
    constexpr float kEase = 0.05f; // this near the setting, the key eases off
    return std::clamp((setting - self.throttle) / kEase, -1.0f, 1.0f);
}

// The stick for a turn of `need` (1: your full turn). Held tight, the stick is a share of the
// deeper bank (fly()), which turns up to tight_turn as fast.
[[nodiscard]] float stick_for(float need, const FlightParams& f, bool tight) noexcept {
    const float most = tight ? std::max(1.0f, f.tight_turn) : 1.0f;
    const float share = std::min(std::abs(need), most);
    if (!tight || f.tight_bank_deg <= 0.0f) {
        return std::copysign(share, need);
    }
    const float deeper = most > 1.0f ? std::max(0.0f, share - 1.0f) / (most - 1.0f) : 0.0f;
    const float bank =
        f.bank_deg * std::min(1.0f, share) + (f.tight_bank_deg - f.bank_deg) * deeper;
    return std::copysign(std::min(1.0f, bank / f.tight_bank_deg), need);
}

// Follows the aim point from tick to tick: how fast its own bearing and rise are moving, whatever
// your nose does, smoothed over a few ticks (a late player's plane moves in small jumps). Returns
// how fast it's moving off your nose across.
float note_aim(AssistState& state, const Body& self, const AimSolution& aim) noexcept {
    constexpr float kNew = 0.25f; // the share of each tick's reading taken in
    const float bearing = self.heading_deg + aim.turn_deg;
    const float rise = self.pitch_deg + aim.pitch_deg;
    const auto take = [](float& rate, float moved) {
        rate += (std::clamp(moved / kTickSeconds, -400.0f, 400.0f) - rate) * kNew;
    };
    float off_nose_deg_s = 0.0f;
    if (state.tracked && aim.locked && state.lead == aim.lead) {
        take(state.bearing_deg_s, wrap180(bearing - state.bearing_deg));
        take(state.rise_deg_s, rise - state.rise_deg);
        off_nose_deg_s = wrap180(aim.turn_deg - state.turn_error_deg) / kTickSeconds;
    } else {
        state.bearing_deg_s = 0.0f;
        state.rise_deg_s = 0.0f;
    }
    state.tracked = aim.locked;
    state.lead = aim.lead;
    state.bearing_deg = bearing;
    state.rise_deg = rise;
    state.turn_error_deg = aim.turn_deg;
    return off_nose_deg_s;
}

// Auto-targeting's hold and steering this tick: the command with its part added.
[[nodiscard]] InputCommand steer(AssistState& state, const World& w, const Rules& rules,
                                 std::size_t me, int target, AutoTargeting mode, InputCommand in) {
    const AutoTargetParams& p = rules.autotarget;
    if (target != state.target) {
        state.holding = false; // another enemy has to be lined up afresh
        state.tracked = false;
        state.target = target;
    }
    const auto sign = [](std::int8_t key) { return key > 0 ? 1 : key < 0 ? -1 : 0; };
    const bool turned = in.turn != 0;
    const bool new_turn = turned && sign(in.turn) != state.last_turn;
    const bool new_pitch = sign(in.pitch) != 0 && sign(in.pitch) != state.last_pitch;
    state.last_turn = sign(in.turn);
    state.last_pitch = sign(in.pitch);
    if (mode == AutoTargeting::Off || me >= w.bodies.size()) {
        state.holding = false;
        state.tracked = false;
        state.taken = false;
        state.away_s = 0.0f;
        return in;
    }
    const Body& self = w.bodies[me];
    const PlaneRules& mine = plane_of(rules, self);
    const FlightParams& flight = mine.flight;
    const AimSolution aim = aim_at(w, rules, me, target);
    const float off_nose_deg_s = note_aim(state, self, aim);
    // It turns and pitches along with the aim point's own movement (#468): going only by how far
    // off it is, it always trailed one that keeps moving. As shares of all your plane has.
    const float full_turn = turn_rate(flight, self.speed_u_s) *
                            handling_of(self, mine.damage).turn_share; // yours, degrees a second
    const float along = p.follow_share * state.bearing_deg_s / std::max(1.0f, full_turn);
    const float rising =
        p.follow_share * state.rise_deg_s / std::max(1.0f, flight.pitch_rate_deg_s);

    // Whether a key goes with the chase or away from it: by how far off the aim point is, and by
    // where it's going (#468), so holding the turn of an enemy you're both turning after goes with
    // it, however well it's lined up.
    const float need_turn = aim.turn_deg + along * p.full_turn_deg;
    const float need_pitch = aim.pitch_deg + rising * p.full_pitch_deg;
    const auto away = [](std::int8_t key, float need_deg) {
        return key != 0 && static_cast<float>(key > 0 ? 1 : -1) * need_deg < 1.0f;
    };
    const bool turn_away = away(in.turn, need_turn);
    // (A pad's stick asks for an angle: one near the aim point's goes with the chase too, as when
    // it holds the climb you're both in.)
    const float stick_deg =
        static_cast<float>(in.pitch) / static_cast<float>(kAxisFull) * flight.pitch_limit_deg;
    const bool stick_near =
        in.pitch_follows && aim.locked &&
        std::abs(stick_deg - (self.pitch_deg + aim.pitch_deg)) <= p.engage_pitch_deg;
    const bool pitch_away = away(in.pitch, need_pitch) && !stick_near;
    // You've taken the plane back from Hard: it stands off while you steer away from the target,
    // and a moment after.
    if (mode == AutoTargeting::Hard && state.taken) {
        const bool leaving = aim.locked ? turn_away || pitch_away : in.turn != 0 || in.pitch != 0;
        state.wait_s = leaving ? p.resume_s : state.wait_s - kTickSeconds;
        if (leaving || state.wait_s > 0.0f) {
            state.holding = false;
            return in;
        }
        state.taken = false;
    }
    const float floor_u = p.floor_ft / kFeetPerU;
    const bool can = self.outcome == Outcome::Flying && !self.damage.going_down &&
                     self.edge_countdown_s < 0.0f && aim.locked && aim.lead && aim.aim_z >= floor_u;
    const bool hard = mode == AutoTargeting::Hard;
    const float release = hard ? p.hard_release_deg : p.slight_release_deg;
    // Up close a few u are many degrees, so there Hard goes by how far beside the nose it is too.
    const float near_deg = hard ? std::atan2(p.near_u, std::max(1.0f, aim.range_u)) * kToDeg *
                                      (state.holding ? p.near_release_share : 1.0f)
                                : 0.0f;
    const float close = std::min(90.0f, near_deg);
    const float turn_limit = std::max(close, state.holding ? release : p.engage_turn_deg);
    const float pitch_limit = std::max(close, state.holding ? release : p.engage_pitch_deg);
    const bool held_before = state.holding;
    state.holding =
        can && std::abs(aim.turn_deg) <= turn_limit && std::abs(aim.pitch_deg) <= pitch_limit;
    if (!state.holding) {
        return in;
    }

    // Hard takes hold while you steer onto the target. A key pressed away from it takes the plane
    // back at once; one you were already holding that carries you past does after takeover_s
    // (design/dashboard.md). Slight only ever adds to what you do.
    if (hard) {
        const bool pushing = held_before && (turn_away || pitch_away);
        const bool pressed = held_before && ((new_turn && turn_away) || (new_pitch && pitch_away));
        state.away_s = pushing ? state.away_s + kTickSeconds : 0.0f;
        if (pressed || (pushing && state.away_s >= p.takeover_s)) {
            state.away_s = 0.0f;
            state.taken = true;
            state.wait_s = p.resume_s;
            state.holding = false;
            return in;
        }
    }

    // Hard flies the whole turn itself, so a key that goes with the chase adds nothing to it: that
    // only threw the nose past the aim point (#468). Maneuver held with it turns Hard's turn tight.
    if (hard) {
        in.turn = turn_away ? in.turn : std::int8_t{0};
        in.pitch = pitch_away ? in.pitch : std::int8_t{0};
        in.pitch_follows = in.pitch_follows && pitch_away;
    }
    const bool brakes =
        flight.dive_brake_u_s > 0.0f && self.pitch_deg <= -flight.dive_brake_pitch_deg;
    const bool tight = hard && in.tight && turned && !turn_away && !self.stalled && !brakes;

    const float strength = hard ? p.hard_strength : p.slight_strength;
    // It leads how fast the aim point is moving off its nose, as the plane takes a moment to
    // roll: that both gets it turning early and eases it off before it overshoots.
    const float moving = held_before ? off_nose_deg_s : 0.0f;
    const float turn =
        stick_for(along + (aim.turn_deg + p.turn_lead_s * moving) / std::max(0.1f, p.full_turn_deg),
                  flight, tight);
    float pitch =
        std::clamp(rising + aim.pitch_deg / std::max(0.1f, p.full_pitch_deg), -1.0f, 1.0f);
    // Your throttle keys take the throttle back; the aim stays held.
    const bool works_throttle = hard && in.throttle == 0;
    float throttle = 0.0f;
    if (works_throttle) {
        if (state.your_throttle < 0.0f) {
            state.your_throttle = self.throttle;
        }
        throttle =
            follow_throttle(rules, self, w.bodies[static_cast<std::size_t>(target)], aim.range_u);
    }
    // The margin over the level stall speed covers the turns it flies; a tight one stalls sooner.
    const bool slow = self.stalled || self.speed_u_s < flight.stall_u_s * p.stall_margin ||
                      (tight && self.speed_u_s < stall_speed(self, flight) * p.tight_stall_margin);
    if (slow) {
        pitch = std::min(pitch, 0.0f); // no climbing into a stall,
        if (works_throttle) {
            throttle = 1.0f; // and all the power there is to get out of it
        }
    }
    if (self.z < floor_u) {
        pitch = std::max(pitch, 0.0f);
    }

    InputCommand out = in;
    out.tight = in.tight && turned; // only a turn of your own goes tight
    out.turn = added(in.turn, turn * strength);
    // (A pad's stick asks for an angle, not a rate: while Hard hasn't let go of one pushed away
    // from the target, it stands alone. Hard's own pitch is a rate, as a key's.)
    out.pitch = hard && in.pitch_follows ? in.pitch : added(in.pitch, pitch * strength);
    out.throttle = added(in.throttle, throttle);
    // The nose stays where it's put between corrections; slow and with the stall warning on, your
    // own setting stands, so it can ease down.
    if (!slow || !(self.stalled || stall_warning(self, flight))) {
        out.level = AutoLevel::Off;
    }
    return out;
}

} // namespace

InputCommand assist(AssistState& state, const World& w, const Rules& rules, std::size_t me,
                    int target, AutoTargeting mode, InputCommand in) {
    InputCommand out = steer(state, w, rules, me, target, mode, in);
    if (me >= w.bodies.size()) {
        return out;
    }
    // Once Hard lets go, whatever for, the throttle goes back to where you had it (#468, owner),
    // unless you've moved it yourself.
    const Body& self = w.bodies[me];
    if (in.throttle != 0 || self.outcome != Outcome::Flying || self.damage.going_down) {
        state.your_throttle = -1.0f;
    } else if (!(state.holding && mode == AutoTargeting::Hard) && state.your_throttle >= 0.0f) {
        const float step = plane_of(rules, self).flight.throttle_per_s * kTickSeconds;
        const float off = state.your_throttle - self.throttle;
        const float key = std::clamp(off / std::max(1e-4f, step), -1.0f, 1.0f);
        out.throttle = added(0, key);
        if (out.throttle == 0) {
            state.your_throttle = -1.0f; // there
        }
    }
    return out;
}

} // namespace wof
