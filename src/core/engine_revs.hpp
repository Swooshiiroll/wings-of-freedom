#pragma once

#include <array>
#include <cstdint>

#include "core/body.hpp"

namespace wof {

// How fast an engine turns: one rpm for the engine's sound and the dashboard's tachometer
// (design/sound_engine_model.md, Crank clock, rpm and load; #419, owner 2026-12-20). The revs are
// a share of the engine's own rated rpm, 1 at its rating: the tachometer reads that share, full at
// its last tick on every plane, and the sound multiplies it by the engine's rated rpm. They scale
// with the throttle on every plane, full throttle the highest (owner, 2026-12-20: "keep the max
// throttle the highest rpm for engines and scale it that way"), with no governor, dive overspeed
// or windmilling. Cosmetic, not the simulation's: each machine works the revs out from what every
// plane's state already carries (throttle, engines), so nothing new goes over the network.

// (Start) values, tuning.txt's revs.*.
struct RevsParams {
    float idle_share = 1.0f / 6.0f; // a running engine at a closed throttle, of its rated rpm
    float settle_s = 1.0f;          // the revs take about this long to reach a new aim (95%)

    friend constexpr bool operator==(const RevsParams&, const RevsParams&) = default;
};

// What a plane's revs follow.
struct RevsInput {
    float throttle = 0.0f; // 0..1
    std::array<bool, 2> running{true, false};
};
[[nodiscard]] RevsInput revs_input(const Body& b) noexcept;

// Where an engine's revs are heading: 0 stopped, else from idle_share at a closed throttle up to
// 1 (rated) at full, in a straight line with the throttle, and never past it.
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
