#include "core/plane_rules.hpp"

#include <algorithm>

#include "core/hitbox.hpp"
#include "core/units.hpp"

namespace wof {

std::array<int, kCalibres> pilot_guns(const PlaneRules& p) noexcept {
    std::array<int, kCalibres> count{};
    for (int g = 0; g < p.gun_count; ++g) {
        const GunSpec& spec = p.guns[static_cast<std::size_t>(g)];
        if (spec.mount == Mount::Fixed) {
            count[static_cast<std::size_t>(spec.calibre)] += spec.barrels;
        }
    }
    return count;
}

float best_climb(const FlightParams& f) noexcept {
    const Aero a = aero_of(f);
    float best = 0.0f;
    for (float v = std::max(1.0f, f.stall_u_s); v <= f.max_level_u_s; v += 0.5f) {
        best = std::max(best, v * (thrust(a, v, 1.0f) - drag(a, f, v)) / f.gravity);
    }
    return best;
}

namespace {

// Where a propeller plane needs the least power to stay level, as a share x of its top speed,
// when that least is `share` of its full power. With drag k1 v^2 + k2 / v^2 and full power
// levelling off at the top speed, x satisfies share (1 + 3 x^4) = 4 x^3.
[[nodiscard]] float least_power_speed_share(float share) noexcept {
    float lo = 0.0f;
    float hi = 1.0f;
    for (int i = 0; i < 40; ++i) {
        const float x = 0.5f * (lo + hi);
        (4.0f * x * x * x > share * (1.0f + 3.0f * x * x * x * x) ? hi : lo) = x;
    }
    return 0.5f * (lo + hi);
}

// A propeller plane's drag curve from its top speed and best climb (u/s) and the share of full
// power it needs to stay level: set as its best glide speed and ratio.
void set_prop_drag(FlightParams& f, float top, float climb) noexcept {
    const float share = std::clamp(f.level_power, 0.05f, 0.9f);
    // What level flight doesn't need climbs: the full power, per unit of weight.
    const float power = climb * f.gravity / (1.0f - share);
    const float v = least_power_speed_share(share) * top; // where level flight is easiest
    const float k1 = share * power / (4.0f * v * v * v);
    const float k2 = 3.0f * k1 * v * v * v * v;
    f.best_glide_u_s = std::sqrt(std::sqrt(k2 / k1));
    const float sin_glide = std::min(0.9f, 2.0f * std::sqrt(k1 * k2) / f.gravity);
    f.glide_ratio = std::sqrt(1.0f - sin_glide * sin_glide) / sin_glide;
    // Engine stopped, every plane glides the same distance.
    const float stopped = 1.0f / std::sqrt(1.0f + f.engine_off_glide * f.engine_off_glide);
    f.glide_drag = stopped / sin_glide;
}

} // namespace

FlightParams derive_flight(const PlaneType& t, const FlightParams& base,
                           const PlaneScale& s) noexcept {
    FlightParams f = base;
    const float top = t.top_mph * s.u_per_mph;
    f.max_level_u_s = top;
    f.dive_limit_u_s = top * s.dive_factor;
    f.dive_brake_u_s = t.dive_brake_mph * s.u_per_mph;
    f.stall_u_s = t.stall_mph * s.u_per_mph;
    f.stall_margin_u_s = s.stall_margin_u_s;
    f.stall_warn_u_s = s.stall_warn_mph * s.u_per_mph;
    f.turn_rate_deg_s = t.turn_s > 0.0f ? 360.0f / t.turn_s * s.turn_factor : base.turn_rate_deg_s;
    f.best_turn_u_s = top * s.best_turn_share;
    f.pitch_rate_deg_s = t.pitch_rate_deg_s;
    f.tank_s = t.endurance_h * s.tank_s_per_hour;
    // A propeller gives constant power above the stall; a jet constant thrust up to its top speed.
    f.full_thrust_below_u_s = std::max(1.0f, t.jet ? top : f.stall_u_s);
    // Its own real service ceiling, never above the game's (design/planes.md, Height).
    if (t.ceiling_ft > 0.0f) {
        f.ceiling_u = std::min(t.ceiling_ft / kFeetPerU, base.ceiling_u);
    }

    const float target = t.climb_fpm * s.u_per_fpm;
    if (!t.jet) {
        set_prop_drag(f, top, target);
        return f;
    }
    // A jet: a higher best-glide speed means more induced drag at low speed, so less to spare for
    // climbing: search it out so the best climb matches the plane's.
    float lo = std::max(1.0f, f.stall_u_s * 1.05f);
    float hi = std::max(lo, top * 0.98f);
    for (int i = 0; i < 40; ++i) {
        f.best_glide_u_s = 0.5f * (lo + hi);
        if (best_climb(f) > target) {
            lo = f.best_glide_u_s;
        } else {
            hi = f.best_glide_u_s;
        }
    }
    f.best_glide_u_s = 0.5f * (lo + hi);
    return f;
}

PlaneRules derive_plane(const PlaneType& t, const FlightParams& base, const DamageParams& damage,
                        const PlaneScale& s) {
    PlaneRules r;
    r.flight = derive_flight(t, base, s);
    r.aero = aero_of(r.flight);
    r.damage = damage;
    r.damage.engines = t.engines;
    // A twin whose model has no engines out on the wings carries them in its body.
    r.damage.engines_inboard = t.engines > 1 && wing_shape(t.model).engine_out <= 0.0f;
    r.damage.gunners = 0;
    r.damage.gunner_at = 0;
    for (int g = 0; g < t.gun_count; ++g) {
        const Mount mount = t.guns[static_cast<std::size_t>(g)].mount;
        if (mount != Mount::Fixed) {
            ++r.damage.gunners;
            r.damage.gunner_at |= 1 << (static_cast<int>(mount) - static_cast<int>(Mount::Nose));
        }
    }
    r.damage.engine_hp = t.engine_hp;
    r.damage.wing_hp = t.wing_hp;
    r.damage.fuselage_hp = t.fuselage_hp;
    r.damage.tail_hp = t.tail_hp;
    r.guns = t.guns;
    r.gun_count = t.gun_count;
    r.bomb_lb = t.bomb_lb;
    r.bombs = t.bombs;
    return r;
}

std::vector<PlaneRules> weaken_engines(std::vector<PlaneRules> planes, float share) noexcept {
    for (PlaneRules& r : planes) {
        r.damage.engine_hp *= share;
    }
    return planes;
}

std::vector<PlaneRules> derive_roster(const FlightParams& base, const DamageParams& damage,
                                      const PlaneScale& s) {
    std::vector<PlaneRules> out;
    for (int i = 0; i < kPlaneTypes; ++i) {
        PlaneRules r = derive_plane(plane_type(i), base, damage, s);
        r.id = static_cast<PlaneId>(i);
        out.push_back(r);
    }
    return out;
}

} // namespace wof
