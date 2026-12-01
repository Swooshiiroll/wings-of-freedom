#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/dashboard.hpp"

namespace wof {

// Needle wag (design/dashboard.md): the pre-war panel's airspeed and climb needles, compass card,
// turn needle and slip ball lag a change, swing past it and settle, and quiver with the engine and
// the airflow. It only reads the panel's readings, so the simulation is the same with it or
// without. Each player has their own.

// tuning.txt `look.wag_*`, all (start) values.
struct WagParams {
    float quiver_px = 1.5f;  // the sway's width at a needle's tip, flat out
    float quiver_hz = 1.4f;  // its main wave, times a second (a second one is 2.3 times quicker)
    float rpm_share = 0.6f;  // how much of it comes from the revs; the rest from airspeed
    float full_mph = 250.0f; // the speed that gives airspeed's whole share
    float overshoot = 0.25f; // how far past a new reading a needle swings, as a share of the change
    float settle_s = 0.5f;   // and how soon it has settled
    float ball_kick =
        0.25f; // the slip ball slides by this many seconds of the turn needle's travel

    friend constexpr bool operator==(const WagParams&, const WagParams&) = default;
};

// How far the sway throws a tip either way, pixels, when it has caught up with the revs and the
// airspeed.
[[nodiscard]] float quiver_reach(const PanelState& s, const WagParams& p) noexcept;

class NeedleWag {
  public:
    // Steps the springs once for each tick since the last call (`s.tick`). The first call, and one
    // after a break (a new run), puts them on the readings, so nothing swings in from zero.
    void update(const PanelState& s, const WagParams& p) noexcept;

    // Puts the wag on the panel's readings: none if `on` is false, on the jet's panel, or wrecked.
    void apply(PanelState& s, const WagParams& p, bool on) const noexcept;

  private:
    struct Spring {
        float at = 0.0f;
        float speed = 0.0f;
    };
    static constexpr std::size_t kChannels = 5;

    std::array<Spring, kChannels> springs_{};
    float turned_ = 0.0f; // the turn needle's last place, -1..1
    float reach_ = 0.0f;  // how far the sway throws a tip now: it follows quiver_reach smoothly
    std::uint32_t tick_ = 0;
    bool ready_ = false;
};

} // namespace wof
