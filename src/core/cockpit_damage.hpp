#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "core/body.hpp"
#include "core/damage.hpp"
#include "core/dashboard.hpp"
#include "core/rng.hpp"

namespace wof {

// Cockpit damage (design/dashboard.md): the marks your plane's damage leaves on the panel, how
// they upset the gauges, and the wreck when you're shot down. It only reads the plane, and has its
// own random numbers, so the simulation is the same with it or without. Each player has their own.

// Options: Cockpit damage.
enum class CockpitMode : std::uint8_t {
    Full,      // marks, and cracked gauges read badly
    LooksOnly, // marks only
    Off,       // no marks; the death screen still shows
};
inline constexpr int kCockpitModes = 3;

// tuning.txt `cockpit.*`, all (start) values.
struct CockpitParams {
    float mark_step = 0.08f;    // a mark for each of this share of your hit points lost
    float gauge_share = 0.5f;   // of the marks that crack a gauge rather than the bare panel
    float tear_share = 0.4f;    // from this damage on, the panel tears rather than holes
    float second_share = 0.35f; // a cracked gauge's faults go up a level at this damage,
    float third_share = 0.6f;   // and again at this

    friend constexpr bool operator==(const CockpitParams&, const CockpitParams&) = default;
};

// The share of its hit points a plane has lost, the pilot's wounds counted in: 0 whole, 1 gone.
// `d` is the plane's own damage numbers.
[[nodiscard]] float damage_share(const Body& b, const DamageParams& d) noexcept;

// Shot down: going down, or its flight ended any way but getting home.
[[nodiscard]] bool wrecked(const Body& b) noexcept;

struct CockpitMark {
    bool on_gauge = false;
    Gauge gauge = Gauge::Airspeed; // on_gauge: which is cracked
    bool tear = false;             // else: torn metal rather than a bullet hole,
    std::uint8_t spot = 0;         // and which place on the panel
    std::uint8_t variant = 0;      // which picture

    friend constexpr bool operator==(const CockpitMark&, const CockpitMark&) = default;
};

class CockpitDamage {
  public:
    explicit CockpitDamage(std::uint64_t seed = 0) noexcept : rng_(seed) {}

    // Adds marks as the damage grows; a mended plane's are cleared.
    void update(const Body& b, const DamageParams& d, const CockpitParams& p);

    // Puts the marks and their faults on the panel's readings (`s.tick` times the faults), or,
    // shot down, wrecks it.
    void apply(PanelState& s, const CockpitParams& p, CockpitMode mode, bool shot_down);

    [[nodiscard]] const std::vector<CockpitMark>& marks() const noexcept { return marks_; }
    // How badly a gauge misbehaves, 0 (whole) to 3: each crack on it, and the plane's damage.
    [[nodiscard]] int fault_level(Gauge g, const CockpitParams& p) const noexcept;

  private:
    std::vector<CockpitMark> marks_;
    Rng rng_;
    float share_ = 0.0f;
    // Each gauge's last good reading, which it shows while stuck.
    std::array<std::array<float, 3>, kGauges> held_{};
};

} // namespace wof
