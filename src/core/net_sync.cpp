#include "core/net_sync.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

namespace wof {
namespace {

// Caps on a message's lists, so a bad one can't ask for the earth.
constexpr std::uint32_t kMaxBodies = 4096;
constexpr std::uint32_t kMaxShots = 8192; // rounds or bombs
constexpr std::uint32_t kMaxEvents = 8192;
constexpr std::uint32_t kMaxFlakGuns = 1024;

// Whole numbers that may be negative, as their bits.
void put_int(ByteWriter& w, int v) {
    w.u32(static_cast<std::uint32_t>(v));
}
int get_int(ByteReader& r) {
    return static_cast<int>(r.u32());
}

// A float to a step's whole number of steps, held in 16 bits (signed or not), and back.
std::uint16_t to_u16(float v, float per) {
    const float s = std::round(v * per);
    return static_cast<std::uint16_t>(std::clamp(s, 0.0f, 65535.0f));
}
std::int16_t to_i16(float v, float per) {
    const float s = std::round(v * per);
    return static_cast<std::int16_t>(std::clamp(s, -32768.0f, 32767.0f));
}
float from_u16(std::uint16_t v, float per) {
    return static_cast<float>(v) / per;
}
float from_i16(std::int16_t v, float per) {
    return static_cast<float>(v) / per;
}
void put_i16(ByteWriter& w, std::int16_t v) {
    w.u16(static_cast<std::uint16_t>(v));
}
std::int16_t get_i16(ByteReader& r) {
    return static_cast<std::int16_t>(r.u16());
}

// An enum's byte, failing the reader if it's past the enum's last value.
template <typename E> E get_enum(ByteReader& r, E last) {
    const std::uint8_t v = r.u8();
    if (v > static_cast<std::uint8_t>(last)) {
        r.fail();
        return E{};
    }
    return static_cast<E>(v);
}
template <typename E> void put_enum(ByteWriter& w, E e) {
    w.u8(static_cast<std::uint8_t>(e));
}

// Bools, up to 8 to a byte.
std::uint8_t pack(std::initializer_list<bool> bits) {
    std::uint8_t v = 0;
    unsigned i = 0;
    for (const bool b : bits) {
        v = static_cast<std::uint8_t>(v | (b ? 1u << i : 0u));
        ++i;
    }
    return v;
}
bool bit(std::uint8_t v, unsigned i) {
    return ((v >> i) & 1u) != 0;
}

PlaneId get_type(ByteReader& r) {
    const std::uint8_t t = r.u8();
    if (t >= kPlaneTypes) {
        r.fail();
        return PlaneId{};
    }
    return static_cast<PlaneId>(t);
}

// Angles in snapshots: a compass heading in 1/65536ths of a turn, anything signed to 1/100 degree.
constexpr float kHeadingSteps = 65536.0f / 360.0f;
constexpr float kAngle = 100.0f;
constexpr float kHealth = 8.0f; // hit points
constexpr float kSpeed = 8.0f;  // u/s
constexpr float kTime = 20.0f;  // seconds, for fire and falls

std::uint16_t heading_bits(float deg) {
    const float s = std::round(deg * kHeadingSteps);
    return static_cast<std::uint16_t>(static_cast<std::uint32_t>(std::max(s, 0.0f)) & 0xffffu);
}
float heading_of(std::uint16_t v) {
    return static_cast<float>(v) / kHeadingSteps;
}

// --- Other planes -----------------------------------------------------------------------------

void write_view(ByteWriter& w, const OtherBody& o) {
    const Body& b = o.body;
    const Damage& d = b.damage;
    w.u16(o.index);
    w.u8(b.type);
    put_enum(w, b.look);
    w.i8(b.fit);
    w.u8(pack({b.enemy, b.engine_on, b.stalled, d.going_down, d.burning[0], d.burning[1], d.burned,
               d.rammed}));
    w.u8(pack({o.pilot.has, o.pilot.friendly, o.pilot.leaving}));
    put_enum(w, o.pilot.duty);
    w.f32(b.x);
    w.f32(b.y);
    w.f32(b.z);
    w.u16(heading_bits(b.heading_deg));
    put_i16(w, to_i16(b.pitch_deg, kAngle));
    put_i16(w, to_i16(b.bank_deg, kAngle));
    w.u16(to_u16(b.speed_u_s, kSpeed));
    w.u8(static_cast<std::uint8_t>(std::lround(std::clamp(b.throttle, 0.0f, 1.0f) * 255.0f)));
    put_enum(w, b.outcome);
    for (const float hp : {d.engine, d.engine2, d.left_wing, d.right_wing, d.fuselage, d.tail}) {
        w.u16(to_u16(hp, kHealth));
    }
    w.u8(static_cast<std::uint8_t>(std::clamp(d.engines, 0, 255)));
    w.u8(static_cast<std::uint8_t>(std::clamp(d.wounds, 0, 255)));
    put_enum(w, d.fall);
    put_enum(w, d.stopped);
    put_enum(w, d.cause);
    put_i16(w, to_i16(d.spin, kAngle));
    w.u16(heading_bits(d.course_deg));
    put_i16(w, to_i16(d.dive_deg, kAngle));
    put_i16(w, to_i16(d.nose_deg, kAngle));
    w.u16(to_u16(d.fall_s, kTime));
    for (std::size_t e = 0; e < 2; ++e) {
        w.u16(to_u16(d.burn_s[e], kTime));
        w.u16(to_u16(d.charred_s[e], kTime));
    }
}

OtherBody read_view(ByteReader& r) {
    OtherBody o;
    Body& b = o.body;
    Damage& d = b.damage;
    o.index = r.u16();
    b.type = static_cast<std::uint8_t>(get_type(r));
    b.look = get_enum(r, Look::Tour);
    b.fit = r.i8();
    const std::uint8_t flags = r.u8();
    b.enemy = bit(flags, 0);
    b.engine_on = bit(flags, 1);
    b.stalled = bit(flags, 2);
    d.going_down = bit(flags, 3);
    d.burning = {bit(flags, 4), bit(flags, 5)};
    d.burned = bit(flags, 6);
    d.rammed = bit(flags, 7);
    const std::uint8_t pilot = r.u8();
    o.pilot.has = bit(pilot, 0);
    o.pilot.friendly = bit(pilot, 1);
    o.pilot.leaving = bit(pilot, 2);
    o.pilot.duty = get_enum(r, Duty::Attack);
    b.x = r.f32();
    b.y = r.f32();
    b.z = r.f32();
    b.heading_deg = heading_of(r.u16());
    b.pitch_deg = from_i16(get_i16(r), kAngle);
    b.bank_deg = from_i16(get_i16(r), kAngle);
    b.speed_u_s = from_u16(r.u16(), kSpeed);
    b.throttle = static_cast<float>(r.u8()) / 255.0f;
    b.outcome = get_enum(r, Outcome::PilotKilled);
    for (float* hp : {&d.engine, &d.engine2, &d.left_wing, &d.right_wing, &d.fuselage, &d.tail}) {
        *hp = from_u16(r.u16(), kHealth);
    }
    d.engines = r.u8();
    d.wounds = r.u8();
    d.fall = get_enum(r, Fall::Tail);
    d.stopped = get_enum(r, EngineStop::BurnedOut);
    d.cause = get_enum(r, Outcome::PilotKilled);
    d.spin = from_i16(get_i16(r), kAngle);
    d.course_deg = heading_of(r.u16());
    d.dive_deg = from_i16(get_i16(r), kAngle);
    d.nose_deg = from_i16(get_i16(r), kAngle);
    d.fall_s = from_u16(r.u16(), kTime);
    for (std::size_t e = 0; e < 2; ++e) {
        d.burn_s[e] = from_u16(r.u16(), kTime);
        d.charred_s[e] = from_u16(r.u16(), kTime);
    }
    return o;
}

// --- Seats and the battle's state -------------------------------------------------------------

void write_seat(ByteWriter& w, const Seat& s) {
    put_enum(w, s.state);
    w.f32(s.timer_s);
    put_enum(w, s.aim);
    w.u8(pack({s.sos_landing, s.go_now, s.leaving, s.score.earns, s.last.banked, s.last.sos}));
    put_int(w, s.score.fighters);
    put_int(w, s.score.bombers);
    put_int(w, s.score.guns);
    put_int(w, s.score.points);
    put_int(w, s.score.chain);
    w.f32(s.score.chain_s);
    put_int(w, s.score.waves);
    put_int(w, s.tally.fighters);
    put_int(w, s.tally.bombers);
    put_int(w, s.tally.landings);
    put_int(w, s.tally.banked);
    put_int(w, s.last.points);
    put_enum(w, s.last.tier);
    w.f32(s.last.tier_share);
    w.f32(s.last.wave_share);
    put_int(w, s.last.total);
    put_int(w, s.deaths);
    put_int(w, s.teamkills);
}

Seat read_seat(ByteReader& r) {
    Seat s;
    s.state = get_enum(r, SeatState::Down);
    s.timer_s = r.f32();
    s.aim = get_enum(r, HeightRule::AutoAim);
    const std::uint8_t flags = r.u8();
    s.sos_landing = bit(flags, 0);
    s.go_now = bit(flags, 1);
    s.leaving = bit(flags, 2);
    s.score.earns = bit(flags, 3);
    s.last.banked = bit(flags, 4);
    s.last.sos = bit(flags, 5);
    s.score.fighters = get_int(r);
    s.score.bombers = get_int(r);
    s.score.guns = get_int(r);
    s.score.points = get_int(r);
    s.score.chain = get_int(r);
    s.score.chain_s = r.f32();
    s.score.waves = get_int(r);
    s.tally.fighters = get_int(r);
    s.tally.bombers = get_int(r);
    s.tally.landings = get_int(r);
    s.tally.banked = get_int(r);
    s.last.points = get_int(r);
    s.last.tier = get_enum(r, DamageTier::Beyond);
    s.last.tier_share = r.f32();
    s.last.wave_share = r.f32();
    s.last.total = get_int(r);
    s.deaths = get_int(r);
    s.teamkills = get_int(r);
    return s;
}

void write_state(ByteWriter& w, const WaveState& v, const BaseState& b, const Match& m) {
    w.u8(pack({v.enabled, v.cleared, b.sos_used, b.sos_open, b.escort_waiting, m.friendly_fire,
               m.teamkill_penalty, m.enemy_collisions}));
    w.u8(pack({m.over}));
    put_enum(w, v.enemy);
    put_int(w, v.next);
    w.f32(v.timer_s);
    w.f32(v.since_s);
    put_int(w, v.current);
    put_int(w, v.waiting);
    put_int(w, v.kills);
    put_int(w, v.raids);
    put_int(w, v.through);
    w.f32(b.closed_s);
    w.f32(b.escort_in_s);
    w.f32(b.escort_leave_s);
    put_int(w, m.sos.caller);
    w.f32(m.sos.timer_s);
    w.u32(m.sos.confirmed);
    put_int(w, m.sos_caller);
    put_int(w, m.escort_pot);
    w.f32(m.mid_x);
    w.f32(m.mid_y);
    w.f32(m.mid_z);
}

void read_state(ByteReader& r, WaveState& v, BaseState& b, Match& m) {
    const std::uint8_t f = r.u8();
    v.enabled = bit(f, 0);
    v.cleared = bit(f, 1);
    b.sos_used = bit(f, 2);
    b.sos_open = bit(f, 3);
    b.escort_waiting = bit(f, 4);
    m.friendly_fire = bit(f, 5);
    m.teamkill_penalty = bit(f, 6);
    m.enemy_collisions = bit(f, 7);
    m.over = bit(r.u8(), 0);
    v.enemy = get_enum(r, Nation::USSR);
    v.next = get_int(r);
    v.timer_s = r.f32();
    v.since_s = r.f32();
    v.current = get_int(r);
    v.waiting = get_int(r);
    v.kills = get_int(r);
    v.raids = get_int(r);
    v.through = get_int(r);
    b.closed_s = r.f32();
    b.escort_in_s = r.f32();
    b.escort_leave_s = r.f32();
    m.sos.caller = get_int(r);
    m.sos.timer_s = r.f32();
    m.sos.confirmed = r.u32();
    m.sos_caller = get_int(r);
    m.escort_pot = get_int(r);
    m.mid_x = r.f32();
    m.mid_y = r.f32();
    m.mid_z = r.f32();
}

// --- Rounds, bombs and events -----------------------------------------------------------------

// What a player's game needs of a round to draw it: no damage (hits are the host's).
void write_round(ByteWriter& w, const Round& o) {
    w.f32(o.x);
    w.f32(o.y);
    w.f32(o.z);
    w.f32(o.vx);
    w.f32(o.vy);
    w.f32(o.vz);
    // Its life to the millisecond, rounded down: it never outlives the host's round.
    w.u16(static_cast<std::uint16_t>(std::clamp(std::floor(o.life_s * 1000.0f), 0.0f, 65535.0f)));
    put_i16(w, static_cast<std::int16_t>(std::clamp(o.owner, -32768, 32767)));
    w.u8(pack({o.tracer, o.gunner}));
    put_i16(w, to_i16(o.lift_u, kAngle));
    put_i16(w, to_i16(o.drawn_dx_u, kAngle));
    put_i16(w, to_i16(o.drawn_dy_u, kAngle));
    w.u32(o.born);
}

Round read_round(ByteReader& r) {
    Round o;
    o.x = r.f32();
    o.y = r.f32();
    o.z = r.f32();
    o.vx = r.f32();
    o.vy = r.f32();
    o.vz = r.f32();
    o.life_s = from_u16(r.u16(), 1000.0f);
    o.owner = get_i16(r);
    const std::uint8_t f = r.u8();
    o.tracer = bit(f, 0);
    o.gunner = bit(f, 1);
    o.lift_u = from_i16(get_i16(r), kAngle);
    o.drawn_dx_u = from_i16(get_i16(r), kAngle);
    o.drawn_dy_u = from_i16(get_i16(r), kAngle);
    o.born = r.u32();
    return o;
}

void write_bomb(ByteWriter& w, const Bomb& m) {
    w.f32(m.x);
    w.f32(m.y);
    w.f32(m.z);
    w.f32(m.vx);
    w.f32(m.vy);
    w.f32(m.vz);
    put_i16(w, static_cast<std::int16_t>(std::clamp(m.owner, -32768, 32767)));
    w.f32(m.radius_u);
    w.u32(m.born);
}

Bomb read_bomb(ByteReader& r) {
    Bomb m;
    m.x = r.f32();
    m.y = r.f32();
    m.z = r.f32();
    m.vx = r.f32();
    m.vy = r.f32();
    m.vz = r.f32();
    m.owner = get_i16(r);
    m.radius_u = r.f32();
    m.born = r.u32();
    return m;
}

void write_event(ByteWriter& w, const Event& e) {
    put_enum(w, e.kind);
    put_int(w, e.who);
    put_int(w, e.by);
    w.f32(e.x);
    w.f32(e.y);
    w.f32(e.z);
    w.f32(e.damage);
    w.i8(e.part);
}

Event read_event(ByteReader& r) {
    Event e;
    e.kind = get_enum(r, EventKind::GameOver);
    e.who = get_int(r);
    e.by = get_int(r);
    e.x = r.f32();
    e.y = r.f32();
    e.z = r.f32();
    e.damage = r.f32();
    e.part = r.i8();
    return e;
}

// A list's length, failing the reader if it's over the cap.
std::uint32_t get_count(ByteReader& r, std::uint32_t cap) {
    const std::uint32_t n = r.varint();
    if (n > cap) {
        r.fail();
        return 0;
    }
    return n;
}

} // namespace

// --- A whole Body -------------------------------------------------------------------------------

// Every field, so a player's own plane flies on from the host's exactly. A new field in Body,
// Damage or Loadout changes its size: then add it here and in read_body, and move this number.
static_assert(sizeof(Body) == 248, "Body changed: send the new field in write_body/read_body");

void write_body(ByteWriter& w, const Body& b) {
    w.u8(b.type);
    put_enum(w, b.look);
    w.i8(b.fit);
    w.u8(pack({b.enemy, b.engine_on, b.stalled, b.nose_taken, b.sinking, b.edge_warning,
               b.turning_back, b.unhurt}));
    w.u8(pack({b.endless}));
    for (const float f : {b.x, b.y, b.z, b.heading_deg, b.pitch_deg, b.bank_deg, b.speed_u_s,
                          b.throttle, b.fuel, b.stall_s, b.climb_u_s, b.edge_countdown_s}) {
        w.f32(f);
    }
    put_enum(w, b.outcome);
    const Loadout& l = b.loadout;
    for (const GunState& g : l.guns) {
        put_int(w, g.rounds);
        w.f32(g.wait_s);
        put_int(w, g.fired);
    }
    put_int(w, l.bombs);
    put_int(w, l.bomb_cooldown);
    put_enum(w, l.heavy);
    const Damage& d = b.damage;
    for (const float f :
         {d.engine,       d.engine2,    d.left_wing, d.right_wing, d.fuselage,  d.tail,
          d.pilot,        d.gunner[0],  d.gunner[1], d.gunner[2],  d.spin,      d.course_deg,
          d.dive_deg,     d.nose_deg,   d.fall_s,    d.burn_s[0],  d.burn_s[1], d.charred_s[0],
          d.charred_s[1], d.self_share, d.dive_s}) {
        w.f32(f);
    }
    put_int(w, d.engines);
    put_int(w, d.wounds);
    put_int(w, d.bottles);
    put_enum(w, d.fall);
    put_enum(w, d.stopped);
    put_enum(w, d.cause);
    w.u8(pack({d.going_down, d.struck[0], d.struck[1], d.burning[0], d.burning[1], d.burned,
               d.rammed, d.limp}));
    w.u8(pack({d.put_out[0], d.put_out[1], d.spared[0], d.spared[1], d.own_strike[0],
               d.own_strike[1], d.own_fire[0], d.own_fire[1]}));
}

Body read_body(ByteReader& r) {
    Body b;
    b.type = static_cast<std::uint8_t>(get_type(r));
    b.look = get_enum(r, Look::Tour);
    b.fit = r.i8();
    const std::uint8_t f1 = r.u8();
    b.enemy = bit(f1, 0);
    b.engine_on = bit(f1, 1);
    b.stalled = bit(f1, 2);
    b.nose_taken = bit(f1, 3);
    b.sinking = bit(f1, 4);
    b.edge_warning = bit(f1, 5);
    b.turning_back = bit(f1, 6);
    b.unhurt = bit(f1, 7);
    b.endless = bit(r.u8(), 0);
    for (float* f : {&b.x, &b.y, &b.z, &b.heading_deg, &b.pitch_deg, &b.bank_deg, &b.speed_u_s,
                     &b.throttle, &b.fuel, &b.stall_s, &b.climb_u_s, &b.edge_countdown_s}) {
        *f = r.f32();
    }
    b.outcome = get_enum(r, Outcome::PilotKilled);
    Loadout& l = b.loadout;
    for (GunState& g : l.guns) {
        g.rounds = get_int(r);
        g.wait_s = r.f32();
        g.fired = get_int(r);
    }
    l.bombs = get_int(r);
    l.bomb_cooldown = get_int(r);
    l.heavy = get_enum(r, Heavy::Bombs);
    Damage& d = b.damage;
    for (float* f : {&d.engine,    &d.engine2,    &d.left_wing,    &d.right_wing,   &d.fuselage,
                     &d.tail,      &d.pilot,      &d.gunner[0],    &d.gunner[1],    &d.gunner[2],
                     &d.spin,      &d.course_deg, &d.dive_deg,     &d.nose_deg,     &d.fall_s,
                     &d.burn_s[0], &d.burn_s[1],  &d.charred_s[0], &d.charred_s[1], &d.self_share,
                     &d.dive_s}) {
        *f = r.f32();
    }
    d.engines = get_int(r);
    d.wounds = get_int(r);
    d.bottles = get_int(r);
    d.fall = get_enum(r, Fall::Tail);
    d.stopped = get_enum(r, EngineStop::BurnedOut);
    d.cause = get_enum(r, Outcome::PilotKilled);
    const std::uint8_t f2 = r.u8();
    d.going_down = bit(f2, 0);
    d.struck = {bit(f2, 1), bit(f2, 2)};
    d.burning = {bit(f2, 3), bit(f2, 4)};
    d.burned = bit(f2, 5);
    d.rammed = bit(f2, 6);
    d.limp = bit(f2, 7);
    const std::uint8_t f3 = r.u8();
    d.put_out = {bit(f3, 0), bit(f3, 1)};
    d.spared = {bit(f3, 2), bit(f3, 3)};
    d.own_strike = {bit(f3, 4), bit(f3, 5)};
    d.own_fire = {bit(f3, 6), bit(f3, 7)};
    return b;
}

// --- Planes -------------------------------------------------------------------------------------

PilotView pilot_view(const World& w, int body) noexcept {
    for (const Pilot& p : w.pilots) {
        if (p.body == body) {
            return PilotView{true, p.duty, p.friendly, p.leaving};
        }
    }
    return {};
}

Body seen_body(const Body& b) noexcept {
    ByteWriter w;
    write_view(w, OtherBody{0, b, {}});
    ByteReader r(w.data());
    return read_view(r).body;
}

Body body_between(const Body& a, const Body& b, float t) noexcept {
    if (t >= 1.0f) {
        return b;
    }
    Body at = a;
    if (t <= 0.0f || a.outcome != b.outcome) {
        return at;
    }
    const auto lerp = [t](float from, float to) { return from + (to - from) * t; };
    // The short way round, for a heading.
    const auto turn = [t](float from, float to) {
        float d = std::fmod(to - from + 540.0f, 360.0f) - 180.0f;
        float h = std::fmod(from + d * t + 360.0f, 360.0f);
        return h >= 360.0f ? h - 360.0f : h;
    };
    at.x = lerp(a.x, b.x);
    at.y = lerp(a.y, b.y);
    at.z = lerp(a.z, b.z);
    at.heading_deg = turn(a.heading_deg, b.heading_deg);
    at.pitch_deg = lerp(a.pitch_deg, b.pitch_deg);
    at.bank_deg = lerp(a.bank_deg, b.bank_deg);
    at.speed_u_s = lerp(a.speed_u_s, b.speed_u_s);
    at.throttle = lerp(a.throttle, b.throttle);
    if (a.damage.going_down && b.damage.going_down) {
        at.damage.course_deg = turn(a.damage.course_deg, b.damage.course_deg);
        at.damage.dive_deg = lerp(a.damage.dive_deg, b.damage.dive_deg);
        at.damage.nose_deg = lerp(a.damage.nose_deg, b.damage.nose_deg);
    }
    return at;
}

// --- Snapshots ----------------------------------------------------------------------------------

Snapshot make_snapshot(const World& w, int you, std::uint32_t ack, std::uint32_t seen,
                       std::span<const std::uint32_t> ended) {
    Snapshot s;
    const auto now = static_cast<std::uint32_t>(w.tick);
    s.tick = now;
    s.ack = ack;
    s.you = static_cast<std::uint8_t>(you);
    s.bodies = static_cast<std::uint16_t>(std::min<std::size_t>(w.bodies.size(), kMaxBodies));
    s.waves = w.waves;
    s.base = w.base;
    s.match = w.match;
    s.seats.reserve(w.seats.size());
    for (const Seat& seat : w.seats) {
        Seat copy = seat;
        copy.hurt_by.clear();
        s.seats.push_back(std::move(copy));
    }
    s.own = w.bodies[static_cast<std::size_t>(you)];
    for (std::size_t i = 0; i < s.bodies; ++i) {
        const auto index = static_cast<int>(i);
        if (index == you) {
            continue;
        }
        const Body& b = w.bodies[i];
        const bool player = i < w.seats.size();
        const bool recent = i < ended.size() && ended[i] != 0 && now - ended[i] <= kEndedTicks;
        if (b.outcome == Outcome::Flying || player || recent) {
            s.others.push_back(OtherBody{static_cast<std::uint16_t>(i), b, pilot_view(w, index)});
        }
    }
    // New since the player's last snapshot; not too far back.
    const std::uint32_t since =
        std::max(seen, now > kRoundsBackTicks ? now - kRoundsBackTicks : 0u);
    for (const Round& r : w.rounds) {
        if (r.born >= since && !(r.owner == you && !r.gunner)) {
            s.rounds.push_back(r);
        }
    }
    for (const Bomb& m : w.bombs) {
        if (m.born >= since && m.owner != you) {
            s.bombs.push_back(m);
        }
    }
    return s;
}

std::vector<std::uint8_t> encode(const Snapshot& m) {
    ByteWriter w = start_msg(MsgKind::Snapshot);
    w.u32(m.tick);
    w.u32(m.ack);
    w.u8(m.you);
    w.u16(m.bodies);
    write_state(w, m.waves, m.base, m.match);
    w.varint(static_cast<std::uint32_t>(m.seats.size()));
    for (const Seat& s : m.seats) {
        write_seat(w, s);
    }
    write_body(w, m.own);
    w.varint(static_cast<std::uint32_t>(m.others.size()));
    for (const OtherBody& o : m.others) {
        write_view(w, o);
    }
    w.varint(static_cast<std::uint32_t>(m.rounds.size()));
    for (const Round& r : m.rounds) {
        write_round(w, r);
    }
    w.varint(static_cast<std::uint32_t>(m.bombs.size()));
    for (const Bomb& b : m.bombs) {
        write_bomb(w, b);
    }
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Snapshot& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Snapshot, r)) {
        return false;
    }
    Snapshot m;
    m.tick = r.u32();
    m.ack = r.u32();
    m.you = r.u8();
    m.bodies = r.u16();
    read_state(r, m.waves, m.base, m.match);
    const std::uint32_t seats = get_count(r, kMaxSeats);
    for (std::uint32_t i = 0; i < seats && r.ok(); ++i) {
        m.seats.push_back(read_seat(r));
    }
    m.own = read_body(r);
    const std::uint32_t others = get_count(r, kMaxBodies);
    for (std::uint32_t i = 0; i < others && r.ok(); ++i) {
        m.others.push_back(read_view(r));
        if (m.others.back().index >= m.bodies) {
            r.fail();
        }
    }
    const std::uint32_t rounds = get_count(r, kMaxShots);
    for (std::uint32_t i = 0; i < rounds && r.ok(); ++i) {
        m.rounds.push_back(read_round(r));
    }
    const std::uint32_t bombs = get_count(r, kMaxShots);
    for (std::uint32_t i = 0; i < bombs && r.ok(); ++i) {
        m.bombs.push_back(read_bomb(r));
    }
    if (!r.done() || m.you >= m.bodies || m.you >= m.seats.size()) {
        return false;
    }
    out = std::move(m);
    return true;
}

// --- Setup, events and flak ---------------------------------------------------------------------

std::vector<std::uint8_t> encode(const GameStart& m) {
    ByteWriter w = start_msg(MsgKind::GameStart);
    w.u64(m.seed);
    put_enum(w, m.enemy);
    w.u32(m.occupied);
    w.u8(pack({m.friendly_fire, m.teamkill_penalty, m.enemy_collisions}));
    put_enum(w, m.enemy_height_rule);
    w.varint(static_cast<std::uint32_t>(m.fits.size()));
    for (const Fit& f : m.fits) {
        put_enum(w, f.type);
        w.bytes(f.outfit.step);
    }
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, GameStart& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::GameStart, r)) {
        return false;
    }
    GameStart m;
    m.seed = r.u64();
    m.enemy = get_enum(r, Nation::USSR);
    m.occupied = r.u32();
    const std::uint8_t f = r.u8();
    m.friendly_fire = bit(f, 0);
    m.teamkill_penalty = bit(f, 1);
    m.enemy_collisions = bit(f, 2);
    m.enemy_height_rule = get_enum(r, HeightRule::AutoAim);
    const std::uint32_t fits = get_count(r, kMaxSeats);
    for (std::uint32_t i = 0; i < fits && r.ok(); ++i) {
        Fit fit;
        fit.type = get_type(r);
        r.bytes(fit.outfit.step);
        m.fits.push_back(fit);
    }
    if (!r.done() || m.fits.empty()) {
        return false;
    }
    out = std::move(m);
    return true;
}

std::vector<std::uint8_t> encode(const TickEvents& m) {
    ByteWriter w = start_msg(MsgKind::Events);
    w.u32(m.tick);
    w.varint(static_cast<std::uint32_t>(m.events.size()));
    for (const Event& e : m.events) {
        write_event(w, e);
    }
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, TickEvents& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Events, r)) {
        return false;
    }
    TickEvents m;
    m.tick = r.u32();
    const std::uint32_t n = get_count(r, kMaxEvents);
    for (std::uint32_t i = 0; i < n && r.ok(); ++i) {
        m.events.push_back(read_event(r));
    }
    if (!r.done()) {
        return false;
    }
    out = std::move(m);
    return true;
}

FlakNews flak_news(const FlakField& f) {
    FlakNews n;
    n.nation = f.nation;
    n.destroyed = f.destroyed;
    n.guns.reserve(f.guns.size());
    for (const FlakGun& g : f.guns) {
        FlakGun seen;
        seen.kind = g.kind;
        seen.x = g.x;
        seen.y = g.y;
        seen.alive = g.alive;
        n.guns.push_back(seen);
    }
    return n;
}

bool same_guns(const FlakNews& a, const FlakNews& b) noexcept {
    return a.nation == b.nation && a.destroyed == b.destroyed &&
           std::equal(a.guns.begin(), a.guns.end(), b.guns.begin(), b.guns.end(),
                      [](const FlakGun& x, const FlakGun& y) {
                          return x.kind == y.kind && x.x == y.x && x.y == y.y && x.alive == y.alive;
                      });
}

std::vector<std::uint8_t> encode(const FlakNews& m) {
    ByteWriter w = start_msg(MsgKind::FlakGuns);
    put_enum(w, m.nation);
    put_int(w, m.destroyed);
    w.varint(static_cast<std::uint32_t>(m.guns.size()));
    for (const FlakGun& g : m.guns) {
        put_enum(w, g.kind);
        w.f32(g.x);
        w.f32(g.y);
        w.u8(g.alive ? 1 : 0);
    }
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, FlakNews& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::FlakGuns, r)) {
        return false;
    }
    FlakNews m;
    m.nation = get_enum(r, Nation::USSR);
    m.destroyed = get_int(r);
    const std::uint32_t n = get_count(r, kMaxFlakGuns);
    for (std::uint32_t i = 0; i < n && r.ok(); ++i) {
        FlakGun g;
        g.kind = get_enum(r, FlakKind::Heavy);
        g.x = r.f32();
        g.y = r.f32();
        const std::uint8_t alive = r.u8();
        if (alive > 1) {
            r.fail();
        }
        g.alive = alive == 1;
        m.guns.push_back(g);
    }
    if (!r.done()) {
        return false;
    }
    out = std::move(m);
    return true;
}

} // namespace wof
