#include "core/engine_pops.hpp"

#include <algorithm>

namespace wof {

EngineBuild pops_build(const Recipe& recipe, int rated_rpm) noexcept {
    EngineBuild b;
    b.rated_rpm = std::max(1, rated_rpm);
    // Its idle, where a chop's pops stop: the throttle's line's, a sixth (or the recipe's).
    b.idle_rpm = recipe.idle > 0
                     ? static_cast<std::int32_t>((std::int64_t{b.rated_rpm} * recipe.idle) >> 16)
                     : b.rated_rpm / 6;
    // The Merlin's pulse and exhausts (assets/sound/engines/merlin.txt), its two banks'.
    b.rise_us = 400;
    b.decay_us = 900;
    b.dip = kUnity * 6 / 10;
    b.groups = 2;
    for (int g = 0; g < b.groups; ++g) {
        b.ring[static_cast<std::size_t>(g)] = {150'000'000 / 220, kUnity * 3 / 2,
                                               gain_of_cdb(-200)};
    }
    b.resonances = 3;
    b.resonance[0] = {270'000, kUnity * 14 / 10, gain_of_cdb(-200)};
    b.resonance[1] = {420'000, kUnity * 3, gain_of_cdb(-400)};
    b.resonance[2] = {1'300'000, kUnity * 2, gain_of_cdb(-500)};
    b.direct = gain_of_cdb(-4000);
    b.flow = kUnity / 4;
    // How it pops, and what it pops through.
    b.afterfire = recipe.afterfire.size;
    b.afterfire_mhz = recipe.afterfire.rate_mhz;
    b.afterfire_ms = recipe.afterfire.ms;
    if (recipe.afterfire.muffle_mhz > 0) {
        b.muffle_mhz = recipe.afterfire.muffle_mhz;
        b.muffle_level = kUnity;
    }
    b.highcut_mhz = recipe.highcut;
    return b;
}

EngineInputs pops_inputs(const PopsHeard& p, int e, std::int32_t highcut) noexcept {
    EngineInputs in;
    in.firing = ((p.firing >> static_cast<unsigned>(e)) & 1u) != 0;
    in.rpm = in.firing ? p.rpm : 0;
    in.load = p.load;
    in.overrun = in.firing ? p.overrun : 0;
    in.highcut = highcut;
    return in;
}

} // namespace wof
