#include "core/needle_wag.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/units.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

// What each spring follows.
enum Channel : std::size_t { kAirspeed, kCompass, kTurn, kClimb, kBall, kChannelCount };

constexpr int kSubsteps = 4;              // of a tick, so a stiff spring stays steady
constexpr std::uint32_t kBreakTicks = 30; // longer than this between calls: start afresh
constexpr float kStiffest = 60.0f;        // the springs' frequency tops out here (rad/s)
constexpr float kFullTurnDeg = 45.0f;     // the turn needle's whole swing (turn_angle)
constexpr float kReachSettleS = 0.4f;     // the sway takes this long to follow the revs and speed

// The shorter way round from heading a to heading b, in degrees.
[[nodiscard]] float short_way(float a, float b) noexcept {
    return std::remainder(b - a, 360.0f);
}

// A repeatable sway, -1..1, for one needle: a slow wave and a quicker, weaker one, a different
// phase for each needle so they don't move in step. A pure function of the tick.
[[nodiscard]] float shake(std::uint32_t tick, std::size_t which, float hz) noexcept {
    const double t = static_cast<double>(tick) / static_cast<double>(kTicksPerSecond);
    const double phase = static_cast<double>(which) * 1.7;
    const auto wave = [t](double rate, double shift) {
        return std::sin(2.0 * std::numbers::pi * std::fmod(t * rate, 1.0) + shift);
    };
    const double rate = static_cast<double>(std::max(0.0f, hz));
    return static_cast<float>(0.7 * wave(rate, phase) + 0.3 * wave(rate * 2.3, 2.3 * phase));
}

// Where each channel is now: the needles' angles, the heading and the ball's resting place.
[[nodiscard]] std::array<float, kChannelCount> readings(const PanelState& s) noexcept {
    const UnitSystem units = nation_units(s.nation);
    return {airspeed_angle(s.speed_mph, units), s.heading_deg, turn_angle(s.turn_deg_s),
            climb_angle(s.vz_u_s, units), ball_place(s)};
}

} // namespace

float quiver_reach(const PanelState& s, const WagParams& p) noexcept {
    const bool running = s.engine_running[0] || (s.engines > 1 && s.engine_running[1]);
    const float revs = engine_rpm(s.throttle, running) / 3000.0f;
    const float wind = std::clamp(s.speed_mph / std::max(1.0f, p.full_mph), 0.0f, 1.0f);
    const float mix = std::clamp(p.rpm_share, 0.0f, 1.0f);
    return 0.5f * p.quiver_px * (mix * revs + (1.0f - mix) * wind);
}

void NeedleWag::update(const PanelState& s, const WagParams& p) noexcept {
    static_assert(kChannels == kChannelCount);
    const float turned = turn_angle(s.turn_deg_s) / kFullTurnDeg;
    auto aim = readings(s);
    if (!ready_ || s.tick < tick_ || s.tick - tick_ > kBreakTicks) {
        for (std::size_t i = 0; i < kChannels; ++i) {
            springs_[i] = {aim[i], 0.0f};
        }
        turned_ = turned;
        reach_ = quiver_reach(s, p);
        tick_ = s.tick;
        ready_ = true;
        return;
    }
    const std::uint32_t ticks = s.tick - tick_;
    if (ticks == 0u) {
        return;
    }
    // The slip ball slides to the outside while the turn is changing.
    const float rate =
        (turned - turned_) * static_cast<float>(kTicksPerSecond) / static_cast<float>(ticks);
    aim[kBall] = std::clamp(aim[kBall] - p.ball_kick * rate, -1.0f, 1.0f);

    // A damped spring: the damping gives the overshoot asked for, the stiffness the settling time.
    const float over = std::clamp(p.overshoot, 0.0f, 0.9f);
    float damping = 1.0f;
    if (over > 0.001f) {
        const float l = std::log(over);
        damping = -l / std::sqrt(std::numbers::pi_v<float> * std::numbers::pi_v<float> + l * l);
    }
    const float stiff = std::min(kStiffest, 4.0f / (damping * std::max(0.05f, p.settle_s)));
    const float dt = 1.0f / static_cast<float>(kTicksPerSecond * kSubsteps);
    for (std::uint32_t n = 0; n < ticks * kSubsteps; ++n) {
        for (std::size_t i = 0; i < kChannels; ++i) {
            Spring& sp = springs_[i];
            const float error = i == kCompass ? short_way(sp.at, aim[i]) : aim[i] - sp.at;
            sp.speed += (stiff * stiff * error - 2.0f * damping * stiff * sp.speed) * dt;
            sp.at += sp.speed * dt;
        }
    }
    springs_[kCompass].at = std::fmod(springs_[kCompass].at + 360.0f, 360.0f);
    // The sway grows and fades smoothly as the revs and the airspeed change.
    const float follow = 1.0f - std::exp(-static_cast<float>(ticks) /
                                         (kReachSettleS * static_cast<float>(kTicksPerSecond)));
    reach_ += (quiver_reach(s, p) - reach_) * follow;
    turned_ = turned;
    tick_ = s.tick;
}

void NeedleWag::apply(PanelState& s, const WagParams& p, bool on) const noexcept {
    s.wag_deg = {};
    s.quiver_px = {};
    s.ball_wag = 0.0f;
    s.ball_quiver_px = 0.0f;
    if (!on || !ready_ || s.wrecked || s.panel == PanelKind::Jet) {
        return;
    }
    const auto now = readings(s);
    const auto needle = [&](Gauge g, std::size_t channel, float off) {
        s.wag_deg[static_cast<std::size_t>(g)] = off;
        s.quiver_px[static_cast<std::size_t>(g)] = reach_ * shake(s.tick, channel, p.quiver_hz);
    };
    needle(Gauge::Airspeed, kAirspeed, springs_[kAirspeed].at - now[kAirspeed]);
    needle(Gauge::Compass, kCompass, short_way(now[kCompass], springs_[kCompass].at));
    needle(Gauge::TurnBank, kTurn, springs_[kTurn].at - now[kTurn]);
    needle(Gauge::Climb, kClimb, springs_[kClimb].at - now[kClimb]);
    s.ball_wag = springs_[kBall].at - now[kBall];
    s.ball_quiver_px = reach_ * shake(s.tick, kBall, p.quiver_hz);
}

} // namespace wof
