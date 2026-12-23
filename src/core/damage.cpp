#include "core/damage.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>

#include "core/hash.hpp"
#include "core/iso.hpp"

namespace wof {
namespace {

[[nodiscard]] float share(float hp, float max_hp) noexcept {
    return max_hp > 0.0f ? std::clamp(hp / max_hp, 0.0f, 1.0f) : 0.0f;
}

// The share of a full tank a holed fuselage leaks each second.
[[nodiscard]] float fuel_leak_per_s(const Damage& m, const DamageParams& d) noexcept {
    if (m.fuselage <= 0.0f) {
        return 0.0f;
    }
    return (1.0f - share(m.fuselage, d.fuselage_hp)) / std::max(1.0f, d.leak_tank_s);
}

// How violent a fall is: worse damage takes over; between a wing and the tail the first stays.
[[nodiscard]] int severity(Fall f) noexcept {
    switch (f) {
    case Fall::None:
        return 0;
    case Fall::Engine:
        return 1;
    case Fall::Pilot:
        return 2;
    case Fall::Wing:
    case Fall::Tail:
        return 3;
    }
    return 0;
}

void go_down(Body& b, Fall fall, Outcome cause, float spin) noexcept {
    Damage& m = b.damage;
    if (severity(fall) <= severity(m.fall)) {
        return;
    }
    if (!m.going_down) {
        m.going_down = true;
        m.cause = cause;
        m.course_deg = b.heading_deg;
        m.dive_deg = b.pitch_deg;
        m.nose_deg = b.pitch_deg;
    } else if (m.cause != Outcome::PilotKilled) {
        m.cause = cause; // a killed pilot stays killed
    }
    if (fall == Fall::Tail) {
        b.pitch_deg = m.nose_deg; // the tumble starts from the attitude it's drawn at
    }
    m.fall = fall;
    m.fall_s = 0.0f; // each fall winds up afresh
    m.spin = spin;
    if (fall != Fall::Engine) { // (an engine's fall follows from whatever stopped it)
        m.burned = false;
        m.rammed = false;
    }
    b.engine_on = false;
}

// Which way a tail-less plane twists, left or right evenly. Drawn from exactly where it was when
// the tail went, so it needs no generator and the same flight always falls the same way.
[[nodiscard]] float tail_spin(const Body& b) noexcept {
    const auto bits = [](float v) {
        return static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(v));
    };
    const std::uint64_t h = splitmix64(splitmix64(bits(b.x) << 32u | bits(b.y)) ^
                                       (bits(b.z) << 32u | bits(b.heading_deg)));
    return (h >> 63u) != 0u ? 1.0f : -1.0f;
}

void hit_tail(Body& b, float damage) noexcept {
    b.damage.tail = std::max(0.0f, b.damage.tail - damage);
    if (b.damage.tail <= 0.0f) {
        go_down(b, Fall::Tail, Outcome::ShotDown, tail_spin(b));
    }
}

} // namespace

const char* stage_name(Stage s) noexcept {
    switch (s) {
    case Stage::Ok:
        return "OK";
    case Stage::Warning:
        return "WARN";
    case Stage::Danger:
        return "DNGR";
    case Stage::Critical:
        return "CRIT";
    case Stage::Destroyed:
        return "GONE";
    }
    return "?";
}

Stage stage_of(float hp, float max_hp) noexcept {
    if (hp <= 0.0f) {
        return Stage::Destroyed;
    }
    const float s = share(hp, max_hp);
    return s > 0.75f   ? Stage::Ok
           : s > 0.5f  ? Stage::Warning
           : s > 0.25f ? Stage::Danger
                       : Stage::Critical;
}

Stage pilot_stage(int wounds, int max_wounds) noexcept {
    if (wounds >= max_wounds) {
        return Stage::Destroyed;
    }
    return wounds <= 0 ? Stage::Ok : wounds == 1 ? Stage::Warning : Stage::Critical;
}

int gunner_wounds(const Body& b, int gunner, const DamageParams& d) noexcept {
    const float taken = b.damage.gunner[static_cast<std::size_t>(gunner)];
    return std::min(d.pilot_wounds,
                    static_cast<int>(std::floor(taken / std::max(0.1f, d.wound_damage))));
}

bool gunner_out(const Body& b, int gunner, const DamageParams& d) noexcept {
    return gunner_wounds(b, gunner, d) >= d.pilot_wounds;
}

float part_hp(const Body& b, Part p) noexcept {
    switch (p) {
    case Part::Engine:
        return b.damage.engine;
    case Part::Engine2:
        return b.damage.engine2;
    case Part::LeftWing:
        return b.damage.left_wing;
    case Part::RightWing:
        return b.damage.right_wing;
    case Part::Fuselage:
        return b.damage.fuselage;
    case Part::Tail:
        return b.damage.tail;
    case Part::Cockpit:
    case Part::NoseGunner:
    case Part::DorsalGunner:
    case Part::VentralGunner:
        return 0.0f;
    }
    return 0.0f;
}

float part_health(const Body& b, Part p, const DamageParams& d) noexcept {
    const Damage& m = b.damage;
    switch (p) {
    case Part::Engine:
        return share(m.engine, d.engine_hp);
    case Part::Engine2:
        return m.engines > 1 ? share(m.engine2, d.engine_hp) : 1.0f;
    case Part::LeftWing:
        return share(m.left_wing, d.wing_hp);
    case Part::RightWing:
        return share(m.right_wing, d.wing_hp);
    case Part::Fuselage:
        return share(m.fuselage, d.fuselage_hp);
    case Part::Tail:
        return share(m.tail, d.tail_hp);
    case Part::Cockpit: {
        if (m.wounds >= d.pilot_wounds) {
            return 0.0f;
        }
        const float whole = static_cast<float>(d.pilot_wounds) * d.wound_damage;
        return 1.0f - share(m.pilot, whole);
    }
    case Part::NoseGunner:
    case Part::DorsalGunner:
    case Part::VentralGunner:
        break; // not drawn on any diagram
    }
    return 1.0f;
}

Stage part_stage(const Body& b, Part p, const DamageParams& d) noexcept {
    switch (p) {
    case Part::Engine:
        return stage_of(b.damage.engine, d.engine_hp);
    case Part::Engine2:
        return b.damage.engines > 1 ? stage_of(b.damage.engine2, d.engine_hp) : Stage::Ok;
    case Part::LeftWing:
        return stage_of(b.damage.left_wing, d.wing_hp);
    case Part::RightWing:
        return stage_of(b.damage.right_wing, d.wing_hp);
    case Part::Fuselage:
        return stage_of(b.damage.fuselage, d.fuselage_hp);
    case Part::Tail:
        return stage_of(b.damage.tail, d.tail_hp);
    case Part::Cockpit:
        return pilot_stage(b.damage.wounds, d.pilot_wounds);
    case Part::NoseGunner:
    case Part::DorsalGunner:
    case Part::VentralGunner:
        return d.gunners > 0
                   ? pilot_stage(
                         gunner_wounds(b, static_cast<int>(p) - static_cast<int>(Part::NoseGunner),
                                       d),
                         d.pilot_wounds)
                   : Stage::Ok;
    }
    return Stage::Ok;
}

float total_hp(const Body& b) noexcept {
    const Damage& m = b.damage;
    return m.engine + m.engine2 + m.left_wing + m.right_wing + m.fuselage + m.tail;
}

float smoke_strength(const Body& b, Part engine, const DamageParams& d) noexcept {
    const float health = part_health(b, engine, d);
    const float from = d.fire.smoke_share;
    if (health > from || from <= 0.0f) {
        return 0.0f;
    }
    // Something shows as soon as it starts.
    return 0.2f + 0.8f * std::clamp((from - health) / from, 0.0f, 1.0f);
}

float leak_strength(const Body& b, const DamageParams& d) noexcept {
    const float health = part_health(b, Part::Fuselage, d);
    if (b.fuel <= 0.0f || health <= 0.0f || health >= 1.0f) {
        return 0.0f;
    }
    return 0.15f + 0.85f * (1.0f - health);
}

float leak_share(const Body& b, const DamageParams& d, float worst_tank_s) noexcept {
    if (b.fuel <= 0.0f) {
        return 0.0f;
    }
    return std::clamp(fuel_leak_per_s(b.damage, d) * std::max(1.0f, worst_tank_s), 0.0f, 1.0f);
}

std::uint32_t missing_parts(const Body& b) noexcept {
    std::uint32_t missing = 0;
    if (b.damage.left_wing <= 0.0f) {
        missing |= part_bit(Part::LeftWing);
    }
    if (b.damage.right_wing <= 0.0f) {
        missing |= part_bit(Part::RightWing);
    }
    if (b.damage.tail <= 0.0f) {
        missing |= part_bit(Part::Tail);
    }
    return missing;
}

void repair(Body& b, const DamageParams& d) noexcept {
    b.damage = Damage{};
    b.damage.bottles = d.bottles;
    b.damage.engines = std::clamp(d.engines, 1, 2);
    b.damage.engine = d.engine_hp;
    b.damage.engine2 = b.damage.engines > 1 ? d.engine_hp : 0.0f;
    b.damage.left_wing = d.wing_hp;
    b.damage.right_wing = d.wing_hp;
    b.damage.fuselage = d.fuselage_hp;
    b.damage.tail = d.tail_hp;
    b.engine_on = b.fuel > 0.0f;
}

HitFrom hit_from(const Body& b, float toward_x, float toward_y) noexcept {
    if (toward_x == 0.0f && toward_y == 0.0f) {
        return HitFrom::Burst;
    }
    const float bearing = std::atan2(toward_x, toward_y) * (180.0f / std::numbers::pi_v<float>);
    float off = std::fmod(bearing - b.heading_deg + 540.0f, 360.0f) - 180.0f; // -180..180
    if (std::abs(off) <= 45.0f) {
        return HitFrom::Ahead;
    }
    if (std::abs(off) >= 135.0f) {
        return HitFrom::Behind;
    }
    return off > 0.0f ? HitFrom::Right : HitFrom::Left;
}

namespace {

// The fuselage's hits go to the tail once it's gone.
[[nodiscard]] Part fuselage_or_tail(const Body& b) noexcept {
    return b.damage.fuselage > 0.0f ? Part::Fuselage : Part::Tail;
}

// The engine on a side: a single-engined plane's only one.
[[nodiscard]] Part engine_on_side(const Body& b, bool right) noexcept {
    return right && b.damage.engines > 1 ? Part::Engine2 : Part::Engine;
}

// A lost wing takes its engine with it, on a twin whose engines are out on the wings (owner,
// 2026-12-05): that engine is gone, its fire and smoke with it, and it can't catch again.
void lose_wing_engine(Body& b, bool right, const DamageParams& d) noexcept {
    Damage& m = b.damage;
    if (m.engines < 2 || d.engines_inboard) {
        return;
    }
    const std::size_t i = right ? 1 : 0;
    (right ? m.engine2 : m.engine) = 0.0f;
    m.burning[i] = false;
    m.burn_s[i] = 0.0f;
    if (m.engine <= 0.0f && m.engine2 <= 0.0f) {
        b.engine_on = false;
    }
}

// Which of the weights a number below their total falls in.
template <std::size_t N>
[[nodiscard]] std::size_t drawn(const std::array<int, N>& w, Rng& rng) noexcept {
    int total = 0;
    for (const int x : w) {
        total += std::max(0, x);
    }
    int r = static_cast<int>(rng.next_below(static_cast<std::uint32_t>(std::max(1, total))));
    for (std::size_t i = 0; i < N; ++i) {
        r -= std::max(0, w[i]);
        if (r < 0) {
            return i;
        }
    }
    return N - 1;
}

} // namespace

Part strike_part(const Body& b, HitSpot s, HitFrom from, const DamageParams& d, Rng& rng) noexcept {
    switch (s.zone) {
    case Zone::Wing:
        switch (drawn(d.wing, rng)) {
        case 0:
            return s.right ? Part::RightWing : Part::LeftWing;
        case 1:
            return fuselage_or_tail(b);
        default:
            return engine_on_side(b, s.right);
        }
    case Zone::Engine:
        return engine_on_side(b, s.right);
    case Zone::Nose:
        return engine_on_side(b, s.right && d.engines_inboard);
    case Zone::Cockpit:
        return static_cast<int>(rng.next_below(100)) < d.side_cockpit_pilot_pct
                   ? Part::Cockpit
                   : fuselage_or_tail(b);
    case Zone::Middle:
        return fuselage_or_tail(b);
    case Zone::Rear:
        return Part::Tail;
    case Zone::Body:
        break;
    }

    // Along the body: engine, pilot, fuselage, tail, and then the three gunners' shares.
    const bool ahead = from == HitFrom::Ahead;
    const std::array<int, 4>& row = ahead ? d.ahead : d.astern;
    std::array<int, 4 + kGunners> w{row[0], row[1], row[2], row[3]};
    // A twin's engines are out on its wings, so what would be the nose's is fuselage.
    const bool twin = b.damage.engines > 1 && !d.engines_inboard;
    if (twin) {
        w[2] += w[0];
        w[0] = 0;
    }
    // A bomber's gunners still in action take their share first: the nose one out of the nose's
    // hits from ahead, the dorsal and ventral out of the fuselage's from astern. Only the gunners
    // it carries (a Blenheim has just the dorsal one).
    const auto carries = [&d](int g) { return ((d.gunner_at >> g) & 1) != 0; };
    if (d.gunners > 0) {
        if (ahead && carries(0) && !gunner_out(b, 0, d)) {
            const std::size_t nose = twin ? 2 : 0;
            w[4] = std::min(d.nose_gunner_pct, std::max(0, w[nose]));
            w[nose] -= w[4];
        }
        if (!ahead) {
            for (int g = 1; g < kGunners; ++g) {
                if (carries(g) && !gunner_out(b, g, d)) {
                    const auto at = static_cast<std::size_t>(4 + g);
                    w[at] = std::min(d.rear_gunner_pct, std::max(0, w[2]));
                    w[2] -= w[at];
                }
            }
        }
    }
    const std::size_t at = drawn(w, rng);
    switch (at) {
    case 0: // engines side by side in the body: either
        return engine_on_side(b, d.engines_inboard && rng.next_below(2) != 0);
    case 1:
        return Part::Cockpit;
    case 2:
        return fuselage_or_tail(b);
    case 3:
        return Part::Tail;
    default:
        return static_cast<Part>(static_cast<std::size_t>(Part::NoseGunner) + at - 4);
    }
}

Part burst_part(const Body& b, const DamageParams& d, Rng& rng) noexcept {
    switch (drawn(d.burst, rng)) {
    case 0:
        return engine_on_side(b, b.damage.engines > 1 && rng.next_below(2) != 0);
    case 1:
        return Part::Cockpit;
    case 2:
        return rng.next_below(2) == 0 ? Part::LeftWing : Part::RightWing;
    default:
        return fuselage_or_tail(b);
    }
}

float armour_share(Part p, const DamageParams& d) noexcept {
    std::uint8_t zone = 0;
    switch (p) {
    case Part::Engine:
    case Part::Engine2:
        zone = kArmourEngine; // one fit covers both of a twin's
        break;
    case Part::LeftWing:
    case Part::RightWing:
        zone = kArmourWings;
        break;
    case Part::Fuselage:
        zone = kArmourFuselage;
        break;
    case Part::Tail:
        zone = kArmourTail;
        break;
    case Part::Cockpit:
    case Part::NoseGunner:
    case Part::DorsalGunner:
    case Part::VentralGunner:
        zone = kArmourPilot; // crew armour: the gunners too (owner, 2026-12-10)
        break;
    }
    return (d.armour & zone) != 0 ? std::clamp(d.armour_share, 0.0f, 1.0f) : 1.0f;
}

void apply_hit(Body& b, Part p, float damage, const DamageParams& d, bool armoured) noexcept {
    if (b.unhurt) {
        return;
    }
    if (armoured && p == Part::Fuselage && b.damage.fuselage > 0.0f) {
        // The fuselage's armour on what it takes; what's left over reaches the tail as it came,
        // for the tail's own armour.
        const float share = armour_share(Part::Fuselage, d);
        const float taken = damage * share;
        if (taken <= b.damage.fuselage || share <= 0.0f) {
            apply_hit(b, Part::Fuselage, taken, d);
            return;
        }
        const float spare = (taken - b.damage.fuselage) / share;
        apply_hit(b, Part::Fuselage, b.damage.fuselage, d);
        hit_tail(b, spare * armour_share(Part::Tail, d));
        return;
    }
    if (armoured) {
        // A round or a burst (#315, design/armour.md): an armoured zone takes its share. A hit on a
        // destroyed fuselage reaches the tail.
        const Part zone = p == Part::Fuselage ? Part::Tail : p;
        damage *= armour_share(zone, d);
    }
    Damage& m = b.damage;
    switch (p) {
    case Part::Engine:
        m.struck[0] = true;
        m.engine = std::max(0.0f, m.engine - damage);
        if (m.engine <= 0.0f && (m.engines < 2 || m.engine2 <= 0.0f)) {
            b.engine_on = false; // no engine left
        }
        break;
    case Part::Engine2:
        m.struck[1] = true;
        m.engine2 = std::max(0.0f, m.engine2 - damage);
        if (m.engine2 <= 0.0f && m.engine <= 0.0f) {
            b.engine_on = false;
        }
        break;
    case Part::LeftWing:
        m.left_wing = std::max(0.0f, m.left_wing - damage);
        if (m.left_wing <= 0.0f) {
            lose_wing_engine(b, false, d);
            go_down(b, Fall::Wing, Outcome::ShotDown, -1.0f);
        }
        break;
    case Part::RightWing:
        m.right_wing = std::max(0.0f, m.right_wing - damage);
        if (m.right_wing <= 0.0f) {
            lose_wing_engine(b, true, d);
            go_down(b, Fall::Wing, Outcome::ShotDown, 1.0f);
        }
        break;
    case Part::Fuselage:
        if (m.fuselage <= 0.0f) {
            hit_tail(b, damage);
            break;
        }
        m.fuselage -= damage;
        if (m.fuselage <= 0.0f) {
            const float extra = -m.fuselage;
            m.fuselage = 0.0f;
            b.fuel = 0.0f; // all fuel is lost
            b.engine_on = false;
            if (extra > 0.0f) {
                hit_tail(b, extra);
            }
        }
        break;
    case Part::Tail:
        hit_tail(b, damage);
        break;
    case Part::NoseGunner:
    case Part::DorsalGunner:
    case Part::VentralGunner:
        m.gunner[static_cast<std::size_t>(p) - static_cast<std::size_t>(Part::NoseGunner)] +=
            damage;
        break;
    case Part::Cockpit:
        m.pilot += damage;
        m.wounds = std::min(d.pilot_wounds,
                            static_cast<int>(std::floor(m.pilot / std::max(0.1f, d.wound_damage))));
        if (m.wounds >= d.pilot_wounds) {
            go_down(b, Fall::Pilot, Outcome::PilotKilled, b.heading_deg < 180.0f ? 1.0f : -1.0f);
        }
        break;
    }
}

bool engines_lost(const Damage& m) noexcept {
    return m.engine <= 0.0f && (m.engines < 2 || m.engine2 <= 0.0f);
}

void start_engine_fall(Body& b) noexcept {
    if (engines_lost(b.damage)) {
        go_down(b, Fall::Engine, Outcome::ShotDown, b.damage.spin);
    }
}

float damage_share(const Body& b, const DamageParams& d) noexcept {
    const bool twin = b.damage.engines > 1;
    const float pilot = d.wound_damage * static_cast<float>(d.pilot_wounds);
    const float whole =
        d.engine_hp * (twin ? 2.0f : 1.0f) + d.wing_hp * 2.0f + d.fuselage_hp + d.tail_hp + pilot;
    if (whole <= 0.0f) {
        return 0.0f;
    }
    const auto left = [](float hp, float max) { return std::clamp(hp, 0.0f, max); };
    float have = left(b.damage.engine, d.engine_hp) + left(b.damage.left_wing, d.wing_hp) +
                 left(b.damage.right_wing, d.wing_hp) + left(b.damage.fuselage, d.fuselage_hp) +
                 left(b.damage.tail, d.tail_hp) + left(pilot - b.damage.pilot, pilot);
    if (twin) {
        have += left(b.damage.engine2, d.engine_hp);
    }
    return std::clamp((whole - have) / whole, 0.0f, 1.0f);
}

float bonus_share(const Body& b, const DamageParams& d) noexcept {
    return std::max(0.0f, damage_share(b, d) - b.damage.self_share);
}

void apply_own_hit(Body& b, Part p, float damage, const DamageParams& d) noexcept {
    const float before = damage_share(b, d);
    const std::array<bool, 2> struck = b.damage.struck;
    apply_hit(b, p, damage, d, true); // a burst: armour takes its share
    b.damage.self_share += damage_share(b, d) - before;
    for (std::size_t e = 0; e < struck.size(); ++e) {
        b.damage.own_strike[e] = b.damage.own_strike[e] || (!struck[e] && b.damage.struck[e]);
    }
}

void note_engine_stop(Body& b) noexcept {
    Damage& m = b.damage;
    if (b.engine_on) {
        m.stopped = EngineStop::None;
        return;
    }
    if (m.stopped != EngineStop::None || m.going_down) {
        return;
    }
    if (m.engine <= 0.0f && (m.engines < 2 || m.engine2 <= 0.0f)) {
        m.stopped = m.burned ? EngineStop::BurnedOut : EngineStop::ShotOut;
    } else if (b.fuel <= 0.0f) {
        m.stopped = m.fuselage <= 0.0f ? EngineStop::TankRuptured : EngineStop::OutOfFuel;
    }
}

const char* stop_reason(const Body& b) noexcept {
    const bool twin = b.damage.engines > 1;
    switch (b.damage.stopped) {
    case EngineStop::TankRuptured:
        return "FUEL TANK RUPTURED";
    case EngineStop::OutOfFuel:
        return "OUT OF FUEL";
    case EngineStop::ShotOut:
        return twin ? "ENGINES DESTROYED" : "ENGINE DESTROYED";
    case EngineStop::BurnedOut:
        return twin ? "ENGINES BURNED OUT" : "ENGINE BURNED OUT";
    case EngineStop::None:
        break;
    }
    return "";
}

std::string loss_report(const Body& b) {
    if (b.outcome == Outcome::Crashed && !b.damage.burned && !b.damage.rammed &&
        b.damage.stopped != EngineStop::None) {
        return std::string("CRASHED: ") + stop_reason(b);
    }
    return downed_by(b);
}

const char* downed_by(const Body& b) noexcept {
    if (b.damage.rammed && (b.damage.fall != Fall::None || b.outcome == Outcome::Crashed)) {
        return "COLLISION";
    }
    if (b.damage.burned && (b.damage.fall != Fall::None || b.outcome == Outcome::Crashed)) {
        return "PLANE BURNED DOWN";
    }
    switch (b.damage.fall) {
    case Fall::Engine:
        return b.damage.engines > 1 ? "ENGINES DESTROYED" : "ENGINE DESTROYED";
    case Fall::Pilot:
        return "PILOT KILLED";
    case Fall::Wing:
        return b.damage.spin < 0.0f ? "LEFT WING CUT OFF" : "RIGHT WING CUT OFF";
    case Fall::Tail:
        return "TAIL CUT LOOSE";
    case Fall::None:
        break;
    }
    return b.outcome == Outcome::Crashed ? "CRASHED" : "COLLISION";
}

Handling handling_of(const Body& b, const DamageParams& d) noexcept {
    Handling h;
    const Damage& m = b.damage;
    const auto engine_share = [&](float hp) {
        return hp <= 0.0f
                   ? 0.0f
                   : d.engine_min_share + (1.0f - d.engine_min_share) * share(hp, d.engine_hp);
    };
    if (m.engines < 2) {
        h.top_speed_share = engine_share(m.engine);
    } else {
        // A twin: the power adds up, and top speed goes as the cube root of power, so losing one
        // engine (half the power) leaves about 79% of the top speed.
        const float a = engine_share(m.engine);
        const float c = engine_share(m.engine2);
        h.top_speed_share = std::cbrt(0.5f * (a * a * a + c * c * c));
    }
    if (h.top_speed_share <= 0.0f) {
        h.top_speed_share = 1.0f; // no engine at all: the plane glides, nothing to scale
    }
    const float weaker = std::min(share(m.left_wing, d.wing_hp), share(m.right_wing, d.wing_hp));
    h.turn_share = d.wing_min_share + (1.0f - d.wing_min_share) * weaker;
    h.leak_per_s = fuel_leak_per_s(m, d);
    h.fall = d.fall;
    return h;
}

} // namespace wof
