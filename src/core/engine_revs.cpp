#include "core/engine_revs.hpp"

#include <algorithm>
#include <cmath>

#include "core/world.hpp"

namespace wof {
namespace {

// Longer than this between updates: start afresh.
constexpr auto kBreakTicks = static_cast<std::uint32_t>(kTicksPerSecond);

} // namespace

PropKind prop_kind(PlaneId plane) noexcept {
    switch (plane) {
    case PlaneId::P12E:
    case PlaneId::P26A:
    case PlaneId::He51B:
    case PlaneId::Ar65E:
    case PlaneId::Bf109B:
    case PlaneId::Fury1:
    case PlaneId::Gladiator1:
    case PlaneId::Gauntlet2:
    case PlaneId::Heyford:
    case PlaneId::Do23G:
    case PlaneId::B6A:
        return PropKind::Fixed;
    default:
        return PropKind::ConstantSpeed;
    }
}

RevsInput revs_input(const Body& b, const PlaneRules& pr) noexcept {
    RevsInput in;
    in.throttle = b.throttle;
    const bool twin = b.damage.engines > 1;
    in.running = {b.engine_on && b.damage.engine > 0.0f,
                  twin && b.engine_on && b.damage.engine2 > 0.0f};
    in.speed_u_s = b.speed_u_s;
    in.level_u_s = pr.flight.max_level_u_s;
    in.dive_u_s = pr.flight.dive_limit_u_s;
    in.prop = prop_kind(static_cast<PlaneId>(b.type));
    return in;
}

float revs_aim(const RevsInput& in, bool running, const RevsParams& p) noexcept {
    if (!running) {
        return 0.0f;
    }
    const float idle = std::clamp(p.idle_share, 0.0f, 1.0f);
    const float throttle = std::clamp(in.throttle, 0.0f, 1.0f);
    const float level = std::max(1.0f, in.level_u_s);
    if (in.prop == PropKind::Fixed) {
        const float wind = std::max(0.0f, p.fixed_wind) * (in.speed_u_s / level - 1.0f);
        const float aim = idle + (1.0f - idle) * throttle + wind;
        return std::clamp(aim, idle, std::max(1.0f, p.fixed_most));
    }
    // Governed from govern_from up; at 0, from any opening. Closed, it idles either way.
    const float open = p.govern_from > 0.0f ? std::min(1.0f, throttle / p.govern_from)
                       : throttle > 0.0f    ? 1.0f
                                            : 0.0f;
    const float span = std::max(1.0f, in.dive_u_s - level);
    const float dive = std::clamp((in.speed_u_s - level) / span, 0.0f, 1.0f);
    return idle + (1.0f - idle) * open + std::max(0.0f, p.overspeed) * dive * open;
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
