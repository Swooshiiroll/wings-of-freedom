#include "core/bot_fight.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/ai_parts.hpp"
#include "core/game_rules.hpp"
#include "core/map.hpp"
#include "core/targeting.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

using namespace ai_parts;

constexpr float kToDeg = 180.0f / std::numbers::pi_v<float>;
constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;
constexpr float kMostTurn = 150.0f;    // no plane turns faster than this (degrees a second)
constexpr float kNeedsManeuver = 1.2f; // tracking needs this many full turns: it takes Maneuver

} // namespace

float bot_slow_below(const Skill& s, const FlightParams& flight) noexcept {
    return s.speed_margin * stall_speed_at(flight, flight.tight_bank_deg);
}

InputCommand bot_fight(Pilot& p, const World& world, const Rules& rules, Rng& rng) noexcept {
    InputCommand c;
    const Body& self = world.bodies[static_cast<std::size_t>(p.body)];
    if (self.outcome != Outcome::Flying || self.damage.going_down) {
        return c;
    }
    const PlaneRules& plane = plane_of(rules, self);
    const FlightParams& f = plane.flight;
    const AiParams& a = rules.ai;
    const Skill& how = p.skill;
    p.style = Style::Turn;
    p.phase = Phase::Pursue;
    const Body& target = world.bodies[static_cast<std::size_t>(p.target)];
    const bool hunting = target.outcome == Outcome::Flying;
    // A break is from the enemy it broke from, while it's up: after another, or it gone, it's
    // over.
    if (p.target != p.break_from || !hunting) {
        p.break_s = 0.0f;
    }
    const bool breaking = p.break_s > 0.0f;
    p.break_s = std::max(0.0f, p.break_s - kTickSeconds);

    // On fire: a dive to blow it out, as any fighter (design/damage.md).
    if (on_fire(self)) {
        Wish w{self.heading_deg, -f.pitch_limit_deg, false, false};
        p.doing = Phase::Douse;
        evade(p, world, rules, self, w);
        keep_flying(p, self, plane, a, w);
        steer(c, w, self, f, to_axis(1.0f));
        return c;
    }

    // A look at the target now and then (its skill's reaction), its aim off by up to its skill's
    // error; between looks, the target is where it was heading.
    p.look_s -= kTickSeconds;
    p.seen_age_s += kTickSeconds;
    if (p.look_s <= 0.0f) {
        p.look_s = p.skill.reaction_s;
        // How fast the target has turned since the last look at it (0 at the first).
        p.seen_turn_deg_s =
            p.seen_age_s > 0.0f && p.seen_body == p.target
                ? std::clamp(wrap180(target.heading_deg - p.seen_heading_deg) / p.seen_age_s,
                             -kMostTurn, kMostTurn)
                : 0.0f;
        p.seen_heading_deg = target.heading_deg;
        p.seen_body = p.target;
        p.seen_age_s = 0.0f;
        const float h = target.heading_deg * kToRad;
        const float pitch = target.pitch_deg * kToRad;
        const float level = target.speed_u_s * std::cos(pitch);
        p.seen_x = target.x;
        p.seen_y = target.y;
        p.seen_z = target.z;
        p.seen_vx = std::sin(h) * level;
        p.seen_vy = std::cos(h) * level;
        p.seen_vz =
            target.speed_u_s * std::sin(pitch) * plane_of(rules, target).flight.height_share;
        p.aim_off_deg = (rng.next_float() * 2.0f - 1.0f) * p.skill.aim_error_deg;
        p.aim_off_pitch_deg = (rng.next_float() * 2.0f - 1.0f) * p.skill.aim_error_deg * 0.5f;
        p.reads_shot = rng.next_float() < how.judge;
    }
    const float tx = p.seen_x + p.seen_vx * p.seen_age_s;
    const float ty = p.seen_y + p.seen_vy * p.seen_age_s;
    const float tz = p.seen_z + p.seen_vz * p.seen_age_s;
    const float d = std::hypot(tx - self.x, ty - self.y);
    const float dz = tz - self.z;

    // The gauge's lead on that picture, in its guns' reach; out of it, the plane itself.
    const Lead lead = lead_of(rules, self, tx, ty, tz, p.seen_vx, p.seen_vy, p.seen_vz);
    const float ax = lead.reach ? lead.x : tx;
    const float ay = lead.reach ? lead.y : ty;
    const float az = lead.reach ? lead.z : tz;
    const float across = std::max(1.0f, std::hypot(ax - self.x, ay - self.y));
    const float aim_heading = bearing(ax - self.x, ay - self.y) + p.aim_off_deg;
    const float aim_pitch = std::atan2(az - self.z, across) * kToDeg + p.aim_off_pitch_deg;

    Wish w{self.heading_deg, 0.0f, false, false};
    p.doing = Phase::Pursue;
    bool tracking = false; // its nose on the lead, turning with it (Skill::track)
    if (!hunting) {
        w.heading = self.heading_deg + 30.0f; // circle
    } else if (breaking) {
        // An enemy on its tail: a hard turn toward its side, nose level, then fight it.
        const float side =
            wrap180(bearing(target.x - self.x, target.y - self.y) - self.heading_deg);
        w.heading = self.heading_deg + (side >= 0.0f ? 90.0f : -90.0f);
        p.doing = Phase::Defend;
    } else {
        // The turn-fighter's way: aim behind its tail until it's there, then at the lead.
        const float off_tail =
            std::abs(wrap180(bearing(self.x - tx, self.y - ty) - (target.heading_deg + 180.0f)));
        if (off_tail > 70.0f && d > 60.0f) {
            const float h = target.heading_deg * kToRad;
            w.heading =
                bearing(tx - std::sin(h) * 90.0f - self.x, ty - std::cos(h) * 90.0f - self.y);
        } else {
            w.heading = aim_heading;
            tracking = lead.reach && how.track > 0.0f;
        }
        w.pitch = lead.reach && std::abs(dz) < 40.0f ? aim_pitch : climb_pitch(dz);
        // Easing off rather than overshoot, as soon as its skill sees the need.
        w.slow = off_tail < 60.0f && d < how.ease_u &&
                 self.speed_u_s > target.speed_u_s + std::max(0.0f, d - 70.0f) * 0.3f;
    }

    // A stalemate: the two of them circling, neither with a shot. After its skill's stale_s in one
    // it gets out: first it slows and pulls harder to cut inside the circle, then, if that hasn't
    // brought a shot, it lets the turn go to win its speed back, and so on by turns.
    const bool in_close = hunting && !breaking && d < a.dogfight_u;
    p.stale_s = in_close ? p.stale_s + kTickSeconds : 0.0f;
    const float over = p.stale_s - how.stale_s;
    const SkillParams& sk = rules.skill;
    const float round_s = std::max(kTickSeconds, sk.cut_in_s + sk.speed_up_s);
    const bool cutting = over > 0.0f && std::fmod(over, round_s) < sk.cut_in_s;
    const bool speeding = over > 0.0f && !cutting;
    if (cutting) {
        w.slow = self.speed_u_s > f.best_turn_u_s;
    } else if (speeding) {
        w.slow = false;
        w.pitch = std::min(w.pitch, -sk.speed_up_deg);
    }

    // Speed to spare for Maneuver; short of it a Veteran or an Ace dives a little to win it back.
    const bool spare = !self.stalled && self.speed_u_s > bot_slow_below(how, f);
    if (!spare && how.regain_deg > 0.0f) {
        w.pitch = std::min(w.pitch, -how.regain_deg);
    }

    // Stay inside the battle area.
    const auto width = static_cast<float>(kMapWidthU);
    const auto depth = static_cast<float>(kMapDepthU);
    if (self.x < a.edge_margin_u || self.x > width - a.edge_margin_u || self.y < a.edge_margin_u ||
        self.y > depth - a.edge_margin_u) {
        w.heading = bearing(width * 0.5f - self.x, depth * 0.5f - self.y);
        p.doing = Phase::Return;
    }

    // Out of the way of any plane it could run into, then never into the ground or a stall.
    const bool evading = evade(p, world, rules, self, w);
    keep_flying(p, self, plane, a, w);
    steer(c, w, self, f, to_axis(evading || !w.slow ? 1.0f : -1.0f));
    // On its shot, a good pilot turns with its target instead of after it: nosing toward where the
    // aim is alone would leave it trailing a turning enemy for good. `need`: the share of its full
    // turn this takes.
    float need = 0.0f;
    if (tracking && !evading && p.doing == Phase::Pursue) {
        const float h = self.heading_deg * kToRad;
        const float level = self.speed_u_s * std::cos(self.pitch_deg * kToRad);
        const float turn = p.seen_turn_deg_s * kToRad * lead.flight_s;
        const float vx = p.seen_vx + p.seen_vy * turn - std::sin(h) * level;
        const float vy = p.seen_vy - p.seen_vx * turn - std::cos(h) * level;
        const float rx = ax - self.x;
        const float ry = ay - self.y;
        const float rate = (ry * vx - rx * vy) / (across * across) * kToDeg;
        const float most = std::max(1.0f, turn_rate(f, self.speed_u_s));
        need = wrap180(w.heading - self.heading_deg) / kFullTurnDeg + how.track * rate / most;
        c.turn = to_axis(need);
    }
    // A clumsy pilot never turns as hard as its plane can, but for its life (out of a collision's
    // way) or back from the edge.
    if (!evading && p.doing != Phase::Return) {
        const auto most = static_cast<int>(to_axis(how.turn));
        c.turn = static_cast<std::int8_t>(std::clamp(static_cast<int>(c.turn), -most, most));
    }

    // Maneuver while it needs the turn (always in a break) and has the speed: not pulling up from
    // the ground, and never as the dive brakes (on a plane with them, Space with the nose that far
    // down is the brakes).
    const float turn_off = std::abs(wrap180(w.heading - self.heading_deg));
    const bool brakes = f.dive_brake_u_s > 0.0f && self.pitch_deg <= -f.dive_brake_pitch_deg;
    c.tight = spare && !brakes && p.doing != Phase::Recover && !speeding &&
              (turn_off > (cutting ? sk.cut_in_deg : how.maneuver_deg) || breaking ||
               std::abs(need) > kNeedsManeuver);

    // It fires when the gauge says a round would hit, out to its guns' reach; misreading its shot
    // (by its skill), when its own aim says it's lined up, however far off that is.
    if (hunting && !p.hold_fire) {
        const AimSolution aim = aim_at(world, rules, static_cast<std::size_t>(p.body), p.target,
                                       enemy_height_rule(world.match.rules));
        const float think = rules.skill.think_deg;
        const bool lined_up = lead.reach &&
                              std::abs(wrap180(aim_heading - self.heading_deg)) < think &&
                              std::abs(aim_pitch - self.pitch_deg) < think;
        c.guns = (p.reads_shot ? aim.on_target : lined_up) &&
                 !friend_in_line(world, p, self, aim.range_u);
        c.cannons = c.guns; // pilots fire everything together
    }
    p.dry_s = c.guns ? 0.0f : p.dry_s + kTickSeconds;
    p.stale_s = c.guns ? 0.0f : p.stale_s;
    return c;
}

} // namespace wof
