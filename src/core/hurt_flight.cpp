#include "core/hurt_flight.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/damage.hpp"
#include "core/flight.hpp"
#include "core/iso.hpp"
#include "core/planes.hpp"
#include "core/view_xf.hpp"

namespace wof {
namespace {

constexpr float kHeight = 160.0f; // u: over the ground (and 8,000 ft)
constexpr float kDive = -45.0f;
constexpr float kFallS = 5.0f;            // from its trouble to the ground
constexpr float kFall = kHeight / kFallS; // u of height a second
constexpr float kPastS = 1.8f;            // from its trouble to when it's by you

bool falls(Trouble t) noexcept {
    return t == Trouble::Howling || t == Trouble::FallingDead;
}

} // namespace

const char* trouble_word(Trouble t) noexcept {
    switch (t) {
    case Trouble::Rough:
        return "ROUGH";
    case Trouble::Knocking:
        return "KNOCKING";
    case Trouble::NearlyDead:
        return "NEARLY DEAD";
    case Trouble::ShotOut:
        return "SHOT OUT";
    case Trouble::BurntOut:
        return "BURNT OUT";
    case Trouble::OutOfFuel:
        return "OUT OF FUEL";
    case Trouble::TankRuptured:
        return "TANK RUPTURED";
    case Trouble::Howling:
        return "FALLING, ENGINE GOOD";
    case Trouble::FallingDead:
        return "FALLING, ENGINE DEAD";
    }
    return "";
}

HurtFlight::HurtFlight(const Rules& rules, PlaneId plane, Outfit outfit, Trouble trouble, From from,
                       float throttle)
    : rules_(rules), trouble_(trouble), from_(from) {
    Body b;
    b.type = static_cast<std::uint8_t>(plane);
    b.fit = static_cast<std::int8_t>(rules_.add_fit({plane, outfit}));
    b.z = kHeight;
    b.heading_deg = 90.0f; // along +x
    b.throttle = std::clamp(throttle, 0.0f, 1.0f);
    repair(b, plane_of(rules_, b).damage);
    b.speed_u_s = 0.85f * plane_of(rules_, b).flight.max_level_u_s;
    if (from != From::Yours) {
        // You, whole, in a Hurricane I beside it; or it comes at you from ahead and above.
        Body you = b;
        you.type = static_cast<std::uint8_t>(PlaneId::Hurricane1);
        you.fit = -1;
        repair(you, plane_of(rules_, you).damage);
        bodies_.push_back(you);
        b.y += from == From::Past ? 60.0f : 40.0f;
        if (from == From::Past) {
            b.x += (kWhole + kPastS) * (you.speed_u_s + b.speed_u_s);
            b.z += kPastS * kFall;
            b.heading_deg = 270.0f;
        }
    }
    bodies_.push_back(b);
}

float HurtFlight::length_s() const noexcept {
    if (from_ != From::Yours && trouble_ >= Trouble::ShotOut && !falls(trouble_)) {
        return kWhole + 4.5f; // (its glide isn't heard)
    }
    switch (trouble_) {
    case Trouble::Rough:
    case Trouble::Knocking:
        return kWhole + 5.0f;
    case Trouble::NearlyDead:
        // Long enough for some of its coughs to backfire; the jet has none that do.
        return kWhole +
               (body_engine(bodies_.back(), rules_).family == EngineFamily::Jet ? 5.0f : 10.0f);
    case Trouble::OutOfFuel:
        return kWhole + 10.0f;
    case Trouble::ShotOut:
    case Trouble::BurntOut:
    case Trouble::TankRuptured:
        return kWhole + 8.0f;
    case Trouble::Howling:
    case Trouble::FallingDead:
        break;
    }
    return kWhole + kFallS + (from_ == From::Past ? kPastS : 0.0f) + 0.5f;
}

Listener HurtFlight::listener(HearMode mode) const {
    const Body& you = bodies_.front();
    Listener l;
    l.you = 0;
    l.eye = 0;
    l.xf = make_view(to_screen(you.x, you.y, you.z), you.z, 600.0f, 0.25f, 640, 360);
    l.view_w = 640.0f;
    l.mode = mode;
    return l;
}

SoundParams HurtFlight::heard_with(SoundParams p) const noexcept {
    if (from_ != From::Yours) {
        // (another's is a share of your own: that share the more, so it's heard as it is)
        constexpr float kHush = 1e-6f;
        p.own_engine *= kHush;
        p.sim_own_engine *= kHush;
        p.other_engines /= kHush;
    }
    return p;
}

void HurtFlight::strike(Body& b) {
    Damage& d = b.damage;
    const DamageParams& full = plane_of(rules_, b).damage;
    float& engine = d.engines > 1 ? d.engine2 : d.engine;
    const std::size_t e = d.engines > 1 ? 1 : 0;
    const auto stops = [&](EngineStop why) {
        b.engine_on = false;
        d.stopped = why;
    };
    switch (trouble_) {
    case Trouble::Rough:
        engine = 0.5f * full.engine_hp;
        break;
    case Trouble::Knocking:
        engine = 0.25f * full.engine_hp;
        break;
    case Trouble::NearlyDead:
        engine = 0.03f * full.engine_hp;
        break;
    case Trouble::ShotOut:
    case Trouble::BurntOut:
        engine = 0.0f;
        d.burning[e] = trouble_ == Trouble::BurntOut;
        if (d.engines < 2) {
            d.burned = d.burning[e];
            stops(d.burned ? EngineStop::BurnedOut : EngineStop::ShotOut);
        }
        break;
    case Trouble::OutOfFuel:
        break; // (tick burns it)
    case Trouble::TankRuptured:
        d.fuselage = 0.0f;
        b.fuel = 0.0f;
        stops(EngineStop::TankRuptured);
        break;
    case Trouble::Howling:
    case Trouble::FallingDead:
        if (trouble_ == Trouble::FallingDead) {
            d.engine = 0.0f;
            d.engine2 = 0.0f;
        }
        b.engine_on = false;
        d.going_down = true;
        d.fall = trouble_ == Trouble::Howling ? Fall::Pilot : Fall::Engine;
        d.course_deg = b.heading_deg;
        d.dive_deg = kDive;
        break;
    }
}

void HurtFlight::tick() {
    constexpr float kDt = 1.0f / static_cast<float>(kTicksPerSecond);
    ++tick_;
    Body& b = bodies_.back();
    const FlightParams& f = plane_of(rules_, b).flight;
    if (tick_ == static_cast<std::uint32_t>((kWhole - 0.05f) * kTicksPerSecond) &&
        trouble_ == Trouble::BurntOut) {
        // On fire, the last of it going a sliver at a time.
        (b.damage.engines > 1 ? b.damage.engine2 : b.damage.engine) = 0.2f;
        b.damage.burning[b.damage.engines > 1 ? 1 : 0] = true;
    }
    if (tick_ == static_cast<std::uint32_t>(kWhole * kTicksPerSecond)) {
        strike(b);
    }
    if (trouble_ == Trouble::OutOfFuel && b.engine_on) {
        // Its fuel as the game burns it (core/flight.cpp), three seconds of yours left as its
        // trouble comes, and another's run out.
        b.fuel = 1.0f;
        const float left = (from_ == From::Yours ? 3.0f : 0.0f) + kWhole - seconds();
        b.fuel = std::max(0.0f, left / fuel_left_s(b, rules_));
        if (b.fuel <= 0.0f) {
            b.engine_on = false;
            b.damage.stopped = EngineStop::OutOfFuel;
        }
    }
    for (Body& each : bodies_) {
        if (each.outcome != Outcome::Flying) {
            continue;
        }
        const Damage& d = each.damage;
        if (d.going_down) {
            each.speed_u_s = std::min(f.dive_limit_u_s, each.speed_u_s + 45.0f * kDt);
        } else if (!each.engine_on) {
            // Gliding: slower and slower, to a little under half.
            each.speed_u_s += (0.45f * f.max_level_u_s - each.speed_u_s) * 0.25f * kDt;
        }
        const float dir = each.heading_deg > 180.0f ? -1.0f : 1.0f;
        const float path = d.going_down ? std::cos(kDive * 0.0174533f) : 1.0f;
        each.x += dir * each.speed_u_s * path * kDt;
        if (d.going_down) {
            each.z = std::max(0.0f, each.z - kFall * kDt);
            if (falls(trouble_) && each.z <= 0.0f) {
                each.outcome = Outcome::ShotDown;
            }
        }
    }
}

} // namespace wof
