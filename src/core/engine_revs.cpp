#include "core/engine_revs.hpp"

#include <algorithm>
#include <cmath>

#include "core/world.hpp"

namespace wof {
namespace {

// Longer than this between updates: start afresh.
constexpr auto kBreakTicks = static_cast<std::uint32_t>(kTicksPerSecond);

} // namespace

bool engine_running(const Body& b) noexcept {
    return b.outcome == Outcome::Flying && b.engine_on;
}

RevsInput revs_input(const Body& b) noexcept {
    RevsInput in;
    in.throttle = b.throttle;
    const bool on = engine_running(b);
    const bool twin = b.damage.engines > 1;
    in.running = {on && b.damage.engine > 0.0f, twin && on && b.damage.engine2 > 0.0f};
    return in;
}

float idle_share_of(int idle_rpm, int rated_rpm, float fallback) noexcept {
    if (idle_rpm <= 0 || rated_rpm <= 0) {
        return fallback;
    }
    return std::clamp(static_cast<float>(idle_rpm) / static_cast<float>(rated_rpm), 0.0f, 1.0f);
}

float revs_aim(const RevsInput& in, bool running, const RevsParams& p) noexcept {
    if (!running) {
        return 0.0f;
    }
    if (in.race > 0.0f) {
        return in.race;
    }
    const float idle = std::clamp(in.idle_share >= 0.0f ? in.idle_share : p.idle_share, 0.0f, 1.0f);
    const float throttle = std::clamp(in.throttle, 0.0f, 1.0f);
    return idle + (1.0f - idle) * throttle;
}

float engine_load(float throttle, bool running) noexcept {
    return running ? std::clamp(throttle, 0.0f, 1.0f) : 0.0f;
}

void EngineRevs::update(const RevsInput& in, std::uint32_t tick, const RevsParams& p) noexcept {
    const std::array<float, 2> aim{revs_aim(in, in.running[0], p), revs_aim(in, in.running[1], p)};
    if (!ready_ || tick < tick_ || tick - tick_ > kBreakTicks) {
        revs_ = aim;
        tick_ = tick;
        ready_ = true;
        return;
    }
    const std::uint32_t ticks = tick - tick_;
    if (ticks == 0u) {
        return;
    }
    // Three time constants to 95%.
    const float tau = std::max(0.01f, p.settle_s) / 3.0f;
    const float follow =
        1.0f - std::exp(-static_cast<float>(ticks) / (tau * static_cast<float>(kTicksPerSecond)));
    for (std::size_t e = 0; e < revs_.size(); ++e) {
        revs_[e] += (aim[e] - revs_[e]) * follow;
    }
    tick_ = tick;
}

float EngineRevs::revs(int engine) const noexcept {
    return engine == 1 ? revs_[1] : revs_[0];
}

} // namespace wof
