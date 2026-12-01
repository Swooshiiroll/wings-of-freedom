#include "core/fire.hpp"

#include <algorithm>
#include <cstddef>

namespace wof {
namespace {

[[nodiscard]] float& engine_hp_of(Body& b, int e) noexcept {
    return e == 0 ? b.damage.engine : b.damage.engine2;
}

// A hit that leaves an engine past the threshold may catch it: one roll the first time it gets
// there, and a roll each hit once it has burned and been put out. A destroyed engine never does.
[[nodiscard]] bool ignite(Body& b, const DamageParams& d, Rng& rng) noexcept {
    Damage& m = b.damage;
    const float catches = d.engine_hp * d.fire.ignite_share;
    bool caught = false;
    for (int e = 0; e < m.engines; ++e) {
        const auto i = static_cast<std::size_t>(e);
        const bool struck = m.struck[i];
        const bool own = m.own_strike[i]; // by your own bomb
        m.struck[i] = false;
        m.own_strike[i] = false;
        const float hp = engine_hp_of(b, e);
        if (!struck || m.burning[i] || hp > catches || hp <= 0.0f) {
            continue;
        }
        if (!m.put_out[i] && m.spared[i]) {
            continue;
        }
        const float chance = m.put_out[i] ? d.fire.relight_chance : d.fire.first_chance;
        const auto roll = static_cast<float>(rng.next_below(1000)) / 1000.0f;
        if (roll < chance) {
            m.burning[i] = true;
            m.burn_s[i] = 0.0f;
            m.own_fire[i] = own;
            caught = true;
        } else {
            m.spared[i] = true;
        }
    }
    return caught;
}

void put_out(Damage& m) noexcept {
    for (std::size_t i = 0; i < m.burning.size(); ++i) {
        if (m.burning[i]) {
            m.burning[i] = false;
            m.put_out[i] = true;
        }
    }
    m.dive_s = 0.0f;
}

// Burning engines lose the rest of their health; long enough, and the fire spreads.
void burn(Body& b, const DamageParams& d, float dt) noexcept {
    Damage& m = b.damage;
    const bool was_running = b.engine_on;
    const Fall was_falling = m.fall;
    const float rate = d.engine_hp * d.fire.ignite_share / std::max(1.0f, d.fire.burn_s);
    float spreading = 0.0f; // engines burning long enough to spread
    const float before = damage_share(b, d);
    bool all_own = true; // every fire here is from your own bomb
    for (int e = 0; e < m.engines; ++e) {
        const auto i = static_cast<std::size_t>(e);
        if (!m.burning[i]) {
            continue;
        }
        all_own = all_own && m.own_fire[i];
        m.burn_s[i] += dt;
        m.charred_s[i] = std::max(m.charred_s[i], m.burn_s[i]);
        spreading += m.burn_s[i] > d.fire.spread_after_s ? 1.0f : 0.0f;
        if (!b.unhurt) {
            float& hp = engine_hp_of(b, e);
            hp = std::max(0.0f, hp - rate * dt);
        }
    }
    if (m.engine <= 0.0f && (m.engines < 2 || m.engine2 <= 0.0f)) {
        b.engine_on = false;
    }
    if (spreading > 0.0f) {
        apply_hit(b, Part::Fuselage, d.fire.spread_fuselage * spreading * dt, d);
        apply_hit(b, Part::Cockpit, d.fire.spread_pilot * spreading * dt, d);
        apply_hit(b, Part::LeftWing, d.fire.spread_wing * spreading * dt, d);
        apply_hit(b, Part::RightWing, d.fire.spread_wing * spreading * dt, d);
    }
    if (all_own) {
        m.self_share += damage_share(b, d) - before;
    }
    // The fire dealt the blow: it stopped the engine, or sent the plane down.
    if ((was_running && !b.engine_on) || m.fall != was_falling) {
        m.burned = true;
        m.rammed = false;
    }
}

} // namespace

void start_fire(Body& b, const DamageParams& d) noexcept {
    if (b.unhurt) {
        return;
    }
    Damage& m = b.damage;
    for (int e = 0; e < m.engines; ++e) {
        const auto i = static_cast<std::size_t>(e);
        float& hp = engine_hp_of(b, e);
        if (m.burning[i] || hp <= 0.0f) {
            continue;
        }
        hp = std::min(hp, d.engine_hp * d.fire.ignite_share);
        m.burning[i] = true;
        m.own_fire[i] = false;
        m.burn_s[i] = 0.0f;
        return;
    }
}

bool on_fire(const Body& b) noexcept {
    return b.damage.burning[0] || b.damage.burning[1];
}

FireChange update_fire(Body& b, const DamageParams& d, bool extinguish, float dive_limit_u_s,
                       Rng& rng, float dt) noexcept {
    Damage& m = b.damage;
    const bool caught = ignite(b, d, rng);
    if (!on_fire(b)) {
        m.dive_s = 0.0f;
        return FireChange::None;
    }
    if (extinguish && m.bottles > 0) {
        --m.bottles;
        put_out(m);
        if (d.clean_extinguish) {
            return FireChange::Extinguished;
        }
        m.limp = true;
        return FireChange::Limp;
    }
    // A fast enough dive blows it out.
    const bool diving = b.pitch_deg <= -10.0f && b.speed_u_s >= dive_limit_u_s * d.fire.blow_share;
    m.dive_s = diving ? m.dive_s + dt : 0.0f;
    if (m.dive_s >= d.fire.blow_s) {
        put_out(m);
        return FireChange::BlownOut;
    }
    burn(b, d, dt);
    return caught ? FireChange::Caught : FireChange::None;
}

} // namespace wof
