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

// Whether a plane's engines can be heard and turn at all: flying (not crashed, landed or gone) and
// switched on. The one rule for the sound and the tachometer (design/sound_engine_model.md, step 4,
// Running): an engine sounds and its needle reads only while this holds, and each engine of a twin
// only while it isn't shot out too (revs_input).
[[nodiscard]] bool engine_running(const Body& b) noexcept;

// What a plane's revs follow.
struct RevsInput {
    float throttle = 0.0f; // 0..1
    std::array<bool, 2> running{true, false};
    // Its engine's idle as a share of its rated rpm (idle_share_of: its family's spec's `rpm idle`
    // over its row's rated rpm, so the needle and the sound idle together); below 0,
    // RevsParams::idle_share.
    float idle_share = -1.0f;
    // Over 0: a falling plane's good engine racing (#410): its revs head for this share of its
    // rating, whatever the throttle. The sound's alone, never the tachometer's.
    float race = 0.0f;
};
// A plane's: its throttle, and each engine running (engine_running, and that engine not shot out).
// Its idle share is left to the caller, who knows its engine (idle_share_of).
[[nodiscard]] RevsInput revs_input(const Body& b) noexcept;

// An engine's idle share: `idle_rpm` (its family's spec's; 0 for none) over `rated_rpm` (its row's;
// 0 for none, the jet), else `fallback` (RevsParams::idle_share).
[[nodiscard]] float idle_share_of(int idle_rpm, int rated_rpm, float fallback) noexcept;

// Where an engine's revs are heading: 0 stopped, else from its idle share (RevsInput::idle_share,
// else RevsParams::idle_share) at a closed throttle up to 1 (rated) at full, in a straight line
// with the throttle, and never past it.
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
