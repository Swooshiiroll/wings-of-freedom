#include "core/cockpit_damage.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/hash.hpp"

namespace wof {
namespace {

struct Spot {
    std::int16_t x;
    std::int16_t y;
};

// Bare metal on the shipped panel, where holes and tears go (panel pixels).
constexpr std::array<Spot, 13> kHoleSpots = {{{110, 36},
                                              {140, 36},
                                              {172, 60},
                                              {190, 60},
                                              {240, 59},
                                              {258, 60},
                                              {282, 59},
                                              {300, 60},
                                              {320, 56},
                                              {334, 62},
                                              {386, 50},
                                              {390, 62},
                                              {36, 34}}};
constexpr std::array<Spot, 6> kTearSpots = {
    {{178, 59}, {250, 59}, {292, 59}, {322, 56}, {386, 54}, {126, 36}}};

constexpr int kPanelVariants = 3;
constexpr int kNeedleStick = 180; // ticks: a stuck gauge's spells
constexpr int kCutSpell = 12;     // ticks: a cut-out's
constexpr int kJitterSpell = 3;

// A repeatable roll for a gauge in one spell of time.
[[nodiscard]] std::uint32_t roll(Gauge g, std::uint32_t spell, std::uint64_t salt) noexcept {
    return static_cast<std::uint32_t>(
        hash2(0, static_cast<int>(g), static_cast<int>(spell), salt) >> 32u);
}

// Gauges that are digits or lamps: they blank rather than jitter.
[[nodiscard]] bool digits(Gauge g) noexcept {
    return g == Gauge::Ammo || g == Gauge::Bombs;
}

using Reading = std::array<float, 3>;

[[nodiscard]] Reading read(const PanelState& s, Gauge g) noexcept {
    const auto f = [](int v) { return static_cast<float>(v); };
    switch (g) {
    case Gauge::Airspeed:
        return {s.speed_mph, 0.0f, 0.0f};
    case Gauge::Altimeter:
        return {s.height_u, 0.0f, 0.0f};
    case Gauge::Compass:
        return {s.heading_deg, 0.0f, 0.0f};
    case Gauge::TurnBank:
        return {s.turn_deg_s, 0.0f, 0.0f};
    case Gauge::Climb:
        return {s.vz_u_s, 0.0f, 0.0f};
    case Gauge::Pitch:
        return {s.pitch_deg, 0.0f, 0.0f};
    case Gauge::Target:
        return {s.aim_turn_deg, s.aim_pitch_deg, s.target_ft};
    case Gauge::Tach:
        return {s.throttle, 0.0f, 0.0f};
    case Gauge::Fuel:
        return {s.fuel, 0.0f, 0.0f};
    case Gauge::Oil:
        return {s.engine_share[0], s.engine_share[1], 0.0f};
    case Gauge::Clock:
        return {s.run_s, f(s.clock_h), f(s.clock_m)};
    case Gauge::Ammo:
        return {f(s.ammo[0].rounds), f(s.ammo[1].rounds), f(s.ammo[2].rounds)};
    case Gauge::Bombs:
        return {f(s.bombs), 0.0f, 0.0f};
    }
    return {};
}

void write(PanelState& s, Gauge g, const Reading& v) noexcept {
    const auto n = [](float x) { return static_cast<int>(std::lround(x)); };
    switch (g) {
    case Gauge::Airspeed:
        s.speed_mph = v[0];
        break;
    case Gauge::Altimeter:
        s.height_u = v[0];
        break;
    case Gauge::Compass:
        s.heading_deg = v[0];
        break;
    case Gauge::TurnBank:
        s.turn_deg_s = v[0];
        break;
    case Gauge::Climb:
        s.vz_u_s = v[0];
        break;
    case Gauge::Pitch:
        s.pitch_deg = v[0];
        break;
    case Gauge::Target:
        s.aim_turn_deg = v[0];
        s.aim_pitch_deg = v[1];
        s.target_ft = v[2];
        break;
    case Gauge::Tach:
        s.throttle = v[0];
        break;
    case Gauge::Fuel:
        s.fuel = v[0];
        break;
    case Gauge::Oil:
        s.engine_share = {v[0], v[1]};
        break;
    case Gauge::Clock:
        s.run_s = v[0];
        s.clock_h = n(v[1]);
        s.clock_m = n(v[2]);
        break;
    case Gauge::Ammo:
        for (std::size_t i = 0; i < s.ammo.size(); ++i) {
            s.ammo[i].rounds = n(v[i]);
        }
        break;
    case Gauge::Bombs:
        s.bombs = n(v[0]);
        break;
    }
}

} // namespace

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

bool wrecked(const Body& b) noexcept {
    switch (b.outcome) {
    case Outcome::Flying:
        return b.damage.going_down;
    case Outcome::ReturnedHome:
        return false;
    case Outcome::Crashed:
    case Outcome::LeftArea:
    case Outcome::ShotDown:
    case Outcome::PilotKilled:
        return true;
    }
    return false;
}

void CockpitDamage::update(const Body& b, const DamageParams& d, const CockpitParams& p) {
    share_ = damage_share(b, d);
    const float step = std::max(0.01f, p.mark_step);
    const auto want = static_cast<std::size_t>(share_ / step + 0.001f);
    if (want < marks_.size()) {
        marks_.resize(want); // mended
    }
    while (marks_.size() < want) {
        CockpitMark m;
        m.on_gauge = rng_.next_float() < p.gauge_share;
        if (m.on_gauge) {
            m.gauge = static_cast<Gauge>(rng_.next_below(kGauges));
            m.variant = static_cast<std::uint8_t>(rng_.next_below(kCrackVariants));
        } else {
            // Torn once the damage this mark stands for is heavy.
            m.tear = static_cast<float>(marks_.size() + 1) * step >= p.tear_share;
            const auto spots =
                static_cast<std::uint32_t>(m.tear ? kTearSpots.size() : kHoleSpots.size());
            // A place nothing has struck yet, while there is one.
            std::uint32_t at = rng_.next_below(spots);
            for (std::uint32_t tried = 0; tried < spots; ++tried) {
                const bool taken =
                    std::any_of(marks_.begin(), marks_.end(), [&](const CockpitMark& o) {
                        return !o.on_gauge && o.tear == m.tear && o.spot == at;
                    });
                if (!taken) {
                    break;
                }
                at = (at + 1) % spots;
            }
            m.spot = static_cast<std::uint8_t>(at);
            m.variant = static_cast<std::uint8_t>(rng_.next_below(kPanelVariants));
        }
        marks_.push_back(m);
    }
}

int CockpitDamage::fault_level(Gauge g, const CockpitParams& p) const noexcept {
    const auto cracks = std::count_if(marks_.begin(), marks_.end(), [g](const CockpitMark& m) {
        return m.on_gauge && m.gauge == g;
    });
    if (cracks == 0) {
        return 0;
    }
    const int worse = (share_ >= p.second_share ? 1 : 0) + (share_ >= p.third_share ? 1 : 0);
    return std::min(3, static_cast<int>(cracks) + worse);
}

void CockpitDamage::apply(PanelState& s, const CockpitParams& p, CockpitMode mode, bool shot_down) {
    if (shot_down) {
        s.wrecked = true;
        return;
    }
    if (mode == CockpitMode::Off) {
        return;
    }
    for (const CockpitMark& m : marks_) {
        if (m.on_gauge) {
            s.crack[static_cast<std::size_t>(m.gauge)] = static_cast<std::uint8_t>(m.variant + 1);
        } else {
            const Spot at = m.tear ? kTearSpots[m.spot % kTearSpots.size()]
                                   : kHoleSpots[m.spot % kHoleSpots.size()];
            s.panel_marks.push_back({at.x, at.y, m.tear, m.variant});
        }
    }
    if (mode == CockpitMode::LooksOnly) {
        return;
    }
    for (int i = 0; i < kGauges; ++i) {
        const auto g = static_cast<Gauge>(i);
        const auto at = static_cast<std::size_t>(i);
        const int level = fault_level(g, p);
        const bool stuck = level >= 3 && roll(g, s.tick / kNeedleStick, 1) % 3 == 0;
        if (stuck) {
            write(s, g, held_[at]);
        } else {
            held_[at] = read(s, g);
        }
        if (level == 0) {
            continue;
        }
        GaugeFault& fault = s.fault[at];
        if (!digits(g)) {
            const float amplitude = 3.0f * static_cast<float>(level);
            const auto spread = static_cast<float>(roll(g, s.tick / kJitterSpell, 2) % 2001u);
            fault.jitter_deg = (spread / 1000.0f - 1.0f) * amplitude;
        }
        // Needles cut out from the second level; digits and lamps blink from the first.
        const std::uint32_t one_in = level >= 3 ? 5u : 8u;
        if ((level >= 2 || digits(g)) && roll(g, s.tick / kCutSpell, 3) % one_in == 0) {
            fault.blank = true;
        }
    }
}

} // namespace wof
