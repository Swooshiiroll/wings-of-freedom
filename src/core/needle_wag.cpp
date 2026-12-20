#include "core/needle_wag.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "core/hash.hpp"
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

// A random value, -1..1, for one whole step of a needle's sway: never near zero, so it keeps
// moving. The same on every compiler (integer maths).
[[nodiscard]] double lattice(int step, std::size_t which, std::uint64_t octave) noexcept {
    const std::uint64_t h = hash2(0x5a11u + which, step, 0, octave);
    const double size = 0.4 + 0.6 * static_cast<double>((h >> 11u) & 0xffffu) / 65535.0;
    return (h & 1u) != 0u ? size : -size;
}

// A smooth wander: the lattice's values eased into each other, a new one every 1/x of a second.
[[nodiscard]] double wander(double x, std::size_t which, std::uint64_t octave) noexcept {
    const double whole = std::floor(x);
    const double f = x - whole;
    const double ease = f * f * f * (f * (f * 6.0 - 15.0) + 10.0); // smootherstep: no kinks
    const auto step = static_cast<int>(whole);
    const double a = lattice(step, which, octave);
    const double b = lattice(step + 1, which, octave);
    return a + (b - a) * ease;
}

// A repeatable random sway, -1..1, for one needle (`which` tells them apart, so they don't move in
// step): a slow wander and a quicker, weaker one on top, never the same twice. A pure function of
// the tick, so a screenshot is always the same and a paused game holds still.
[[nodiscard]] float shake(std::uint32_t tick, std::size_t which, float hz) noexcept {
    const double t = static_cast<double>(tick) / static_cast<double>(kTicksPerSecond);
    const double rate = static_cast<double>(std::max(0.0f, hz));
    return static_cast<float>(0.7 * wander(t * rate, which, 0) +
                              0.3 * wander(t * rate * 2.3, which, 1));
}

// Where each channel is now: the needles' angles, the heading and the ball's resting place.
[[nodiscard]] std::array<float, kChannelCount> readings(const PanelState& s) noexcept {
    const UnitSystem units = nation_units(s.nation);
    return {airspeed_angle(s.speed_mph, units), s.heading_deg, turn_angle(s.turn_deg_s),
            climb_angle(s.vz_u_s, units), ball_place(s)};
}

} // namespace

float quiver_reach(const PanelState& s, const WagParams& p) noexcept {
    // The faster engine's revs, of its rating (core/engine_revs.hpp), as the tachometer reads them.
    const float revs =
        std::clamp(std::max(s.revs[0], s.engines > 1 ? s.revs[1] : 0.0f), 0.0f, 1.0f);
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
    // The altimeter's needles only sway: they spin too fast in a climb or a dive to lag.
    s.quiver_px[static_cast<std::size_t>(Gauge::Altimeter)] =
        reach_ * shake(s.tick, kChannelCount, p.quiver_hz);
    s.ball_wag = springs_[kBall].at - now[kBall];
    s.ball_quiver_px = reach_ * shake(s.tick, kBall, p.quiver_hz);
}

} // namespace wof
