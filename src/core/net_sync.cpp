#include "core/net_sync.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

namespace wof {
namespace {

// Caps on a message's lists, so a bad one can't ask for the earth.
constexpr std::uint32_t kMaxBodies = 4096;
constexpr std::uint32_t kMaxShots = 8192; // rounds or bombs
constexpr std::uint32_t kMaxEvents = 8192;
constexpr std::uint32_t kMaxFlakGuns = 1024;
constexpr std::uint8_t kFlashTicks = 8; // a muzzle flash lasts less (src/game: 0.06 s)

// Whole numbers that may be negative, exactly: as their bits, or small ones in a byte or two
// (zigzag, then 7 bits a byte).
void put_int(ByteWriter& w, int v) {
    w.u32(static_cast<std::uint32_t>(v));
}
int get_int(ByteReader& r) {
    return static_cast<int>(r.u32());
}
void put_vint(ByteWriter& w, int v) {
    const auto u = static_cast<std::uint32_t>(v);
    w.varint((u << 1u) ^ (v < 0 ? 0xffffffffu : 0u));
}
int get_vint(ByteReader& r) {
    const std::uint32_t z = r.varint();
    return static_cast<int>((z >> 1u) ^ (0u - (z & 1u)));
}

// A float to a whole number of steps, held in 16 bits (signed or not), and back.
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

// Steps in snapshots: a compass heading in 1/65536ths of a turn; other angles in 1/100 degree;
// hit points and speeds in eighths; times in twentieths of a second.
constexpr float kHeadingSteps = 65536.0f / 360.0f;
constexpr float kAngle = 100.0f;
constexpr float kHealth = 8.0f;
constexpr float kSpeed = 8.0f;
constexpr float kTime = 20.0f;

std::uint16_t heading_bits(float deg) {
    const float s = std::round(deg * kHeadingSteps);
    return static_cast<std::uint16_t>(static_cast<std::uint32_t>(std::max(s, 0.0f)) & 0xffffu);
}
float heading_of(std::uint16_t v) {
    return static_cast<float>(v) / kHeadingSteps;
}
// A part's health: any left stays at least a step, so a part the host still has is never drawn
// missing.
std::uint16_t health_bits(float hp) {
    return hp <= 0.0f ? std::uint16_t{0} : std::max<std::uint16_t>(1, to_u16(hp, kHealth));
}

// --- Other planes -----------------------------------------------------------------------------

void write_view(ByteWriter& w, const OtherBody& o) {
    const Body& b = o.body;
    const Damage& d = b.damage;
    const bool marks =
        std::any_of(d.burn_s.begin(), d.burn_s.end(), [](float s) { return s > 0; }) ||
        std::any_of(d.charred_s.begin(), d.charred_s.end(), [](float s) { return s > 0; });
    const bool ended = b.outcome != Outcome::Flying;
    w.u16(o.index);
    w.u8(b.type);
    put_enum(w, b.look);
    w.i8(b.fit);
    w.u8(pack({b.enemy, b.engine_on, b.stalled, d.going_down, d.burning[0], d.burning[1], d.burned,
               d.rammed}));
    w.u8(pack({o.pilot.has, o.pilot.friendly, o.pilot.leaving, b.sinking, marks, ended}));
    put_enum(w, o.pilot.duty);
    w.f32(b.x);
    w.f32(b.y);
    w.f32(b.z);
    w.u16(heading_bits(b.heading_deg));
    put_i16(w, to_i16(b.pitch_deg, kAngle));
    put_i16(w, to_i16(b.bank_deg, kAngle));
    w.u16(to_u16(b.speed_u_s, kSpeed));
    put_i16(w, to_i16(b.climb_u_s, kSpeed));
    w.u8(static_cast<std::uint8_t>(std::lround(std::clamp(b.throttle, 0.0f, 1.0f) * 255.0f)));
    // The tank: any fuel left stays some (a leak sprays only while there is).
    w.u8(static_cast<std::uint8_t>(std::ceil(std::clamp(b.fuel, 0.0f, 1.0f) * 255.0f)));
    put_enum(w, b.outcome);
    w.u8(static_cast<std::uint8_t>(std::clamp(d.engines, 0, 255)));
    w.u8(static_cast<std::uint8_t>(std::clamp(d.wounds, 0, 255)));
    put_enum(w, d.stopped);
    put_enum(w, d.cause);
    w.u16(health_bits(d.engine));
    if (d.engines > 1) {
        w.u16(health_bits(d.engine2));
    }
    for (const float hp : {d.left_wing, d.right_wing, d.fuselage, d.tail}) {
        w.u16(health_bits(hp));
    }
    if (d.going_down) {
        put_enum(w, d.fall);
        put_i16(w, to_i16(d.spin, kAngle));
        w.u16(heading_bits(d.course_deg));
        put_i16(w, to_i16(d.dive_deg, kAngle));
        put_i16(w, to_i16(d.nose_deg, kAngle));
        w.u16(to_u16(d.fall_s, kTime));
    }
    if (marks) {
        for (std::size_t e = 0; e < 2; ++e) {
            w.u16(to_u16(d.burn_s[e], kTime));
            w.u16(to_u16(d.charred_s[e], kTime));
        }
    }
    if (ended) {
        w.u32(o.ended);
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
    const std::uint8_t more = r.u8();
    o.pilot.has = bit(more, 0);
    o.pilot.friendly = bit(more, 1);
    o.pilot.leaving = bit(more, 2);
    b.sinking = bit(more, 3);
    const bool marks = bit(more, 4);
    const bool ended = bit(more, 5);
    if ((more >> 6u) != 0) {
        r.fail(); // bits nothing uses
    }
    o.pilot.duty = get_enum(r, Duty::Attack);
    b.x = r.f32();
    b.y = r.f32();
    b.z = r.f32();
    b.heading_deg = heading_of(r.u16());
    b.pitch_deg = from_i16(get_i16(r), kAngle);
    b.bank_deg = from_i16(get_i16(r), kAngle);
    b.speed_u_s = from_u16(r.u16(), kSpeed);
    b.climb_u_s = from_i16(get_i16(r), kSpeed);
    b.throttle = static_cast<float>(r.u8()) / 255.0f;
    b.fuel = static_cast<float>(r.u8()) / 255.0f;
    b.outcome = get_enum(r, Outcome::PilotKilled);
    d.engines = r.u8();
    d.wounds = r.u8();
    d.stopped = get_enum(r, EngineStop::BurnedOut);
    d.cause = get_enum(r, Outcome::PilotKilled);
    d.engine = from_u16(r.u16(), kHealth);
    d.engine2 = d.engines > 1 ? from_u16(r.u16(), kHealth) : 0.0f;
    for (float* hp : {&d.left_wing, &d.right_wing, &d.fuselage, &d.tail}) {
        *hp = from_u16(r.u16(), kHealth);
    }
    if (d.going_down) {
        d.fall = get_enum(r, Fall::Tail);
        d.spin = from_i16(get_i16(r), kAngle);
        d.course_deg = heading_of(r.u16());
        d.dive_deg = from_i16(get_i16(r), kAngle);
        d.nose_deg = from_i16(get_i16(r), kAngle);
        d.fall_s = from_u16(r.u16(), kTime);
    }
    if (marks) {
        for (std::size_t e = 0; e < 2; ++e) {
            d.burn_s[e] = from_u16(r.u16(), kTime);
            d.charred_s[e] = from_u16(r.u16(), kTime);
        }
    }
    o.ended = ended ? r.u32() : 0;
    if (ended == (b.outcome == Outcome::Flying)) {
        r.fail(); // an end tick says it's down, or its outcome does, not both
    }
    return o;
}

// --- Seats and the battle's state -------------------------------------------------------------

void write_seat(ByteWriter& w, const Seat& s) {
    put_enum(w, s.state);
    w.u16(to_u16(s.timer_s, kTime));
    put_enum(w, s.aim);
    w.u8(pack({s.sos_landing, s.go_now, s.leaving, s.score.earns, s.last.banked, s.last.sos,
               s.hangar, s.sos_used}));
    w.u8(pack({s.bot})); // a bot's seat (#361 step 3: its scoreboard row says BOT)
    for (const int v :
         {s.score.fighters, s.score.bombers, s.score.guns, s.score.points, s.score.chain,
          s.score.waves, s.tally.fighters, s.tally.bombers, s.tally.landings, s.tally.banked,
          s.last.points, s.last.total, s.deaths, s.teamkills}) {
        put_vint(w, v);
    }
    w.u16(to_u16(s.score.chain_s, 100.0f));
    put_enum(w, s.last.tier);
    w.f32(s.last.tier_share);
    w.f32(s.last.wave_share);
}

Seat read_seat(ByteReader& r) {
    Seat s;
    s.state = get_enum(r, SeatState::Down);
    s.timer_s = from_u16(r.u16(), kTime);
    s.aim = get_enum(r, HeightRule::AutoAim);
    const std::uint8_t flags = r.u8();
    s.sos_landing = bit(flags, 0);
    s.go_now = bit(flags, 1);
    s.leaving = bit(flags, 2);
    s.score.earns = bit(flags, 3);
    s.last.banked = bit(flags, 4);
    s.last.sos = bit(flags, 5);
    s.hangar = bit(flags, 6);
    s.sos_used = bit(flags, 7);
    const std::uint8_t more = r.u8();
    if (more > 1) {
        r.fail();
    }
    s.bot = bit(more, 0);
    for (int* v :
         {&s.score.fighters, &s.score.bombers, &s.score.guns, &s.score.points, &s.score.chain,
          &s.score.waves, &s.tally.fighters, &s.tally.bombers, &s.tally.landings, &s.tally.banked,
          &s.last.points, &s.last.total, &s.deaths, &s.teamkills}) {
        *v = get_vint(r);
    }
    s.score.chain_s = from_u16(r.u16(), 100.0f);
    s.last.tier = get_enum(r, DamageTier::Beyond);
    s.last.tier_share = r.f32();
    s.last.wave_share = r.f32();
    return s;
}

// (The game rules aren't here: GameStart carries them, fixed for the battle.)
void write_state(ByteWriter& w, const WaveState& v, const BaseState& b, const Match& m) {
    w.u8(pack({v.enabled, v.cleared, b.sos_used, b.sos_open, b.escort_waiting, b.shut_for_wave,
               b.pending, b.window_sos}));
    w.u8(pack({m.over, b.window_cleared}));
    put_enum(w, v.enemy);
    for (const int n : {v.next, v.current, v.waiting, v.kills, v.raids, v.through, m.sos.caller,
                        m.sos_caller, m.escort_pot}) {
        put_vint(w, n);
    }
    for (const float f : {v.timer_s, v.since_s, b.closed_s, b.window_s, b.out_s, b.escort_in_s,
                          b.escort_leave_s, m.sos.timer_s, m.mid_x, m.mid_y, m.mid_z}) {
        w.f32(f);
    }
    w.u32(m.sos.confirmed);
    w.u32(b.landers);
    w.u32(b.landed);
}

void read_state(ByteReader& r, WaveState& v, BaseState& b, Match& m) {
    const std::uint8_t f = r.u8();
    v.enabled = bit(f, 0);
    v.cleared = bit(f, 1);
    b.sos_used = bit(f, 2);
    b.sos_open = bit(f, 3);
    b.escort_waiting = bit(f, 4);
    b.shut_for_wave = bit(f, 5);
    b.pending = bit(f, 6);
    b.window_sos = bit(f, 7);
    const std::uint8_t f2 = r.u8();
    m.over = bit(f2, 0);
    b.window_cleared = bit(f2, 1);
    v.enemy = get_enum(r, Nation::USSR);
    for (int* n : {&v.next, &v.current, &v.waiting, &v.kills, &v.raids, &v.through, &m.sos.caller,
                   &m.sos_caller, &m.escort_pot}) {
        *n = get_vint(r);
    }
    for (float* x : {&v.timer_s, &v.since_s, &b.closed_s, &b.window_s, &b.out_s, &b.escort_in_s,
                     &b.escort_leave_s, &m.sos.timer_s, &m.mid_x, &m.mid_y, &m.mid_z}) {
        *x = r.f32();
    }
    m.sos.confirmed = r.u32();
    b.landers = r.u32();
    b.landed = r.u32();
}

// --- Rounds, bombs and events -----------------------------------------------------------------

// What a player's game needs of a round to draw it: no damage (hits are the host's).
void write_round(ByteWriter& w, const Round& o) {
    for (const float f : {o.x, o.y, o.z, o.vx, o.vy, o.vz}) {
        w.f32(f);
    }
    // Its life to the millisecond, rounded down: it never outlives the host's round.
    w.u16(static_cast<std::uint16_t>(std::clamp(std::floor(o.life_s * 1000.0f), 0.0f, 65535.0f)));
    put_i16(w, static_cast<std::int16_t>(std::clamp(o.owner, -32768, 32767)));
    // Bits 0-1 its tracer and gunner marks, 2-3 its gun slot (#408).
    w.u8(static_cast<std::uint8_t>(pack({o.tracer, o.gunner}) | ((o.gun & 3u) << 2)));
    put_i16(w, to_i16(o.lift_u, kAngle));
    put_i16(w, to_i16(o.drawn_dx_u, kAngle));
    put_i16(w, to_i16(o.drawn_dy_u, kAngle));
    w.u32(o.born);
}

Round read_round(ByteReader& r) {
    Round o;
    for (float* f : {&o.x, &o.y, &o.z, &o.vx, &o.vy, &o.vz}) {
        *f = r.f32();
    }
    o.life_s = from_u16(r.u16(), 1000.0f);
    o.owner = get_i16(r);
    const std::uint8_t f = r.u8();
    o.tracer = bit(f, 0);
    o.gunner = bit(f, 1);
    o.gun = static_cast<std::uint8_t>((f >> 2) & 3u);
    o.lift_u = from_i16(get_i16(r), kAngle);
    o.drawn_dx_u = from_i16(get_i16(r), kAngle);
    o.drawn_dy_u = from_i16(get_i16(r), kAngle);
    o.born = r.u32();
    return o;
}

void write_bomb(ByteWriter& w, const Bomb& m) {
    for (const float f : {m.x, m.y, m.z, m.vx, m.vy, m.vz}) {
        w.f32(f);
    }
    put_i16(w, static_cast<std::int16_t>(std::clamp(m.owner, -32768, 32767)));
    w.f32(m.radius_u);
    w.u32(m.born);
}

Bomb read_bomb(ByteReader& r) {
    Bomb m;
    for (float* f : {&m.x, &m.y, &m.z, &m.vx, &m.vy, &m.vz}) {
        *f = r.f32();
    }
    m.owner = get_i16(r);
    m.radius_u = r.f32();
    m.born = r.u32();
    return m;
}

void write_event(ByteWriter& w, const Event& e) {
    put_enum(w, e.kind);
    put_vint(w, e.who);
    put_vint(w, e.by);
    for (const float f : {e.x, e.y, e.z, e.damage}) {
        w.f32(f);
    }
    w.i8(e.part);
    w.i8(e.gun);
}

Event read_event(ByteReader& r) {
    Event e;
    e.kind = get_enum(r, EventKind::SosRefused); // (the last kind)
    e.who = get_vint(r);
    e.by = get_vint(r);
    for (float* f : {&e.x, &e.y, &e.z, &e.damage}) {
        *f = r.f32();
    }
    e.part = r.i8();
    e.gun = r.i8();
    if (e.gun < -1 || e.gun >= kGunSlots) {
        r.fail();
        e.gun = -1;
    }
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

// Every field, so a player's own plane flies on from the host's exactly. Each struct's fields are
// named here (structured bindings), so a field added to Body, Loadout, GunState or Damage stops
// this compiling until it's sent.
void write_body(ByteWriter& w, const Body& b) {
    const auto& [type, look, fit, enemy, x, y, z, heading_deg, pitch_deg, bank_deg, speed_u_s,
                 throttle, fuel, engine_on, stalled, stall_s, nose_taken, sinking, climb_u_s,
                 edge_warning, edge_countdown_s, turning_back, outcome, unhurt, endless, loadout,
                 damage] = b;
    w.u8(type);
    put_enum(w, look);
    w.i8(fit);
    w.u8(
        pack({enemy, engine_on, stalled, nose_taken, sinking, edge_warning, turning_back, unhurt}));
    w.u8(pack({endless}));
    for (const float f : {x, y, z, heading_deg, pitch_deg, bank_deg, speed_u_s, throttle, fuel,
                          stall_s, climb_u_s, edge_countdown_s}) {
        w.f32(f);
    }
    put_enum(w, outcome);
    const auto& [guns, bombs, bomb_cooldown, heavy] = loadout;
    for (const GunState& g : guns) {
        const auto& [rounds, wait_s, fired] = g;
        put_int(w, rounds);
        w.f32(wait_s);
        put_int(w, fired);
    }
    put_int(w, bombs);
    put_int(w, bomb_cooldown);
    put_enum(w, heavy);
    const auto& [engine, engine2, engines, left_wing, right_wing, fuselage, tail, pilot, wounds,
                 gunner, going_down, fall, stopped, spin, course_deg, dive_deg, nose_deg, fall_s,
                 struck, burning, burned, rammed, put_out, spared, burn_s, charred_s, self_share,
                 own_strike, own_fire, dive_s, bottles, limp, cause] = damage;
    for (const float f :
         {engine,    engine2,   left_wing, right_wing,   fuselage,     tail,       pilot,
          gunner[0], gunner[1], gunner[2], spin,         course_deg,   dive_deg,   nose_deg,
          fall_s,    burn_s[0], burn_s[1], charred_s[0], charred_s[1], self_share, dive_s}) {
        w.f32(f);
    }
    put_int(w, engines);
    put_int(w, wounds);
    put_int(w, bottles);
    put_enum(w, fall);
    put_enum(w, stopped);
    put_enum(w, cause);
    w.u8(pack({going_down, struck[0], struck[1], burning[0], burning[1], burned, rammed, limp}));
    w.u8(pack({put_out[0], put_out[1], spared[0], spared[1], own_strike[0], own_strike[1],
               own_fire[0], own_fire[1]}));
}

Body read_body(ByteReader& r) {
    Body b;
    auto& [type, look, fit, enemy, x, y, z, heading_deg, pitch_deg, bank_deg, speed_u_s, throttle,
           fuel, engine_on, stalled, stall_s, nose_taken, sinking, climb_u_s, edge_warning,
           edge_countdown_s, turning_back, outcome, unhurt, endless, loadout, damage] = b;
    type = static_cast<std::uint8_t>(get_type(r));
    look = get_enum(r, Look::Tour);
    fit = r.i8();
    const std::uint8_t f1 = r.u8();
    enemy = bit(f1, 0);
    engine_on = bit(f1, 1);
    stalled = bit(f1, 2);
    nose_taken = bit(f1, 3);
    sinking = bit(f1, 4);
    edge_warning = bit(f1, 5);
    turning_back = bit(f1, 6);
    unhurt = bit(f1, 7);
    endless = bit(r.u8(), 0);
    for (float* f : {&x, &y, &z, &heading_deg, &pitch_deg, &bank_deg, &speed_u_s, &throttle, &fuel,
                     &stall_s, &climb_u_s, &edge_countdown_s}) {
        *f = r.f32();
    }
    outcome = get_enum(r, Outcome::PilotKilled);
    auto& [guns, bombs, bomb_cooldown, heavy] = loadout;
    for (GunState& g : guns) {
        auto& [rounds, wait_s, fired] = g;
        rounds = get_int(r);
        wait_s = r.f32();
        fired = get_int(r);
    }
    bombs = get_int(r);
    bomb_cooldown = get_int(r);
    heavy = get_enum(r, Heavy::Bombs);
    auto& [engine, engine2, engines, left_wing, right_wing, fuselage, tail, pilot, wounds, gunner,
           going_down, fall, stopped, spin, course_deg, dive_deg, nose_deg, fall_s, struck, burning,
           burned, rammed, put_out, spared, burn_s, charred_s, self_share, own_strike, own_fire,
           dive_s, bottles, limp, cause] = damage;
    for (float* f :
         {&engine,    &engine2,   &left_wing, &right_wing,   &fuselage,     &tail,       &pilot,
          &gunner[0], &gunner[1], &gunner[2], &spin,         &course_deg,   &dive_deg,   &nose_deg,
          &fall_s,    &burn_s[0], &burn_s[1], &charred_s[0], &charred_s[1], &self_share, &dive_s}) {
        *f = r.f32();
    }
    engines = get_int(r);
    wounds = get_int(r);
    bottles = get_int(r);
    fall = get_enum(r, Fall::Tail);
    stopped = get_enum(r, EngineStop::BurnedOut);
    cause = get_enum(r, Outcome::PilotKilled);
    const std::uint8_t f2 = r.u8();
    going_down = bit(f2, 0);
    struck = {bit(f2, 1), bit(f2, 2)};
    burning = {bit(f2, 3), bit(f2, 4)};
    burned = bit(f2, 5);
    rammed = bit(f2, 6);
    limp = bit(f2, 7);
    const std::uint8_t f3 = r.u8();
    put_out = {bit(f3, 0), bit(f3, 1)};
    spared = {bit(f3, 2), bit(f3, 3)};
    own_strike = {bit(f3, 4), bit(f3, 5)};
    own_fire = {bit(f3, 6), bit(f3, 7)};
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
    write_view(w, OtherBody{0, b, {}, b.outcome == Outcome::Flying ? 0u : 1u});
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
    // An angle the short way round: a bank or a pitch in (-180, 180] (a falling plane's roll and
    // flip wrap there), and a compass heading in [0, 360).
    const auto angle = [t](float from, float to) {
        const float d = std::remainder(to - from, 360.0f);
        return std::remainder(from + d * t, 360.0f);
    };
    const auto compass = [&angle](float from, float to) {
        const float h = angle(from, to);
        return h < 0.0f ? h + 360.0f : h;
    };
    at.x = lerp(a.x, b.x);
    at.y = lerp(a.y, b.y);
    at.z = lerp(a.z, b.z);
    at.heading_deg = compass(a.heading_deg, b.heading_deg);
    at.pitch_deg = angle(a.pitch_deg, b.pitch_deg);
    at.bank_deg = angle(a.bank_deg, b.bank_deg);
    at.speed_u_s = lerp(a.speed_u_s, b.speed_u_s);
    at.climb_u_s = lerp(a.climb_u_s, b.climb_u_s);
    at.throttle = lerp(a.throttle, b.throttle);
    if (a.damage.going_down && b.damage.going_down) {
        at.damage.course_deg = compass(a.damage.course_deg, b.damage.course_deg);
        at.damage.dive_deg = lerp(a.damage.dive_deg, b.damage.dive_deg);
        at.damage.nose_deg = angle(a.damage.nose_deg, b.damage.nose_deg);
    }
    return at;
}

// --- Snapshots ----------------------------------------------------------------------------------

Snapshot make_snapshot(const World& w, int you, std::uint32_t ack, std::uint32_t since,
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
        copy.last_hit = -1; // the teamkill rule's hits stay the host's (#423)
        copy.sent_down_by = kNotDown;
        copy.ran_dry = false;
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
        const std::uint32_t end = i < ended.size() ? ended[i] : 0;
        const bool recent = end != 0 && now - end <= kEndedTicks;
        if (b.outcome == Outcome::Flying || player || recent) {
            s.others.push_back(OtherBody{static_cast<std::uint16_t>(i), b, pilot_view(w, index),
                                         b.outcome == Outcome::Flying ? 0u : std::max(end, 1u)});
        }
    }
    // Fired from `since` on, but not too far back.
    const std::uint32_t from =
        std::max(since, now > kRoundsBackTicks ? now - kRoundsBackTicks : 0u);
    for (const Round& r : w.rounds) {
        if (r.born >= from && !(r.owner == you && !r.gunner)) {
            s.rounds.push_back(r);
        }
    }
    for (const Bomb& m : w.bombs) {
        if (m.born >= from && m.owner != you) {
            s.bombs.push_back(m);
        }
    }
    // The flak's flashes: a gun that fired in the tick before this one has been ticking 0 s.
    for (std::size_t g = 0; g < w.flak.guns.size(); ++g) {
        // (In ticks as a float first: a gun that has never fired is a billion seconds back.)
        const float ticks = std::round(w.flak.guns[g].since_fired_s / kTickSeconds);
        if (ticks < 0.0f || ticks >= static_cast<float>(kFlashTicks)) {
            continue;
        }
        const auto ago = static_cast<std::uint32_t>(ticks);
        if (now >= 1 + ago) {
            const std::uint32_t fired = now - 1 - ago;
            if (fired >= from) {
                s.flashes.emplace_back(static_cast<std::uint16_t>(g), fired);
            }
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
    w.varint(static_cast<std::uint32_t>(m.flashes.size()));
    for (const auto& [gun, fired] : m.flashes) {
        w.u16(gun);
        w.varint(m.tick - fired); // ticks before the snapshot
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
    const std::uint32_t seats = get_count(r, static_cast<std::uint32_t>(kMaxSeats));
    for (std::uint32_t i = 0; i < seats && r.ok(); ++i) {
        m.seats.push_back(read_seat(r));
    }
    m.own = read_body(r);
    const std::uint32_t others = get_count(r, kMaxBodies);
    for (std::uint32_t i = 0; i < others && r.ok(); ++i) {
        m.others.push_back(read_view(r));
        // Past the world's planes, or your own plane (which is yours to fly): refused.
        if (m.others.back().index >= m.bodies || m.others.back().index == m.you) {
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
    const std::uint32_t flashes = get_count(r, kMaxFlakGuns);
    for (std::uint32_t i = 0; i < flashes && r.ok(); ++i) {
        const std::uint16_t gun = r.u16();
        const std::uint32_t ago = r.varint();
        if (ago > m.tick) {
            r.fail();
        }
        m.flashes.emplace_back(gun, m.tick - ago);
    }
    // Every seat flies a plane of the world: more seats than planes is refused.
    if (!r.done() || m.you >= m.bodies || m.you >= m.seats.size() || m.seats.size() > m.bodies) {
        return false;
    }
    out = std::move(m);
    return true;
}

// --- Setup, events and flak ---------------------------------------------------------------------

void write_rules(ByteWriter& w, const GameRules& g) {
    w.u8(g.enemy_nations);
    put_enum(w, g.style);
    put_enum(w, g.waves);
    put_enum(w, g.friendly_fire);
    put_enum(w, g.penalty);
    put_enum(w, g.enemy_aim);
    put_enum(w, g.player_aim);
    put_enum(w, g.collisions);
    put_enum(w, g.life);
    put_enum(w, g.runway);
    put_enum(w, g.sos);
    put_enum(w, g.voting);
    put_enum(w, g.points);
    put_enum(w, g.banks);
    put_enum(w, g.multiplier);
    for (const int v : {g.delay_s, g.runway_time_s, g.return_window_s, g.cooldown_s, g.vote_s,
                        g.sos_window_s, g.mult_timer_s}) {
        w.u16(static_cast<std::uint16_t>(std::clamp(v, 0, 65535)));
    }
}

GameRules read_rules(ByteReader& r) {
    GameRules g;
    g.enemy_nations = r.u8();
    g.style = get_enum(r, FightStyle::Mixed);
    g.waves = get_enum(r, WaveScaling::Double);
    g.friendly_fire = get_enum(r, FriendlyFire::All);
    g.penalty = get_enum(r, Penalty::None);
    g.enemy_aim = get_enum(r, EnemyAim::Tight);
    g.player_aim = get_enum(r, PlayerAim::User);
    g.collisions = get_enum(r, Collisions::On);
    g.life = get_enum(r, LifeRule::Instant);
    g.runway = get_enum(r, RunwayUsage::Open);
    g.sos = get_enum(r, SosRule::Unlimited);
    g.voting = get_enum(r, SosVoting::Democratic);
    g.points = get_enum(r, PointsRule::Shared);
    g.banks = get_enum(r, BanksRule::Shared);
    g.multiplier = get_enum(r, MultiplierRule::Persistent);
    for (int* v : {&g.delay_s, &g.runway_time_s, &g.return_window_s, &g.cooldown_s, &g.vote_s,
                   &g.sos_window_s, &g.mult_timer_s}) {
        *v = r.u16();
    }
    if (!rules_valid(g)) {
        r.fail(); // a nation always ticked, each timed row one of its choices
    }
    return g;
}

std::vector<std::uint8_t> encode(const GameStart& m) {
    ByteWriter w = start_msg(MsgKind::GameStart);
    w.u64(m.seed);
    put_enum(w, m.enemy);
    w.u32(m.occupied);
    w.u8(pack({m.opening}));
    write_rules(w, m.rules);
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
    m.opening = bit(r.u8(), 0);
    m.rules = read_rules(r);
    const std::uint32_t fits = get_count(r, static_cast<std::uint32_t>(kMaxSeats));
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

std::vector<std::uint8_t> encode(const FitChange& m) {
    ByteWriter w = start_msg(MsgKind::FitChange);
    w.u8(m.seat);
    put_enum(w, m.fit.type);
    w.bytes(m.fit.outfit.step);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, FitChange& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::FitChange, r)) {
        return false;
    }
    FitChange m;
    m.seat = r.u8();
    m.fit.type = get_type(r);
    r.bytes(m.fit.outfit.step);
    if (!r.done() || m.seat >= kMaxSeats) {
        return false;
    }
    out = m;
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
        seen.nation = g.nation;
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
                          return x.kind == y.kind && x.nation == y.nation && x.x == y.x &&
                                 x.y == y.y && x.alive == y.alive;
                      });
}

std::vector<std::uint8_t> encode(const FlakNews& m) {
    ByteWriter w = start_msg(MsgKind::FlakGuns);
    put_enum(w, m.nation);
    put_vint(w, m.destroyed);
    w.varint(static_cast<std::uint32_t>(m.guns.size()));
    for (const FlakGun& g : m.guns) {
        put_enum(w, g.kind);
        put_enum(w, g.nation);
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
    m.destroyed = get_vint(r);
    const std::uint32_t n = get_count(r, kMaxFlakGuns);
    for (std::uint32_t i = 0; i < n && r.ok(); ++i) {
        FlakGun g;
        g.kind = get_enum(r, FlakKind::Heavy);
        g.nation = get_enum(r, Nation::USSR);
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
