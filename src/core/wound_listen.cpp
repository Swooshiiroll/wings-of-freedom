#include "core/wound_listen.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/engine_sound.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

// The ringing at sound.wound_ringing 1, on the recipe: under the shock's murmur in each Sound Mode,
// SIMULATION's being the louder.
constexpr float kRingArcade = 0.5f;
constexpr float kRingSimulation = 1.0f;

} // namespace

float shock_left(float share) noexcept {
    const float t = std::clamp(share, 0.0f, 1.0f);
    return 1.0f - t * std::sqrt(t);
}

WoundHearing WoundListen::plan(std::span<const Body> bodies, const Listener& listener,
                               const SoundParams& p, const GunClocks& clocks) noexcept {
    const Ear ear = ear_of(bodies, listener, p);
    if (ear.from != HearFrom::Cockpit) {
        reset(); // the camera, or nowhere: clear hearing, and what comes next is first seen
        return {};
    }
    const Body& you = bodies[static_cast<std::size_t>(listener.you)];
    const int wounds = std::max(0, you.damage.wounds);
    // Another battle, or another game's clocks: as if first seen.
    const bool again = clocks.own < clocks_.own || clocks.gunner < clocks_.gunner ||
                       clocks.joined != clocks_.joined;
    const bool late = clocks.own - clocks_.own > kWoundLateTicks ||
                      clocks.gunner - clocks_.gunner > kWoundLateTicks;
    if (!known_ || again || wounds < wounds_) {
        shock_ = 0;
    } else if (wounds > wounds_ && !late) {
        shock_ = std::min(wounds, 2);
        at_ = clocks.own;
    }
    known_ = true;
    wounds_ = wounds;
    clocks_ = clocks;

    WoundHearing h;
    const bool arcade = listener.mode == HearMode::Arcade;
    if (arcade && wounds > 0) {
        h.ears.hz = std::min(kOpenHz, wounds == 1 ? p.wound_dull_hz : p.wound_dull_2_hz);
    }
    if (shock_ == 0) {
        return h;
    }
    const float length = std::max(0.1f, shock_ == 1 ? p.wound_first_s : p.wound_second_s);
    const float share =
        static_cast<float>(clocks.own - at_) / (static_cast<float>(kTicksPerSecond) * length);
    if (share >= 1.0f) {
        shock_ = 0;
        return h;
    }
    // It clears evenly by octaves to what stays. In SIMULATION nothing does here, and your cockpit
    // already cuts far lower than open hearing: so to twice your own engine's cutoff there, where
    // it stops telling, and the rest is let go at the end.
    float to = h.ears.hz;
    if (!arcade) {
        const auto type = static_cast<PlaneId>(std::min<int>(you.type, kPlaneTypes - 1));
        const SoundParams dull = heard_with(p, HearMode::Simulation);
        to = std::min(kOpenHz,
                      2.0f * own_engine_muffle(HearMode::Simulation, cockpit_of(type), dull).hz);
    }
    const float left = shock_left(share);
    const float low = std::clamp(p.wound_hz, 10.0f, std::max(10.0f, to));
    h.ears.hz = to * std::pow(low / to, left);
    h.ears.gain = std::pow(10.0f, -std::max(0.0f, p.wound_loss_db) * left / 20.0f);
    const float ring = std::max(0.0f, p.wound_ringing) * (arcade ? kRingArcade : kRingSimulation);
    h.ringing = ring * (1.0f - share) * std::sqrt(1.0f - share);
    return h;
}

SoundParams WoundListen::heard_with(const SoundParams& p, HearMode mode) const noexcept {
    SoundParams heard = p;
    if (mode == HearMode::Simulation && wounds() > 0) {
        const float down =
            std::exp2(-std::max(0.0f, p.wound_cockpit) * static_cast<float>(wounds()));
        for (float* hz : {&heard.canopy_hz, &heard.open_cockpit_hz, &heard.sim_own_canopy_hz,
                          &heard.sim_own_open_cockpit_hz}) {
            *hz *= down;
        }
    }
    return heard;
}

} // namespace wof
