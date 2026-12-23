#include "core/bomb_flight.hpp"

#include <cstdint>
#include <utility>

#include "core/iso.hpp"
#include "core/planes.hpp"
#include "core/view_xf.hpp"
#include "core/weapons.hpp"

namespace wof {

BombFlight::BombFlight(float height_u, float speed_u_s) {
    Body b;
    b.type = static_cast<std::uint8_t>(PlaneId::Hurricane1);
    b.z = height_u;
    b.heading_deg = 90.0f; // along +x, as tick flies it: what you hear by goes by your nose
    b.speed_u_s = speed_u_s;
    world_.bodies.push_back(b);
}

GunClocks BombFlight::clocks() const noexcept {
    return GunClocks::world(static_cast<std::uint32_t>(world_.tick));
}

void BombFlight::drop(const Rules& rules, float weight_lb, float along, float across, int owner) {
    const Body& you = world_.bodies[0];
    const Blast blast = blast_of(weight_lb, rules.weapon);
    Bomb m;
    m.x = you.x + along;
    m.y = you.y + across;
    m.z = you.z - rules.weapon.bomb_drop_u;
    m.vx = you.speed_u_s;
    m.owner = owner;
    m.radius_u = blast.radius_u;
    m.damage = blast.damage;
    m.born = static_cast<std::uint32_t>(world_.tick);
    world_.bombs.push_back(m);
}

void BombFlight::drop_past(const Rules& rules, float weight_lb, float over_ft) {
    drop(rules, weight_lb, -20.0f, 60.0f, 1);
    world_.bombs.back().z = world_.bodies[0].z + over_ft / kFeetPerU;
}

void BombFlight::burst(const Rules& rules, float weight_lb) {
    const Body& you = world_.bodies[0];
    due_.push_back(Event{EventKind::Blast, -1, 0, you.x, you.y, 0.0f,
                         blast_of(weight_lb, rules.weapon).radius_u});
}

void BombFlight::tick(const Rules& rules) {
    ++world_.tick;
    world_.events = std::exchange(due_, {});
    Body& you = world_.bodies[0];
    you.x += you.speed_u_s / static_cast<float>(kTicksPerSecond);
    std::vector<Bomb> still;
    for (Bomb m : world_.bombs) {
        float gx = 0.0f;
        float gy = 0.0f;
        if (bomb_fall(m, rules.flight.gravity, gx, gy)) {
            world_.events.push_back(Event{EventKind::Blast, -1, m.owner, gx, gy, 0.0f, m.radius_u});
        } else {
            still.push_back(m);
        }
    }
    world_.bombs = std::move(still);
}

Listener BombFlight::listener(HearMode mode) const {
    const Body& you = world_.bodies[0];
    Listener l;
    l.you = 0;
    l.eye = 0;
    l.xf = make_view(to_screen(you.x, you.y, you.z), you.z, 600.0f, 0.25f, 640, 360);
    l.view_w = 640.0f;
    l.mode = mode;
    return l;
}

} // namespace wof
