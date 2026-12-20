#pragma once

#include <array>
#include <cstdint>

#include "core/body.hpp"
#include "core/plane_rules.hpp"
#include "core/planes.hpp"

namespace wof {

// How fast an engine turns: one rpm for the engine's sound and the dashboard's tachometer
// (design/sound_engine_model.md, Crank clock, rpm and load; #419, owner 2026-12-20). The revs are
// a share of the engine's own rated rpm, 1 at its rating: the tachometer reads that share, full at
// its last tick on every plane, and the sound multiplies it by the engine's rated rpm. Cosmetic,
// not the simulation's: each machine works the revs out from what every plane's state already
// carries (throttle, engines, airspeed), so nothing new goes over the network.

// How a plane's propeller takes its engine's power.
enum class PropKind : std::uint8_t {
    ConstantSpeed, // a governor holds the rpm near rated once the throttle is open; the throttle
                   // sets the boost, and a steep dive overspeeds it a little
    Fixed          // fixed or two-pitch: the rpm follows the throttle, and the airspeed with it
};

// Each plane's (owner, 2026-12-20, decided 4 and 28): fixed for the P-12E, P-26A, He 51B, Ar 65E,
// Bf 109B, Fury I, Gladiator I, Gauntlet II, Heyford, Do 23G and B-6A; constant-speed for the rest
// (the game's Hurricane I and Spitfire I are the 1940 Rotol standard on every step). The F-22A
// falls in the rest for now: its tachometer is the jet panel's throttle bar, and step 4 gives it
// a kind of its own, with spool lag, before its sound reads the revs.
[[nodiscard]] PropKind prop_kind(PlaneId plane) noexcept;

// (Start) values, tuning.txt's revs.*.
struct RevsParams {
    float idle_share = 1.0f / 6.0f; // a running engine at a closed throttle, of its rated rpm
    float govern_from = 0.15f;      // constant-speed: rated from this much throttle up
    float settle_s = 1.0f;          // the revs take about this long to reach a new aim (95%)
    float overspeed = 0.04f;        // constant-speed: this much over rated at the dive limit
    float fixed_wind = 0.3f;        // fixed: revs gained per top speed of airspeed past it
    float fixed_most = 1.15f;       // fixed: never more than this

    friend constexpr bool operator==(const RevsParams&, const RevsParams&) = default;
};

// What a plane's revs follow.
struct RevsInput {
    float throttle = 0.0f; // 0..1
    std::array<bool, 2> running{true, false};
    float speed_u_s = 0.0f;
    float level_u_s = 1.0f; // full throttle levels off here (FlightParams::max_level_u_s)
    float dive_u_s = 1.0f;  // and the dive limit (FlightParams::dive_limit_u_s)
    PropKind prop = PropKind::ConstantSpeed;
};
[[nodiscard]] RevsInput revs_input(const Body& b, const PlaneRules& pr) noexcept;

// Where an engine's revs are heading. Stopped: 0. Constant-speed: from idle_share at a closed
// throttle up to 1 at govern_from and above, then up to overspeed more as the airspeed goes from
// the level top speed to the dive limit. Fixed: from idle_share at a closed throttle to 1 at full,
// plus fixed_wind per top speed of airspeed past the level top speed (less below it, in a climb),
// held to idle_share..fixed_most.
[[nodiscard]] float revs_aim(const RevsInput& in, bool running, const RevsParams& p) noexcept;

// How hard an engine works, 0..1 (the sound's loudness and roughness): its throttle, or 0 stopped.
[[nodiscard]] float engine_load(float throttle, bool running) noexcept;

// A plane's two engines' revs, following their aims over settle_s rather than at once. A pure
// function of the ticks it's given, so a screenshot is always the same: the first update, or one
// after a break (a jump back, or more than a second between), starts on the aim.
class EngineRevs {
  public:
    void update(const RevsInput& in, std::uint32_t tick, const RevsParams& p) noexcept;
    [[nodiscard]] float revs(int engine) const noexcept;
    [[nodiscard]] const std::array<float, 2>& all() const noexcept { return revs_; }

  private:
    std::array<float, 2> revs_{};
    std::uint32_t tick_ = 0;
    bool ready_ = false;
};

} // namespace wof
