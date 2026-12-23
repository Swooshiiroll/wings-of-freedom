#include "core/flak_sound.hpp"

#include <array>
#include <cmath>
#include <cstddef>

#include "core/fixed_step.hpp"
#include "core/world.hpp"

namespace wof {

bool flak_fired(const FlakGun& g, std::uint32_t ticks) noexcept {
    // (half a tick's room: a client's is counted in ticks as floats)
    return ticks > 0 && g.since_fired_s < (static_cast<float>(ticks) - 0.5f) * kTickSeconds;
}

Nation flak_nation(const FlakField& f, int gun) noexcept {
    return gun >= 0 && static_cast<std::size_t>(gun) < f.guns.size()
               ? f.guns[static_cast<std::size_t>(gun)].nation
               : f.nation;
}

GunFit flak_gun_fit(Nation n, FlakKind kind) noexcept {
    GunFit fit;
    if (kind == FlakKind::Heavy) {
        return fit;
    }
    const bool cannon = kind == FlakKind::Cannon;
    GunFitSlot& s = fit.slot[0];
    // (flak_stats' rule: any other nation's is the US's)
    s.type = n == Nation::Germany ? (cannon ? GunType::HispanoII : GunType::Mg17)
             : n == Nation::UK    ? (cannon ? GunType::VickersS : GunType::Vickers303)
             : n == Nation::Japan ? (cannon ? GunType::Ho3 : GunType::Type3_13)
                                  : (cannon ? GunType::Bk37 : GunType::Browning50);
    s.guns = 1;
    s.rpm = static_cast<std::int32_t>(std::lround(flak_stats(n, kind).rpm));
    s.cockpit = GunMix::Outside;
    fit.count = 1;
    return fit;
}

} // namespace wof
