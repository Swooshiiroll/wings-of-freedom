#include "core/ai.hpp"

#include "core/ai_parts.hpp"
#include "core/bot_fight.hpp"
#include "core/fire.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>

#include "core/map.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

constexpr float kToDeg = 180.0f / std::numbers::pi_v<float>;
constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;
constexpr float kDodgeS = 0.35f;    // an evasion holds this long past the last sight of the danger
constexpr float kAttackS = 8.0f;    // an attack that hasn't closed by now is given up
constexpr float kMostTurn = 150.0f; // no plane turns faster than this (degrees a second)
constexpr float kPartedAt = 3.0f;   // a fight is over this many times dogfight_u apart
constexpr float kGuardAboveU = 20.0f; // an escort guards this high above its charge (yours too)
// Evading collisions (design/flight.md, Enemies).
constexpr float kTallShare = 2.5f;  // the avoid zone's height, in collision heights
constexpr float kTieS = 0.1f;       // escapes that clear within this of each other tie,
constexpr float kTieApart = 0.05f;  // and near misses this close (shares of the zone)
constexpr float kNever = 1e9f;      // an escape that never clears
constexpr float kWorse = 0.1f;      // a pass this much nearer (a share of the zone) is news
constexpr std::size_t kThirds = 12; // the most third planes an escape looks out for (the nearest)

using namespace ai_parts; // the pieces the bots' fighting shares (core/ai_parts.hpp)

} // namespace

float ai_parts::wrap180(float deg) noexcept {
    float w = std::fmod(deg + 180.0f, 360.0f);
    if (w < 0.0f) {
        w += 360.0f;
    }
    return w - 180.0f;
}

float ai_parts::bearing(float dx, float dy) noexcept {
    return std::atan2(dx, dy) * kToDeg;
}

std::int8_t ai_parts::to_axis(float v) noexcept {
    return static_cast<std::int8_t>(
        std::lround(std::clamp(v, -1.0f, 1.0f) * static_cast<float>(kAxisFull)));
}

namespace {

[[nodiscard]] std::int8_t turn_toward(float have, float want) noexcept {
    return to_axis(wrap180(want - have) / kFullTurnDeg);
}

// Moves the nose to `want` degrees and holds it there (letting go would ease it to level).
[[nodiscard]] std::int8_t pitch_toward(float have, float want) noexcept {
    if (have < want - 1.0f) {
        return to_axis(1.0f);
    }
    if (have > want + 1.0f) {
        return to_axis(-1.0f);
    }
    if (std::abs(want) < 1.0f) {
        return 0;
    }
    return static_cast<std::int8_t>(want > 0.0f ? 1 : -1);
}

} // namespace

void ai_parts::new_target(Pilot& p) noexcept {
    p.look_s = 0.0f;
    p.seen_body = -1;
    p.dry_s = 0.0f;
}

void ai_parts::watch(Pilot& p, const Rules& rules, const Body& target, Rng& rng) noexcept {
    p.look_s -= kTickSeconds;
    p.seen_age_s += kTickSeconds;
    if (p.look_s > 0.0f) {
        return;
    }
    p.look_s = p.skill.reaction_s;
    // How fast the target has turned since the last look at it (0 at the first).
    p.seen_turn_deg_s =
        p.seen_body == p.target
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
    p.seen_vz = target.speed_u_s * std::sin(pitch) * plane_of(rules, target).flight.height_share;
    p.aim_off_deg = (rng.next_float() * 2.0f - 1.0f) * p.skill.aim_error_deg;
    p.aim_off_pitch_deg = (rng.next_float() * 2.0f - 1.0f) * p.skill.aim_error_deg * 0.5f;
    p.reads_shot = rng.next_float() < p.skill.judge;
}

float ai_parts::turn_with(InputCommand& c, const Pilot& p, const Wish& w, const Body& self,
                          const FlightParams& f, float ax, float ay, float flight_s) noexcept {
    const float h = self.heading_deg * kToRad;
    const float level = self.speed_u_s * std::cos(self.pitch_deg * kToRad);
    const float turn = p.seen_turn_deg_s * kToRad * flight_s;
    const float vx = p.seen_vx + p.seen_vy * turn - std::sin(h) * level;
    const float vy = p.seen_vy - p.seen_vx * turn - std::cos(h) * level;
    const float rx = ax - self.x;
    const float ry = ay - self.y;
    const float rate = (ry * vx - rx * vy) / std::max(1.0f, rx * rx + ry * ry) * kToDeg;
    const float most = std::max(1.0f, turn_rate(f, self.speed_u_s));
    const float need =
        wrap180(w.heading - self.heading_deg) / kFullTurnDeg + p.skill.track * rate / most;
    c.turn = to_axis(need);
    return need;
}

void ai_parts::turn_by_skill(InputCommand& c, const Skill& s) noexcept {
    const auto most = static_cast<int>(to_axis(s.turn));
    c.turn = static_cast<std::int8_t>(std::clamp(static_cast<int>(c.turn), -most, most));
}

float ai_parts::climb_pitch(float dz) noexcept {
    return std::clamp(dz * 0.8f, -30.0f, 30.0f);
}

std::int8_t ai_parts::throttle_for(float speed, float want) noexcept {
    return to_axis(speed < want - 1.0f ? 1.0f : speed > want + 1.0f ? -1.0f : 0.0f);
}

void ai_parts::steer(InputCommand& c, const Wish& w, const Body& self, const FlightParams& f,
                     std::int8_t throttle) noexcept {
    const float pitch = std::clamp(w.pitch, -f.pitch_limit_deg, f.pitch_limit_deg);
    c.turn = turn_toward(self.heading_deg, w.heading);
    c.pitch = pitch_toward(self.pitch_deg, pitch);
    c.throttle = throttle;
}

namespace {

// Sinking toward the floor: below it within 1.5 s at this rate.
[[nodiscard]] bool nearing_floor(const Body& b, const PlaneRules& plane,
                                 const AiParams& a) noexcept {
    const float sink =
        std::min(0.0f, b.speed_u_s * std::sin(b.pitch_deg * kToRad)) * plane.flight.height_share;
    return b.z + sink * 1.5f < a.floor_u;
}

// Stalled, or slower than the stall speed's margin.
[[nodiscard]] bool nearing_stall(const Body& b, const FlightParams& f) noexcept {
    return b.stalled || b.speed_u_s < stall_speed(b, f) * 1.2f;
}

// How far past an edge of the map a plane would be `s` seconds on at its heading and speed; 0
// inside. Past one a pilot's plane is lost: gone home over the south edge, or out of the battle
// area over the others once their countdown runs out (core/world.cpp, apply_edges).
[[nodiscard]] float past_edge(const Body& b, float s) noexcept {
    const float h = b.heading_deg * kToRad;
    const float reach = b.speed_u_s * std::cos(b.pitch_deg * kToRad) * s;
    const float x = b.x + std::sin(h) * reach;
    const float y = b.y + std::cos(h) * reach;
    return std::max(
        {0.0f, -x, x - static_cast<float>(kMapWidthU), -y, y - static_cast<float>(kMapDepthU)});
}

} // namespace

void ai_parts::keep_flying(Pilot& p, const Body& self, const PlaneRules& plane, const AiParams& a,
                           Wish& w) noexcept {
    if (nearing_floor(self, plane, a)) {
        w.pitch = 30.0f;
        w.shoot = false;
        p.doing = Phase::Recover;
    }
    if (nearing_stall(self, plane.flight)) {
        w.pitch = std::min(w.pitch, -5.0f);
    }
}

namespace {

// Where a plane is and how it's moving: along its heading at its speed across the ground, turning
// as its bank turns it now (core/flight), and up or down at its height rate.
struct Track {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float heading = 0.0f; // radians
    float sin_h = 0.0f;   // and its sine and cosine
    float cos_h = 1.0f;
    float level = 0.0f; // u/s across the ground
    float climb = 0.0f; // u/s of height (at the height share)
    float turn = 0.0f;  // radians a second, right positive
};
[[nodiscard]] Track track_of(const Rules& rules, const Body& b) noexcept {
    const PlaneRules& plane = plane_of(rules, b);
    const FlightParams& f = plane.flight;
    const float pitch = b.pitch_deg * kToRad;
    const float control = b.stalled ? f.stall_control : 1.0f;
    const float turn = b.damage.going_down
                           ? 0.0f
                           : turn_lean(b.bank_deg, f) * control * turn_rate(f, b.speed_u_s) *
                                 handling_of(b, plane.damage).turn_share;
    const float h = b.heading_deg * kToRad;
    return {b.x,
            b.y,
            b.z,
            h,
            std::sin(h),
            std::cos(h),
            b.speed_u_s * std::cos(pitch),
            b.speed_u_s * std::sin(pitch) * f.height_share,
            turn * kToRad};
}
// Where it will be `s` seconds on, holding its turn.
[[nodiscard]] Track ahead(const Track& k, float s) noexcept {
    Track at = k;
    at.z += k.climb * s;
    if (std::abs(k.turn) < 1e-4f) {
        at.x += k.sin_h * k.level * s;
        at.y += k.cos_h * k.level * s;
        return at;
    }
    at.heading = k.heading + k.turn * s;
    at.sin_h = std::sin(at.heading);
    at.cos_h = std::cos(at.heading);
    const float r = k.level / k.turn;
    at.x += r * (k.cos_h - at.cos_h);
    at.y += r * (at.sin_h - k.sin_h);
    return at;
}

// Two planes' avoid zone: avoid_u across, scaled by their size, and a few collision heights up
// and down.
struct Zone {
    float across = 1.0f;
    float tall = 1.0f;
};
[[nodiscard]] Zone zone_of(const Rules& rules, const Body& a, const Body& b) noexcept {
    const float size = (plane_type(a.type).size + plane_type(b.type).size) * 0.5f;
    return {std::max(1e-3f, rules.ai.avoid_u * size),
            std::max(1e-3f, rules.damage.collision_height_u * kTallShare)};
}

// How far apart an offset is, as a share of the zone: under 1 is inside it.
[[nodiscard]] float apart(float dx, float dy, float dz, const Zone& z) noexcept {
    return std::max(std::hypot(dx, dy) / z.across, std::abs(dz) / z.tall);
}

// Where two planes' paths pass closest within `look` seconds, as a share of their zone: when,
// where `b` is from `a` then, and how far apart that is.
struct Pass {
    float t = 0.0f;
    float dx = 0.0f;
    float dy = 0.0f;
    float dz = 0.0f;
    float apart = kNever;
};
[[nodiscard]] Pass closest(const Track& a, const Track& b, float look, const Zone& z) noexcept {
    constexpr float kStepS = 0.1f; // each step taken as straight
    Pass best{0.0f, b.x - a.x, b.y - a.y, b.z - a.z, 0.0f};
    best.apart = apart(best.dx, best.dy, best.dz, z);
    // Too far apart to meet in time: neither covers more than its speed allows.
    if (std::hypot(best.dx, best.dy) > (a.level + b.level) * look + z.across) {
        return best;
    }
    const float squeeze = z.across / z.tall; // height counts as much as the zone makes it
    const int steps = static_cast<int>(std::ceil(look / kStepS));
    Track a0 = a;
    Track b0 = b;
    for (int i = 0; i < steps; ++i) {
        const float t0 = static_cast<float>(i) * kStepS;
        const float t1 = std::min(look, t0 + kStepS);
        const Track a1 = ahead(a, t1);
        const Track b1 = ahead(b, t1);
        const float rx = b0.x - a0.x;
        const float ry = b0.y - a0.y;
        const float rz = (b0.z - a0.z) * squeeze;
        const float vx = (b1.x - a1.x) - rx;
        const float vy = (b1.y - a1.y) - ry;
        const float vz = (b1.z - a1.z) * squeeze - rz;
        const float v2 = vx * vx + vy * vy + vz * vz;
        const float u =
            v2 > 1e-6f ? std::clamp(-(rx * vx + ry * vy + rz * vz) / v2, 0.0f, 1.0f) : 0.0f;
        const float dx = rx + vx * u;
        const float dy = ry + vy * u;
        const float dz = (rz + vz * u) / squeeze;
        const float d = apart(dx, dy, dz, z);
        if (d < best.apart) {
            best = {t0 + (t1 - t0) * u, dx, dy, dz, d};
        }
        a0 = a1;
        b0 = b1;
    }
    return best;
}

// Whether a pilot keeps clear of plane `other`: any player's, even one it can't run into (with
// Mid-air collisions Off, unhurt on the range, or your escort's own: owner, 2026-12-02, #198), and
// any other plane only if the two can collide.
[[nodiscard]] bool keeps_clear(const World& w, const Rules& rules, int self, int other) noexcept {
    return team_of(w, other) == Team::Player || can_collide(w, rules, self, other);
}

// Whether body `body`'s pilot evades collisions too: any fighter, not a bomber or a player.
[[nodiscard]] bool evader(const World& w, int body) noexcept {
    return std::any_of(w.pilots.begin(), w.pilots.end(),
                       [body](const Pilot& q) { return q.body == body && q.duty != Duty::Bomb; });
}

// What an escape asks of the plane: a hard level turn, or a climb or a dive straight on, `pitch`
// degrees (ai.escape_pitch_deg).
[[nodiscard]] Wish escape_wish(Escape e, const Body& self, float pitch) noexcept {
    switch (e) {
    case Escape::Left:
        return {self.heading_deg - 90.0f, 0.0f, false, false};
    case Escape::Right:
        return {self.heading_deg + 90.0f, 0.0f, false, false};
    case Escape::Climb:
        return {self.heading_deg, pitch, false, false};
    case Escape::Dive:
        return {self.heading_deg, -pitch, false, false};
    }
    return {self.heading_deg, 0.0f, false, false};
}

[[nodiscard]] Escape opposite(Escape e) noexcept {
    switch (e) {
    case Escape::Left:
        return Escape::Right;
    case Escape::Right:
        return Escape::Left;
    case Escape::Climb:
        return Escape::Dive;
    case Escape::Dive:
        return Escape::Climb;
    }
    return e;
}

// One escape, flown on from now.
struct Option {
    Escape way = Escape::Left;
    int bad = 0;            // limits it breaks: floor, ceiling, stall, map edge, a third plane
    float clear_s = kNever; // when it stops seeing the collision coming
    float apart = kNever;   // the closest it gets to the other plane (a share of the zone)
    int rank = 0;           // the tie-break, lowest first
    bool beaten = false;    // given up: not clear yet, later than a clean escape cleared
};

// Whether escape `a` beats `b`: within the limits first; then clear of the other plane all the
// way, and clearing it soonest; failing that, the widest miss. Near ties go by the tie-break.
[[nodiscard]] bool better(const Option& a, const Option& b) noexcept {
    if (a.bad != b.bad) {
        return a.bad < b.bad;
    }
    const bool a_clean = a.apart >= 1.0f;
    if (a_clean != (b.apart >= 1.0f)) {
        return a_clean;
    }
    if (!a_clean && std::abs(a.apart - b.apart) > kTieApart) {
        return a.apart > b.apart;
    }
    if (std::abs(a.clear_s - b.clear_s) > kTieS) {
        return a.clear_s < b.clear_s;
    }
    return a.rank < b.rank;
}

// A third plane an escape could run into, and how near it is now (a share of its zone).
struct Third {
    Track track;
    Zone zone;
    float now = 0.0f;
};

// The third planes near enough to matter, the nearest kThirds of them: a fixed list, so the
// pilots' noexcept path never allocates.
struct Thirds {
    std::array<Third, kThirds> list{};
    std::size_t count = 0;

    void add(const Third& t) noexcept {
        if (count < list.size()) {
            list[count++] = t;
            return;
        }
        Third& farthest = *std::max_element(
            list.begin(), list.end(), [](const Third& x, const Third& y) { return x.now < y.now; });
        if (t.now < farthest.now) {
            farthest = t;
        }
    }
    [[nodiscard]] std::span<const Third> all() const noexcept { return {list.data(), count}; }
};

// Flies escape `way` on from now with the plane's own flight model and its engine as it is (a
// damaged one climbs less), the other planes holding their turns: whether it breaks a limit or
// runs into one of `thirds`, when it stops seeing the collision with `them` coming, and how near
// it passes them. Still not clear after `beat_s` (when a clean escape cleared), it gives up.
[[nodiscard]] Option fly_escape(Escape way, const Rules& rules, const Body& self, const Track& them,
                                const Zone& zone, std::span<const Third> thirds, float look,
                                float beat_s) noexcept {
    const AiParams& a = rules.ai;
    const PlaneRules& plane = plane_of(rules, self);
    const Handling handling = handling_of(self, plane.damage);
    const Aero aero = aero_now(self, plane, handling);
    const int ticks = std::max(1, static_cast<int>(std::ceil((look + kDodgeS) * kTicksPerSecond)));
    constexpr int kClearEvery = 3; // ticks between looks for whether it's clear
    Option opt;
    opt.way = way;
    bool floor = false;
    bool ceiling = false;
    bool stall = false;
    bool edge = false;
    bool third = false;
    const float past = past_edge(self, 0.0f);
    Body b = self;
    for (int n = 1; n <= ticks; ++n) {
        const float s = static_cast<float>(n) * kTickSeconds;
        if (s > opt.clear_s + kDodgeS) {
            break; // the escape is over by now
        }
        if (opt.clear_s >= kNever && s > beat_s) {
            opt.beaten = true;
            break;
        }
        InputCommand cmd;
        steer(cmd, escape_wish(way, b, a.escape_pitch_deg), b, plane.flight, to_axis(1.0f));
        fly(b, cmd, plane.flight, aero, kTickSeconds, handling);
        // The limits: only what it makes worse counts, so a plane already low, slow or past an
        // edge can still climb, dive or turn out of it.
        floor = floor || (nearing_floor(b, plane, a) && b.z < self.z);
        ceiling = ceiling || (b.z >= plane.flight.ceiling_u && self.z < plane.flight.ceiling_u);
        stall = stall || (nearing_stall(b, plane.flight) && b.speed_u_s < self.speed_u_s);
        edge = edge || past_edge(b, 0.0f) > past;
        for (std::size_t k = 0; k < thirds.size() && !third; ++k) {
            const Track at = ahead(thirds[k].track, s);
            const float d = apart(at.x - b.x, at.y - b.y, at.z - b.z, thirds[k].zone);
            third = d < 1.0f && d < thirds[k].now - 0.02f;
        }
        const Track there = ahead(them, s);
        opt.apart = std::min(opt.apart, apart(there.x - b.x, there.y - b.y, there.z - b.z, zone));
        if (opt.clear_s >= kNever && (n % kClearEvery == 0 || n == ticks) &&
            closest(track_of(rules, b), there, look, zone).apart >= 1.0f) {
            opt.clear_s = s;
        }
    }
    // Nor leave it heading farther off the map than it was, by when it's over: looked at 1.5 s on,
    // as nearing_floor looks. (Midway any escape may still be carrying it that way.)
    edge = edge || past_edge(b, 1.5f) > past_edge(self, 1.5f);
    opt.bad =
        (floor ? 1 : 0) + (ceiling ? 1 : 0) + (stall ? 1 : 0) + (edge ? 1 : 0) + (third ? 1 : 0);
    return opt;
}

// Picks the way out of a collision with body `threat`, last seen passing at `seen`: each escape is
// flown ahead (fly_escape). Already evading (`going`), it keeps its way unless another is clearly
// better.
[[nodiscard]] Escape choose_escape(const Pilot& p, const World& world, const Rules& rules,
                                   const Body& self, int threat, const Pass& seen, float look,
                                   bool going) noexcept {
    const PlaneRules& plane = plane_of(rules, self);
    const Body& other = world.bodies[static_cast<std::size_t>(threat)];
    const Track them = track_of(rules, other);
    const Zone zone = zone_of(rules, self, other);

    // Every third plane it could run into on the way out, and how near each is now. Those too far
    // to meet while it's out of the way are left out: evade()'s reach, over the escape's time,
    // and as if this plane were diving flat out.
    const float out_s = look + kDodgeS;
    Thirds thirds;
    for (std::size_t i = 0; i < world.bodies.size(); ++i) {
        const Body& b = world.bodies[i];
        const int j = static_cast<int>(i);
        if (j == p.body || j == threat || b.outcome != Outcome::Flying) {
            continue;
        }
        const Zone z = zone_of(rules, self, b);
        if (std::hypot(b.x - self.x, b.y - self.y) >
                (plane.flight.dive_limit_u_s + b.speed_u_s) * out_s + z.across ||
            !keeps_clear(world, rules, p.body, j)) {
            continue;
        }
        thirds.add({track_of(rules, b), z, apart(b.x - self.x, b.y - self.y, b.z - self.z, z)});
    }

    // The tie-break: a turn away from the side the other plane passes on, a climb or a dive away
    // from its height, then the other two. Dead ahead and level, a pilot breaks its own way from
    // a player or a bomber; two evading pilots break the same side, and apart in height (the
    // first in the world climbs), so they don't both pick the same way into each other.
    const float h = self.heading_deg * kToRad;
    const float right = seen.dx * std::cos(h) - seen.dy * std::sin(h);
    const bool mutual = evader(world, threat);
    const Escape own_turn = p.side < 0.0f ? Escape::Left : Escape::Right;
    const Escape turn = std::abs(right) >= 2.0f ? (right > 0.0f ? Escape::Left : Escape::Right)
                        : mutual                ? Escape::Right
                                                : own_turn;
    const Escape own_height = p.side < 0.0f ? Escape::Dive : Escape::Climb;
    const Escape height = std::abs(seen.dz) >= 0.5f
                              ? (seen.dz > 0.0f ? Escape::Dive : Escape::Climb)
                          : mutual ? (p.body < threat ? Escape::Climb : Escape::Dive)
                                   : own_height;
    std::array<Escape, 4> order = {turn, height, opposite(turn), opposite(height)};
    if (going) {
        // The way it's going comes first.
        const auto at = std::find(order.begin(), order.end(), p.escape);
        std::rotate(order.begin(), at, at + 1);
    }

    Option best;
    for (int rank = 0; rank < static_cast<int>(order.size()); ++rank) {
        // Once one escape is clean, the rest give up when they're later clearing.
        const bool clean = rank > 0 && best.bad == 0 && best.apart >= 1.0f;
        Option opt = fly_escape(order[static_cast<std::size_t>(rank)], rules, self, them, zone,
                                thirds.all(), look, clean ? best.clear_s + kTieS : kNever);
        opt.rank = rank;
        if (!opt.beaten && (rank == 0 || better(opt, best))) {
            best = opt;
        }
    }
    return best.way;
}

// Whether pass `a` is clearly the greater danger than pass `b`: more than kTieS sooner, or more
// than kWorse nearer, and not clearly the lesser on the other count. (Either alone would let a
// sooner near miss and a later near hit take turns, each beating the other.)
[[nodiscard]] bool graver(const Pass& a, const Pass& b) noexcept {
    return (a.t < b.t - kTieS && a.apart <= b.apart + kWorse) ||
           (a.apart < b.apart - kWorse && a.t <= b.t + kTieS);
}

// Whether a pilot already evading picks its way out again, now that plane `threat` is the soonest
// danger, passing at `seen`, so two dangers close together don't keep it swapping between them.
// - The plane it's evading: only if that has turned into it, its pass coming more than kWorse
//   nearer than when it chose.
// - Another plane, while the one it's evading still comes within the zone (passing at `from`):
//   if that's clearly the graver danger; not if the one it's evading is; else only if the way
//   it's going never clears the new one (in what it looks ahead and the hold after).
// - Another plane, once the one it's evading no longer does (`from` null): unless the way it's
//   going both keeps it out of the new one's zone and clears it.
[[nodiscard]] bool pick_again(const Pilot& p, const World& world, const Rules& rules,
                              const Body& self, int threat, const Pass& seen, const Pass* from,
                              float look) noexcept {
    if (threat == p.dodge_from) {
        return seen.apart < p.dodge_apart - kWorse;
    }
    if (from != nullptr && graver(seen, *from)) {
        return true;
    }
    if (from != nullptr && graver(*from, seen)) {
        return false;
    }
    const Body& other = world.bodies[static_cast<std::size_t>(threat)];
    const Option keep = fly_escape(p.escape, rules, self, track_of(rules, other),
                                   zone_of(rules, self, other), {}, look, kNever);
    // (Only a strict test once it's free of the first: with both still coming, no one way may
    // get it fully clear of either, and a strict test would swap it from one to the other.)
    return keep.clear_s >= kNever || (from == nullptr && keep.apart < 1.0f);
}

// Evading collisions (design/flight.md, Enemies): if this plane's path and another's it keeps
// clear of (a player's, or one it could run into) will pass within the avoid zone in what it looks
// ahead (its share of avoid_s), it takes the best escape and keeps it until it has been clear for a
// moment (pick_again says when it chooses again). It still fires if it has a shot. True while it's
// evading. ai.avoid_u = 0 switches it off. (ai_parts::evade, below.)
bool evade_now(Pilot& p, const World& world, const Rules& rules, const Body& self,
               Wish& w) noexcept {
    p.dodge_s = std::max(0.0f, p.dodge_s - kTickSeconds);
    const float look = std::max(0.0f, rules.ai.avoid_s * p.skill.avoid_frac);
    const Track mine = track_of(rules, self);
    int threat = -1;
    Pass seen; // the soonest pass within a zone, with plane `threat`
    Pass from; // and the pass with the plane it's evading, if that's within it too
    bool from_seen = false;
    const std::size_t planes = rules.ai.avoid_u > 0.0f ? world.bodies.size() : 0; // 0: no evading
    for (std::size_t i = 0; i < planes; ++i) {
        const Body& o = world.bodies[i];
        const int j = static_cast<int>(i);
        if (j == p.body || o.outcome != Outcome::Flying) {
            continue;
        }
        const Zone zone = zone_of(rules, self, o);
        // Too far to meet in what it looks ahead, or a plane it needn't keep clear of.
        if (std::hypot(o.x - self.x, o.y - self.y) >
                (self.speed_u_s + o.speed_u_s) * look + zone.across ||
            !keeps_clear(world, rules, p.body, j)) {
            continue;
        }
        const Pass pass = closest(mine, track_of(rules, o), look, zone);
        if (pass.apart >= 1.0f) {
            continue;
        }
        if (j == p.dodge_from) {
            from = pass;
            from_seen = true;
        }
        if (threat < 0 || pass.t < seen.t) {
            threat = j;
            seen = pass;
        }
    }
    if (threat >= 0) {
        const bool going = p.dodge_s > 0.0f;
        if (!going ||
            pick_again(p, world, rules, self, threat, seen, from_seen ? &from : nullptr, look)) {
            p.escape = choose_escape(p, world, rules, self, threat, seen, look, going);
            p.dodge_from = threat;
            p.dodge_apart = seen.apart;
        }
        p.dodge_s = kDodgeS;
    }
    if (p.dodge_s <= 0.0f) {
        return false;
    }
    const Wish out = escape_wish(p.escape, self, rules.ai.escape_pitch_deg);
    w.heading = out.heading;
    w.pitch = out.pitch;
    w.slow = false;
    p.doing = Phase::Break;
    return true;
}

} // namespace

bool ai_parts::evade(Pilot& p, const World& world, const Rules& rules, const Body& self,
                     Wish& w) noexcept {
    return evade_now(p, world, rules, self, w);
}

namespace {

// Your base: the middle of the south edge, where raids make for.
constexpr float kBaseX = static_cast<float>(kMapWidthU) * 0.5f;
constexpr float kBaseY = 0.0f;

// The middle of a raid's bombers still flying, and their course. False if none are.
[[nodiscard]] bool formation_of(const World& world, int raid, float& x, float& y, float& z,
                                float& course) noexcept {
    int n = 0;
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    for (const Pilot& other : world.pilots) {
        const Body& o = world.bodies[static_cast<std::size_t>(other.body)];
        if (other.duty != Duty::Bomb || other.raid != raid || o.outcome != Outcome::Flying ||
            o.damage.going_down) {
            continue;
        }
        x += o.x;
        y += o.y;
        z += o.z;
        course = other.course_deg;
        ++n;
    }
    if (n == 0) {
        return false;
    }
    x /= static_cast<float>(n);
    y /= static_cast<float>(n);
    z /= static_cast<float>(n);
    return true;
}

} // namespace

// Another AI's plane close enough in front to be in the way of this one's rounds. (An escort's
// rounds pass through its own side.)
bool ai_parts::friend_in_line(const World& w, const Pilot& p, const Body& self,
                              float range) noexcept {
    if (p.friendly) {
        return false;
    }
    if (p.bot) {
        // A bot's rounds pass through the escort, and through its teammates unless Friendly Fire
        // lets weapons hit them (#361): then it holds fire with a teammate in line.
        if (!teammates_hit(w.match.rules)) {
            return false;
        }
        for (std::size_t s = 0; s < w.seats.size() && s < w.bodies.size(); ++s) {
            const Body& o = w.bodies[s];
            if (static_cast<int>(s) == p.body || w.seats[s].state != SeatState::Flying ||
                o.outcome != Outcome::Flying) {
                continue;
            }
            const float dx = o.x - self.x;
            const float dy = o.y - self.y;
            if (std::hypot(dx, dy) < range && std::abs(o.z - self.z) < 12.0f &&
                std::abs(wrap180(bearing(dx, dy) - self.heading_deg)) < 5.0f) {
                return true;
            }
        }
        return false;
    }
    for (const Pilot& other : w.pilots) {
        if (other.body == p.body || other.friendly) {
            continue;
        }
        const Body& o = w.bodies[static_cast<std::size_t>(other.body)];
        if (o.outcome != Outcome::Flying) {
            continue;
        }
        const float dx = o.x - self.x;
        const float dy = o.y - self.y;
        const float d = std::hypot(dx, dy);
        if (d < range && std::abs(o.z - self.z) < 12.0f &&
            std::abs(wrap180(bearing(dx, dy) - self.heading_deg)) < 5.0f) {
            return true;
        }
    }
    return false;
}

namespace {

[[nodiscard]] bool fighting_fit(const Body& b) noexcept {
    return b.outcome == Outcome::Flying && !b.damage.going_down;
}

// A bot gone neutral (#361 step 3C: its seat's new player took off): on its way home, and no
// enemy's target (owner).
[[nodiscard]] bool is_neutral_bot(const World& w, int body) noexcept {
    return std::any_of(w.pilots.begin(), w.pilots.end(),
                       [body](const Pilot& p) { return p.body == body && p.bot && p.leaving; });
}

// An enemy fighter's choice: you or an escort of yours, whichever is nearer.
[[nodiscard]] int nearest_foe(const World& w, const Body& self) noexcept {
    int pick = 0;
    float best = 1e12f;
    for (std::size_t i = 0; i < w.bodies.size(); ++i) {
        const Body& o = w.bodies[i];
        if (!fighting_fit(o) || team_of(w, static_cast<int>(i)) == Team::Enemy ||
            is_neutral_bot(w, static_cast<int>(i))) {
            continue;
        }
        const float d = std::hypot(o.x - self.x, o.y - self.y);
        if (d < best) {
            best = d;
            pick = static_cast<int>(i);
        }
    }
    return pick;
}

// A multiplayer enemy fighter's choice (design/multiplayer.md): the nearest of your escort while
// it's flying; otherwise the biggest threat, the player flying with the most kills this sortie,
// a tie picked at random but kept while its pick is still among the most. With nobody to hunt,
// as singleplayer.
[[nodiscard]] int pick_prey(const World& w, const Body& self, int current, bool well, Rng& rng) {
    int pick = -1;
    float best = 1e12f;
    for (const Pilot& p : w.pilots) {
        const Body& o = w.bodies[static_cast<std::size_t>(p.body)];
        // (A bot flying on off its seat isn't the escort: picked by the rules below, if at all.)
        if (!p.friendly || !fighting_fit(o) || p.bot) {
            continue;
        }
        const float d = std::hypot(o.x - self.x, o.y - self.y);
        if (d < best) {
            best = d;
            pick = p.body;
        }
    }
    if (pick >= 0) {
        return pick;
    }
    if (!well) {
        return nearest_foe(w, self); // a poor choice (Skill::choice): whoever is nearest
    }
    int most = -1;
    std::array<int, kMaxSeats> tied{};
    std::size_t ties = 0;
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        const Seat& seat = w.seats[static_cast<std::size_t>(s)];
        if (seat.state != SeatState::Flying ||
            !fighting_fit(w.bodies[static_cast<std::size_t>(s)])) {
            continue;
        }
        const int kills = seat.score.fighters + seat.score.bombers;
        if (kills > most) {
            most = kills;
            ties = 0;
        }
        if (kills == most) {
            tied[ties++] = s;
        }
    }
    if (ties == 0) {
        return nearest_foe(w, self);
    }
    for (std::size_t i = 0; i < ties; ++i) {
        if (tied[i] == current) {
            return current;
        }
    }
    return ties == 1 ? tied[0] : tied[rng.next_below(static_cast<std::uint32_t>(ties))];
}

// The player an escort covers: its ward while flying; in multiplayer, else the nearest player
// flying (or its ward still, with nobody flying).
[[nodiscard]] int ward_of(const World& w, const Pilot& p, const Body& self) noexcept {
    if (!seated(w)) {
        return p.ward;
    }
    if (fighting_fit(w.bodies[static_cast<std::size_t>(p.ward)])) {
        return p.ward;
    }
    int pick = p.ward;
    float best = 1e12f;
    for (int s = 0; s < static_cast<int>(w.seats.size()); ++s) {
        const Body& o = w.bodies[static_cast<std::size_t>(s)];
        if (w.seats[static_cast<std::size_t>(s)].state != SeatState::Flying || !fighting_fit(o)) {
            continue;
        }
        const float d = std::hypot(o.x - self.x, o.y - self.y);
        if (d < best) {
            best = d;
            pick = s;
        }
    }
    return pick;
}

// An escort's choice: the enemy plane nearest the player it covers, within `range`; -1 for none.
[[nodiscard]] int threat_to(const World& w, const Body& player, float range) noexcept {
    int pick = -1;
    float best = range;
    for (const Pilot& other : w.pilots) {
        const Body& o = w.bodies[static_cast<std::size_t>(other.body)];
        if (other.friendly || !fighting_fit(o)) {
            continue;
        }
        const float d = std::hypot(o.x - player.x, o.y - player.y);
        if (d < best) {
            best = d;
            pick = other.body;
        }
    }
    return pick;
}

} // namespace

Team team_of(const World& w, int body) noexcept {
    if (body < 0) {
        return Team::Enemy;
    }
    for (const Pilot& p : w.pilots) {
        if (p.body == body) {
            return p.friendly ? Team::Escort : Team::Enemy;
        }
    }
    return Team::Player;
}

bool spared(const World& w, int shooter, int body) noexcept {
    const Team from = team_of(w, shooter);
    const Team to = team_of(w, body);
    // Multiplayer, Friendly Fire None or Collisions Only: players' weapons pass through each
    // other.
    const bool teammates = seated(w) && !teammates_hit(w.match.rules) && from == Team::Player &&
                           to == Team::Player && shooter != body;
    return (from == Team::Escort && to != Team::Enemy) ||
           (from == Team::Player && to == Team::Escort) || teammates;
}

bool opposed(const World& w, int a, int b) noexcept {
    return (team_of(w, a) == Team::Enemy) != (team_of(w, b) == Team::Enemy);
}

bool can_collide(const World& w, const Rules& /*rules*/, int a, int b) noexcept {
    const Body& one = w.bodies[static_cast<std::size_t>(a)];
    const Body& two = w.bodies[static_cast<std::size_t>(b)];
    if (one.unhurt || two.unhurt) {
        return false;
    }
    const Team side_a = team_of(w, a);
    const Team side_b = team_of(w, b);
    // The game rules (design/bots_and_rules.md): Collisions covers enemies with each other and
    // with everything else, the SOS escort included; Friendly Fire covers teammates.
    const Collisions rule = w.match.rules.collisions;
    const bool enemy_a = side_a == Team::Enemy;
    const bool enemy_b = side_b == Team::Enemy;
    if (enemy_a && enemy_b) {
        return rule != Collisions::Off;
    }
    if (enemy_a || enemy_b) {
        return rule == Collisions::On;
    }
    if (seated(w) && side_a == Team::Player && side_b == Team::Player) {
        return teammates_collide(w.match.rules);
    }
    return side_a != Team::Escort && side_b != Team::Escort;
}

const char* style_name(Style s) noexcept {
    switch (s) {
    case Style::Turn:
        return "turn-fighter";
    case Style::DiveClimb:
        return "dive-and-climb";
    case Style::HeadOn:
        return "head-on";
    }
    return "?";
}

const char* phase_name(Phase p) noexcept {
    switch (p) {
    case Phase::Pursue:
        return "pursue";
    case Phase::Climb:
        return "climb";
    case Phase::Line:
        return "line up";
    case Phase::Attack:
        return "attack";
    case Phase::Extend:
        return "extend";
    case Phase::Break:
        return "break";
    case Phase::Recover:
        return "pull up";
    case Phase::Return:
        return "turn back";
    case Phase::Course:
        return "on course";
    case Phase::Guard:
        return "guard";
    case Phase::Douse:
        return "douse fire";
    case Phase::Defend:
        return "defend";
    }
    return "?";
}

Skill skill_of(const AiParams& p, int wave) noexcept {
    const auto steps = static_cast<float>(std::max(0, wave - 1));
    return {std::max(p.aim_error_best_deg, p.aim_error_first_deg - p.aim_error_step_deg * steps),
            std::max(p.reaction_best_s, p.reaction_first_s - p.reaction_step_s * steps),
            std::min(p.avoid_best_frac, p.avoid_first_frac + p.avoid_step_frac * steps)};
}

Skill gunner_skill(const AiParams& p) noexcept {
    return {(p.aim_error_first_deg + p.aim_error_best_deg) * 0.5f,
            (p.reaction_first_s + p.reaction_best_s) * 0.5f};
}

Pilot new_pilot(int body, Style style, Skill skill, Rng& rng) noexcept {
    Pilot p;
    p.body = body;
    p.style = style;
    p.skill = skill;
    p.phase = style == Style::Turn        ? Phase::Pursue
              : style == Style::DiveClimb ? Phase::Climb
                                          : Phase::Line;
    p.doing = p.phase;
    p.side = rng.next_below(2) == 0 ? -1.0f : 1.0f;
    p.picks_well = rng.next_float() < skill.choice;
    return p;
}

namespace {

// A bot with nobody to hunt or guard (#361 step 3): circling over (x, y) at height z. (What comes
// near it, its orders send it after: order_for, core/bot_ai.cpp, #375.)
InputCommand circle_over(Pilot& p, float x, float y, float z, const World& world,
                         const Rules& rules) noexcept {
    InputCommand c;
    const Body& self = world.bodies[static_cast<std::size_t>(p.body)];
    if (!fighting_fit(self)) {
        return c;
    }
    const PlaneRules& plane = plane_of(rules, self);
    const AiParams& a = rules.ai;
    // From afar it flies to the point; nearer, round it (bots.circle_round_u).
    const float dx = x - self.x;
    const float dy = y - self.y;
    Wish w{std::hypot(dx, dy) > rules.bots.circle_round_u ? bearing(dx, dy)
                                                          : self.heading_deg + 30.0f,
           climb_pitch(z - self.z), false, false};
    if (on_fire(self)) { // as any fighter: a dive to blow it out
        w = Wish{self.heading_deg, -plane.flight.pitch_limit_deg, false, false};
        p.doing = Phase::Douse;
    } else {
        p.doing = Phase::Guard;
    }
    const bool evading = evade(p, world, rules, self, w);
    keep_flying(p, self, plane, a, w);
    steer(c, w, self, plane.flight,
          evading || p.doing == Phase::Douse
              ? to_axis(1.0f)
              : throttle_for(self.speed_u_s, plane.flight.max_level_u_s * rules.bots.circle_speed));
    return c;
}

} // namespace

InputCommand ai_command(Pilot& p, const World& world, const Rules& rules, Rng& rng) noexcept {
    InputCommand c;
    const Body& self = world.bodies[static_cast<std::size_t>(p.body)];
    if (self.outcome != Outcome::Flying || self.damage.going_down) {
        return c;
    }
    // A bot flying on off its seat with nobody to hunt or guard (its orders' own body as its
    // target, fly_bots; #361 step 3C): over the base, as a seat's bot with no player flying.
    if (p.bot && p.duty == Duty::Hunt && p.target == p.body) {
        return circle_over(p, static_cast<float>(kMapWidthU) * 0.5f, rules.bots.base_circle_u,
                           world.match.mid_z, world, rules);
    }
    // A bot after an enemy flies the fight as a player would (#375, core/bot_fight.hpp).
    if (p.bot && p.duty == Duty::Hunt) {
        return bot_fight(p, world, rules, rng);
    }
    // Who it's after: an enemy fighter picks again when it next looks; your escort goes for
    // whatever threatens you.
    int threat = -1;
    const int ward = p.duty == Duty::Cover ? ward_of(world, p, self) : 0;
    if (p.duty == Duty::Cover) {
        // (A bot keeps by the one it guards: what it fights, its orders send it after as a Hunt,
        // order_for, #375; out of rounds, nothing, #361.)
        threat = p.bot ? -1
                       : threat_to(world, world.bodies[static_cast<std::size_t>(ward)],
                                   rules.base.cover_range_u);
        p.target = threat >= 0 ? threat : ward;
    } else if (!p.bot && p.duty != Duty::Bomb && p.duty != Duty::Attack &&
               p.look_s <= kTickSeconds) {
        // (A bot's target is its orders', bot_command.)
        p.target = seated(world) ? pick_prey(world, self, p.target, p.picks_well, rng)
                                 : nearest_foe(world, self);
    }
    const Body& target = world.bodies[static_cast<std::size_t>(p.target)];
    const PlaneRules& plane = plane_of(rules, self);
    const AiParams& a = rules.ai;
    const bool hunting = target.outcome == Outcome::Flying;
    const auto command = [&](const Wish& w, std::int8_t throttle) {
        steer(c, w, self, plane.flight, throttle);
    };

    // A fighter on fire breaks off and dives to blow it out (design/damage.md); bombers can't.
    // Fighters and escorts evade collisions whatever they're doing; bombers hold their course.
    if (p.duty != Duty::Bomb && on_fire(self)) {
        Wish w{self.heading_deg, -plane.flight.pitch_limit_deg, false, false};
        p.doing = Phase::Douse;
        evade(p, world, rules, self, w);
        keep_flying(p, self, plane, a, w); // not into the ground
        command(w, to_axis(1.0f));
        return c;
    }

    // Your escort: home when it's time, else on station by you until there's something to fight.
    if (p.duty == Duty::Cover) {
        if (p.leaving) {
            Wish w{180.0f, 0.0f, false, false};
            p.doing = Phase::Return;
            evade(p, world, rules, self, w);
            keep_flying(p, self, plane, a, w);
            command(w, to_axis(1.0f));
            return c;
        }
        if (threat < 0) {
            const Body& me = world.bodies[static_cast<std::size_t>(ward)];
            const float h = me.heading_deg * kToRad;
            // Never past the edges: you fly home over the south one, your escort doesn't.
            const float inside = a.edge_margin_u;
            const float tx =
                std::clamp(me.x + std::sin(h) * p.station_ahead_u + std::cos(h) * p.station_right_u,
                           inside, static_cast<float>(kMapWidthU) - inside);
            const float ty =
                std::clamp(me.y + std::cos(h) * p.station_ahead_u - std::sin(h) * p.station_right_u,
                           inside, static_cast<float>(kMapDepthU) - inside);
            const float dx = tx - self.x;
            const float dy = ty - self.y;
            const float along = dx * std::sin(h) + dy * std::cos(h);
            const float want = along > 20.0f    ? plane.flight.max_level_u_s
                               : along < -20.0f ? me.speed_u_s * 0.8f
                                                : me.speed_u_s;
            Wish w{std::hypot(dx, dy) > 100.0f ? bearing(dx, dy) : me.heading_deg,
                   climb_pitch(me.z + kGuardAboveU - self.z), false, false};
            p.doing = Phase::Guard;
            const bool evading = evade(p, world, rules, self, w);
            keep_flying(p, self, plane, a, w);
            command(w, evading ? to_axis(1.0f) : throttle_for(self.speed_u_s, want));
            return c;
        }
    }

    // An attack plane makes for your base as a raiding bomber does, at its run speed, climbing or
    // diving to its run height on the way, until provoked (provoke_attackers); it keeps clear of
    // the other enemies. A climb eases off rather than slow it below attack_climb_floor of its
    // run speed.
    if (p.duty == Duty::Attack) {
        float pitch = std::clamp(climb_pitch(p.height_u - self.z), -15.0f, 15.0f);
        if (pitch > 0.0f && p.cruise_u_s > 0.0f) {
            const AiParams& ai = rules.ai;
            pitch *= std::clamp((self.speed_u_s - p.cruise_u_s * ai.attack_climb_floor) /
                                    std::max(0.01f, p.cruise_u_s * ai.attack_climb_ease),
                                0.0f, 1.0f);
        }
        Wish w{bearing(kBaseX - self.x, kBaseY - self.y), pitch, false, false};
        p.doing = Phase::Course;
        evade(p, world, rules, self, w);
        keep_flying(p, self, plane, a, w);
        command(w, throttle_for(self.speed_u_s, p.cruise_u_s));
        return c;
    }
    // A bomber holds its course, height and speed whatever happens (design/flight.md, Bombers).
    if (p.duty == Duty::Bomb) {
        Wish w{p.course_deg, std::clamp(climb_pitch(p.height_u - self.z), -15.0f, 15.0f), false,
               false};
        p.doing = Phase::Course;
        keep_flying(p, self, plane, a, w);
        command(w, throttle_for(self.speed_u_s, p.cruise_u_s));
        return c;
    }
    // An escort keeps its station by its bombers until you come near them.
    if (p.duty == Duty::Escort) {
        float fx = 0.0f;
        float fy = 0.0f;
        float fz = 0.0f;
        float course = 180.0f;
        if (!formation_of(world, p.raid, fx, fy, fz, course)) {
            p.duty = Duty::Hunt; // nothing left to guard
        } else {
            const float away = hunting ? std::hypot(target.x - fx, target.y - fy) : 1e9f;
            p.engaged = p.engaged ? away <= a.escort_return_u : away < a.escort_break_u;
            if (!p.engaged) {
                const float h = course * kToRad;
                const float tx =
                    fx + std::sin(h) * p.station_ahead_u + std::cos(h) * p.station_right_u;
                const float ty =
                    fy + std::cos(h) * p.station_ahead_u - std::sin(h) * p.station_right_u;
                const float dx = tx - self.x;
                const float dy = ty - self.y;
                const float along = dx * std::sin(h) + dy * std::cos(h);
                const float want = along > 20.0f    ? plane.flight.max_level_u_s
                                   : along < -20.0f ? p.cruise_u_s * 0.8f
                                                    : p.cruise_u_s;
                Wish w{std::hypot(dx, dy) > 100.0f ? bearing(dx, dy) : course,
                       climb_pitch(fz + kGuardAboveU - self.z), false, false};
                p.doing = Phase::Guard;
                const bool evading = evade(p, world, rules, self, w);
                keep_flying(p, self, plane, a, w);
                command(w, evading ? to_axis(1.0f) : throttle_for(self.speed_u_s, want));
                return c;
            }
        }
    }

    // A look at the target now and then; between looks, it's where it was heading.
    p.phase_s -= kTickSeconds;
    watch(p, rules, target, rng);
    const float tx = p.seen_x + p.seen_vx * p.seen_age_s;
    const float ty = p.seen_y + p.seen_vy * p.seen_age_s;
    const float tz = p.seen_z + p.seen_vz * p.seen_age_s;
    const float d = std::hypot(tx - self.x, ty - self.y);
    const float dz = tz - self.z;

    // Lead: where the target will be when a round gets there.
    const float round_speed =
        (plane.gun_count > 0
             ? rules.weapon.calibres[static_cast<std::size_t>(plane.guns[0].calibre)].speed_u_s
             : 360.0f) +
        self.speed_u_s;
    const float flight_s = d / round_speed;
    const float lx = tx + p.seen_vx * flight_s;
    const float ly = ty + p.seen_vy * flight_s;
    const float lz = tz + p.seen_vz * flight_s;
    const float ld = std::max(1.0f, std::hypot(lx - self.x, ly - self.y));
    const float to_lead = bearing(lx - self.x, ly - self.y);
    const float aim_heading = to_lead + p.aim_off_deg;
    const float aim_pitch = std::atan2(lz - self.z, ld) * kToDeg + p.aim_off_pitch_deg;
    const float nose_off = std::abs(wrap180(to_lead - self.heading_deg));

    Wish w{self.heading_deg, 0.0f, false, false};

    // Gone past each other: the target is behind, near, and not pointing this way (a plane on this
    // one's tail is to be turned against, not flown away from).
    const bool chased =
        std::abs(wrap180(bearing(self.x - tx, self.y - ty) - target.heading_deg)) < 60.0f;
    const bool passed = nose_off > 110.0f && d < 200.0f && !chased;
    const bool close = d < a.dogfight_u;
    // Once a fight is joined there's no climbing away to set up again: that walks it up the sky.
    p.fighting = close || (p.fighting && d < a.dogfight_u * kPartedAt);
    // A pilot presses its attack only so long (its skill's press_s), then flies clear for a while.
    p.press_s = close && p.clear_s <= 0.0f ? p.press_s + kTickSeconds : 0.0f;
    p.clear_s = std::max(0.0f, p.clear_s - kTickSeconds);
    if (hunting && p.press_s > p.skill.press_s) {
        p.clear_s = rules.skill.clear_s;
    }
    bool tracking = false; // its nose on the lead, turning with it (Skill::track)
    // An attack ends after a pass, or if it never closes.
    const auto attack_over = [&] { return passed || (p.phase_s <= 0.0f && !close); };
    const auto attack = [&] {
        p.phase = Phase::Attack;
        p.phase_s = kAttackS;
        p.set_up = false;
    };

    if (!hunting) {
        w.heading = self.heading_deg + 30.0f; // circle
    } else if (p.clear_s > 0.0f) {
        p.phase = Phase::Extend; // breaking off: straight on, and its style's own step after
        p.phase_s = 0.0f;
    } else if (p.style == Style::Turn) {
        p.phase = Phase::Pursue;
        // How far off its tail this plane is: aim behind it until it's there.
        const float off_tail =
            std::abs(wrap180(bearing(self.x - tx, self.y - ty) - (target.heading_deg + 180.0f)));
        if (off_tail > 70.0f && d > 60.0f) {
            const float h = target.heading_deg * kToRad;
            w.heading =
                bearing(tx - std::sin(h) * 90.0f - self.x, ty - std::cos(h) * 90.0f - self.y);
        } else {
            w.heading = aim_heading;
            tracking = d < a.fire_range_u;
        }
        w.pitch = d < a.fire_range_u && std::abs(dz) < 40.0f ? aim_pitch : climb_pitch(dz);
        w.shoot = true;
        w.slow = off_tail < 60.0f && d < p.skill.ease_u &&
                 self.speed_u_s > target.speed_u_s + std::max(0.0f, d - 70.0f) * 0.3f;
    } else if (p.style == Style::DiveClimb) {
        if (p.phase == Phase::Climb) {
            // From a distance, climb toward the target to a height fixed now, then dive on it.
            if (!p.set_up) {
                p.set_up = true;
                p.phase_s = a.climb_max_s;
                p.climb_to_u = std::min(plane.flight.ceiling_u - 10.0f, tz + a.dive_height_u);
            }
            w.heading = aim_heading;
            w.pitch = climb_pitch(p.climb_to_u - self.z);
            w.shoot = true;
            if (p.fighting || p.phase_s <= 0.0f || (self.z >= p.climb_to_u - 15.0f && d < 450.0f)) {
                attack();
            }
        } else if (p.phase == Phase::Attack) {
            w.heading = aim_heading;
            w.pitch = aim_pitch;
            w.shoot = true;
            if (attack_over()) {
                p.phase = Phase::Extend;
                p.phase_s = a.extend_s;
            }
        } else {
            p.phase = Phase::Extend;
            w.pitch = 0.0f;
            w.shoot = true;
            if (p.phase_s <= 0.0f) {
                p.phase = Phase::Climb;
            }
        }
    } else { // head-on
        if (p.phase == Phase::Line) {
            if (!p.set_up) {
                p.set_up = true;
                p.phase_s = a.climb_max_s;
            }
            const float h = target.heading_deg * kToRad;
            const float ax = tx + std::sin(h) * a.head_on_run_u;
            const float ay = ty + std::cos(h) * a.head_on_run_u;
            w.heading = bearing(ax - self.x, ay - self.y);
            w.pitch = climb_pitch(dz);
            w.shoot = true;
            const float off_nose =
                std::abs(wrap180(bearing(self.x - tx, self.y - ty) - target.heading_deg));
            if (p.fighting || p.phase_s <= 0.0f ||
                (off_nose < 35.0f && d > 150.0f && d < a.head_on_run_u * 1.3f) ||
                std::hypot(ax - self.x, ay - self.y) < 80.0f) {
                attack();
            }
        } else if (p.phase == Phase::Attack) {
            w.heading = aim_heading;
            w.pitch = d < a.fire_range_u ? aim_pitch : climb_pitch(dz);
            w.shoot = true;
            if (attack_over()) {
                p.phase = Phase::Extend;
                p.phase_s = a.extend_s;
            }
        } else {
            p.phase = Phase::Extend;
            w.pitch = 0.0f;
            w.shoot = true;
            if (p.phase_s <= 0.0f) {
                p.phase = Phase::Line;
            }
        }
    }
    p.doing = p.phase;

    // Stay inside the battle area.
    const auto width = static_cast<float>(kMapWidthU);
    const auto depth = static_cast<float>(kMapDepthU);
    if (self.x < a.edge_margin_u || self.x > width - a.edge_margin_u || self.y < a.edge_margin_u ||
        self.y > depth - a.edge_margin_u) {
        w.heading = bearing(width * 0.5f - self.x, depth * 0.5f - self.y);
        w.shoot = false;
        p.doing = Phase::Return;
    }

    // Out of the way of any plane it could run into, still shooting if it has a shot (a brief
    // evasion wins over turning back from the edge, which waits for it).
    const bool evading = evade(p, world, rules, self, w);

    // Never into the ground or a stall.
    keep_flying(p, self, plane, a, w);
    command(w, to_axis(w.slow ? -1.0f : 1.0f));
    if (tracking && !evading && p.doing == p.phase && p.skill.track > 0.0f) {
        turn_with(c, p, w, self, plane.flight, lx, ly, flight_s);
    }
    if (!evading && p.doing != Phase::Return) {
        turn_by_skill(c, p.skill);
    }
    // It fires close and nose on, by its own aim, however far off that is; reading its shot right
    // (by its skill), only when a round would hit.
    const float cone = p.friendly ? a.fire_cone_deg : rules.skill.enemy_cone_deg;
    const bool lined_up = std::abs(wrap180(aim_heading - self.heading_deg)) < cone &&
                          std::abs(aim_pitch - self.pitch_deg) < cone;
    c.guns =
        !p.hold_fire && w.shoot && hunting && d < a.fire_range_u &&
        (p.reads_shot ? aim_on(rules, self, target, enemy_height_rule(world.match.rules)).on_target
                      : lined_up) &&
        !friend_in_line(world, p, self, d);
    c.cannons = c.guns; // pilots fire everything together
    return c;
}

InputCommand bot_command(Pilot& p, const BotOrder& o, const World& world, const Rules& rules,
                         Rng& rng) noexcept {
    p.bot = true;
    p.friendly = false;    // (its plane is a teammate's by having no pilot in World::pilots)
    p.style = Style::Turn; // every bot turn-fights, as the escort does (owner, 2026-12-16)
    p.leaving = o.what == BotDo::Home;
    if (o.what != BotDo::Hunt || o.body != p.break_from) {
        p.break_s = 0.0f; // a break is from one enemy, in a fight with it (#375)
    }
    switch (o.what) {
    case BotDo::Home: // the escort's way home: due south, over the edge (a landing, for a seat)
        p.duty = Duty::Cover;
        p.ward = p.body;
        return ai_command(p, world, rules, rng);
    case BotDo::Guard:
        p.duty = Duty::Cover;
        p.ward = o.body;
        return ai_command(p, world, rules, rng);
    case BotDo::Hunt:
        if (p.duty != Duty::Hunt || p.target != o.body) {
            new_target(p);
        }
        p.duty = Duty::Hunt;
        p.target = o.body;
        return ai_command(p, world, rules, rng);
    case BotDo::Circle:       // over a point (the base, with no player flying)
        p.duty = Duty::Cover; // (on nobody's wing: a Hunt order after it takes a fresh look)
        p.ward = p.body;
        break;
    }
    return circle_over(p, o.x, o.y, o.z, world, rules);
}

bool neutral_bot(const World& w, int body) noexcept {
    return is_neutral_bot(w, body);
}

void provoke_attackers(World& w, const Rules& rules) noexcept {
    for (Pilot& p : w.pilots) {
        const Body& self = w.bodies[static_cast<std::size_t>(p.body)];
        if (p.duty != Duty::Attack || !in_the_fight(self)) {
            continue; // one already over your base has reached it
        }
        bool provoked = false;
        // Hit this tick by a player's or an escort's round (a bomb's blast doesn't count).
        for (const Event& e : w.events) {
            if (e.kind == EventKind::RoundHitPlane && e.who == p.body && e.by >= 0 &&
                team_of(w, e.by) != Team::Enemy) {
                provoked = true;
                break;
            }
        }
        // Or a player or escort close by (not a neutral bot on its way home, #361 step 3C).
        for (std::size_t i = 0; i < w.bodies.size() && !provoked; ++i) {
            const Body& o = w.bodies[i];
            provoked = in_the_fight(o) && team_of(w, static_cast<int>(i)) != Team::Enemy &&
                       !is_neutral_bot(w, static_cast<int>(i)) &&
                       std::hypot(o.x - self.x, o.y - self.y) < rules.ai.attack_break_u;
        }
        if (provoked) {
            p.duty = Duty::Hunt; // for good: it fights to the end
            p.look_s = 0.0f;     // and looks for its target at once
        }
    }
}

} // namespace wof
