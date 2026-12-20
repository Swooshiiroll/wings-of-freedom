#include "core/cockpit_damage.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <numeric>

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
                                              {270, 60},
                                              {378, 62},
                                              {282, 59},
                                              {300, 60},
                                              {320, 56},
                                              {334, 62},
                                              {386, 50},
                                              {390, 62},
                                              {36, 34}}};
constexpr std::array<Spot, 6> kTearSpots = {
    {{178, 59}, {36, 52}, {292, 59}, {322, 56}, {386, 54}, {126, 36}}};

// The jet's: bare metal between its screens.
constexpr std::array<Spot, 8> kJetHoleSpots = {
    {{58, 20}, {58, 52}, {104, 8}, {171, 66}, {309, 8}, {354, 40}, {400, 20}, {400, 60}}};
constexpr std::array<Spot, 5> kJetTearSpots = {
    {{58, 62}, {104, 62}, {310, 62}, {354, 12}, {400, 42}}};

// The instruments that can crack, by panel. The pre-war panel's are every gauge before the radar;
// the jet's are one to a screen.
constexpr std::array<Gauge, 14> kWarGauges = {
    Gauge::Airspeed, Gauge::Altimeter, Gauge::Compass, Gauge::TurnBank, Gauge::Climb,
    Gauge::Pitch,    Gauge::Target,    Gauge::Tach,    Gauge::Fuel,     Gauge::Oil,
    Gauge::Clock,    Gauge::Ammo,      Gauge::Bombs,   Gauge::Runway};
constexpr std::array<Gauge, 8> kJetGauges = {Gauge::Airspeed, Gauge::Altimeter, Gauge::Compass,
                                             Gauge::Pitch,    Gauge::Target,    Gauge::Tach,
                                             Gauge::Clock,    Gauge::Radar};

constexpr int kPanelVariants = 3;
constexpr int kNeedleStick = 180; // ticks: a stuck gauge's spells
constexpr int kCutSpell = 12;     // ticks: a cut-out's
constexpr int kJitterSpell = 3;

// A repeatable roll for a gauge in one spell of time.
[[nodiscard]] std::uint32_t roll(Gauge g, std::uint32_t spell, std::uint64_t salt) noexcept {
    return static_cast<std::uint32_t>(
        hash2(0, static_cast<int>(g), static_cast<int>(spell), salt) >> 32u);
}

// Whether an ammunition counter's drum (0 the left) shows a digit of so many rounds rather than a
// leading zero. A count of 0 shows one digit, on the right drum.
[[nodiscard]] bool shows_digit(int rounds, int drum) noexcept {
    int left = std::clamp(rounds, 0, kAmmoCounterMax);
    int shown = 1;
    while (left >= 10) {
        left /= 10;
        ++shown;
    }
    return drum >= kAmmoDrums - shown;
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
    case Gauge::Tach: // the revs, and the jet's engine reading (its throttle)
        return {s.throttle, s.revs[0], s.revs[1]};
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
    case Gauge::Runway:
        return {s.runway_closed_s, 0.0f, 0.0f};
    case Gauge::Radar:
        return {}; // its picture is held apart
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
        s.revs = {v[1], v[2]};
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
    case Gauge::Runway:
        s.runway_closed_s = v[0];
        break;
    case Gauge::Radar:
        break;
    }
}

} // namespace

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

void CockpitDamage::update(const Body& b, const DamageParams& d, const CockpitParams& p,
                           PanelKind panel) {
    const bool jet = panel == PanelKind::Jet;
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
            m.gauge =
                jet ? kJetGauges[rng_.next_below(static_cast<std::uint32_t>(kJetGauges.size()))]
                    : kWarGauges[rng_.next_below(static_cast<std::uint32_t>(kWarGauges.size()))];
            m.variant = static_cast<std::uint8_t>(rng_.next_below(kCrackVariants));
        } else {
            // Torn once the damage this mark stands for is heavy.
            m.tear = static_cast<float>(marks_.size() + 1) * step >= p.tear_share;
            const std::size_t holes = jet ? kJetHoleSpots.size() : kHoleSpots.size();
            const std::size_t tears = jet ? kJetTearSpots.size() : kTearSpots.size();
            const auto spots = static_cast<std::uint32_t>(m.tear ? tears : holes);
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

void CockpitDamage::freeze_drums(PanelState& s, int level) {
    if (level <= 0) {
        if (frozen_ != std::array<std::uint8_t, 3>{}) {
            // Mended: every drum turns again, and the next crack picks its drums afresh, so it
            // isn't always the same number that breaks (owner, 2026-12-02).
            salt_ = splitmix64(salt_);
        }
        frozen_ = {}; // whole, or mended: every drum turns again
        return;
    }
    // The worse the crack, the more drums freeze (one, two, three, never all five), in an order
    // this run picked at random. Only a drum showing a digit freezes, never one showing a leading
    // zero, so every crack sticks a number you can see; a count with fewer such drums than the
    // crack wants freezes all it has (owner, 2026-12-05). Each counter picks from its own count's
    // drums. A drum freezes on the digit it showed when it froze, and never changes again (owner,
    // 2026-12-02).
    const int want = std::min(level, kAmmoDrums - 1);
    std::array<int, kAmmoDrums> order{};
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [this](int a, int b) {
        return splitmix64(salt_ + static_cast<std::uint64_t>(a)) <
               splitmix64(salt_ + static_cast<std::uint64_t>(b));
    });
    for (std::size_t row = 0; row < s.ammo.size(); ++row) {
        const int rounds = s.ammo[row].rounds;
        std::uint8_t& frozen = frozen_[row];
        int stuck = std::popcount(static_cast<unsigned>(frozen));
        for (std::size_t i = 0; i < order.size() && stuck < want; ++i) {
            const int drum = order[i];
            if (((frozen >> drum) & 1u) == 0u && shows_digit(rounds, drum)) {
                frozen = static_cast<std::uint8_t>(frozen | (1u << drum));
                frozen_digit_[row][static_cast<std::size_t>(drum)] =
                    static_cast<std::uint8_t>(ammo_digit(rounds, drum));
                ++stuck;
            }
        }
        int shown = 0;
        for (int drum = 0; drum < kAmmoDrums; ++drum) {
            shown = shown * 10 + (((frozen >> drum) & 1u) != 0u
                                      ? frozen_digit_[row][static_cast<std::size_t>(drum)]
                                      : ammo_digit(rounds, drum));
        }
        s.ammo[row].rounds = shown;
    }
}

void CockpitDamage::apply(PanelState& s, const CockpitParams& p, CockpitMode mode, bool shot_down) {
    if (shot_down) {
        s.wrecked = true; // the wreck has its own twitching: no wag on top
        s.wag_deg = {};
        s.quiver_px = {};
        s.ball_wag = 0.0f;
        s.ball_quiver_px = 0.0f;
        return;
    }
    if (mode == CockpitMode::Off) {
        return;
    }
    s.diagram_cracks = share_ >= 2.0f * p.diagram_share ? 2 : share_ >= p.diagram_share ? 1 : 0;
    for (const CockpitMark& m : marks_) {
        if (m.on_gauge) {
            s.crack[static_cast<std::size_t>(m.gauge)] = static_cast<std::uint8_t>(m.variant + 1);
        } else {
            const bool jet = s.panel == PanelKind::Jet;
            const Spot at = m.tear ? (jet ? kJetTearSpots[m.spot % kJetTearSpots.size()]
                                          : kTearSpots[m.spot % kTearSpots.size()])
                                   : (jet ? kJetHoleSpots[m.spot % kJetHoleSpots.size()]
                                          : kHoleSpots[m.spot % kHoleSpots.size()]);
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
            s.wag_deg[at] = 0.0f; // held still: no wag either
            s.quiver_px[at] = 0.0f;
            if (g == Gauge::TurnBank) {
                s.ball_wag = 0.0f;
                s.ball_quiver_px = 0.0f;
            }
        } else {
            held_[at] = read(s, g);
        }
        if (g == Gauge::Radar) { // a stuck scope shows an old picture
            if (stuck) {
                s.radar = held_radar_;
            } else {
                held_radar_ = s.radar;
            }
        }
        if (g == Gauge::Ammo) { // some of its drums stick on the digits they showed
            freeze_drums(s, level);
        }
        // A stuck gauge holds still: no jitter, no cutting out.
        if (level == 0 || stuck) {
            continue;
        }
        GaugeFault& fault = s.fault[at];
        if (!digits(g)) {
            const float amplitude = 3.0f * static_cast<float>(level);
            const auto spread = static_cast<float>(roll(g, s.tick / kJitterSpell, 2) % 2001u);
            fault.jitter_deg = (spread / 1000.0f - 1.0f) * amplitude;
        }
        // The bomb lamps blink from the first level, and the jet's glass screens cut out from the
        // second. The pre-war panel's gauges, compass and clock are physical dials and never go
        // black (owner, 2026-12-02): they jitter, and can stick. The ammunition counter's drums
        // stick on a digit instead (freeze_drums).
        const bool can_cut = g == Gauge::Bombs || s.panel == PanelKind::Jet;
        const std::uint32_t one_in = level >= 3 ? 5u : 8u;
        if (can_cut && (level >= 2 || digits(g)) && roll(g, s.tick / kCutSpell, 3) % one_in == 0) {
            fault.blank = true;
        }
    }
}

} // namespace wof
