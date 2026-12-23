#include "core/bomb_flight.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "core/flak.hpp"
#include "core/iso.hpp"
#include "core/planes.hpp"
#include "core/view_xf.hpp"
#include "core/weapons.hpp"

namespace wof {

BombFlight::BombFlight(float height_u, float speed_u_s, PlaneId you) {
    Body b;
    b.type = static_cast<std::uint8_t>(you);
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

int BombFlight::add(PlaneId plane, float along, float across, float z) {
    // (yours is always the first)
    if (landing_.empty()) {
        world_.bodies.erase(
            std::remove_if(world_.bodies.begin() + 1, world_.bodies.end(),
                           [](const Body& b) { return b.outcome != Outcome::Flying; }),
            world_.bodies.end());
    }
    Body b = world_.bodies[0];
    b.type = static_cast<std::uint8_t>(plane);
    b.x += along;
    b.y += across;
    b.z = z;
    b.outcome = Outcome::Flying;
    world_.bodies.push_back(b);
    return static_cast<int>(world_.bodies.size()) - 1;
}

void BombFlight::crash(PlaneId plane, float angle_deg, float along, float across) {
    const int i = add(plane, along, across, 1.0f);
    Body& b = world_.bodies[static_cast<std::size_t>(i)];
    b.pitch_deg = -angle_deg;
    b.speed_u_s = kCruise;
    landing_.push_back(i);
}

void BombFlight::crash_you(float angle_deg) {
    world_.bodies[0].pitch_deg = -angle_deg;
    world_.bodies[0].speed_u_s = kCruise;
    landing_.push_back(0);
}

void BombFlight::collide(PlaneId one, PlaneId other, float along, float across, float up) {
    const float z = world_.bodies[0].z + up;
    const int a = add(one, along - 5.0f, across, z);
    Body b = world_.bodies[static_cast<std::size_t>(a)];
    b.type = static_cast<std::uint8_t>(other);
    b.x += 10.0f;
    world_.bodies.push_back(b);
    const Body& you = world_.bodies[0];
    due_.push_back(Event{EventKind::Collision, a, a + 1, you.x + along, you.y + across, z, 0.0f});
}

void BombFlight::collide_you(PlaneId other) {
    const int b = add(other, 6.0f, 0.0f, world_.bodies[0].z);
    const Body& you = world_.bodies[0];
    due_.push_back(Event{EventKind::Collision, b, 0, you.x + 3.0f, you.y, you.z, 0.0f});
}

int BombFlight::silent_gun(Nation n, FlakKind kind) {
    std::vector<FlakGun>& guns = world_.flak.guns;
    const auto at = std::find_if(guns.begin(), guns.end(), [n, kind](const FlakGun& g) {
        return !g.alive && g.nation == n && g.kind == kind;
    });
    if (at != guns.end()) {
        return static_cast<int>(at - guns.begin());
    }
    FlakGun g;
    g.kind = kind;
    g.nation = n;
    g.alive = false;
    guns.push_back(g);
    return static_cast<int>(guns.size()) - 1;
}

void BombFlight::flak_burst(Nation n, float along, float across, float up) {
    const Body& you = world_.bodies[0];
    due_.push_back(Event{EventKind::FlakBurst, silent_gun(n, FlakKind::Heavy), -1, you.x + along,
                         you.y + across, std::max(1.0f, you.z + up),
                         flak_stats(n, FlakKind::Heavy).burst_u});
}

void BombFlight::flak_fire(Nation n, FlakKind kind, float along, float across) {
    const int i = silent_gun(n, kind);
    FlakGun& g = world_.flak.guns[static_cast<std::size_t>(i)];
    g.x = world_.bodies[0].x + along;
    g.y = world_.bodies[0].y + across;
    firing_.push_back(i);
}

void BombFlight::flak_gun(Nation n, FlakKind kind, float along, float across) {
    FlakGun g;
    g.kind = kind;
    g.nation = n;
    g.x = world_.bodies[0].x + along;
    g.y = world_.bodies[0].y + across;
    g.hp = flak_stats(n, kind).hp;
    world_.flak.places.push_back(FlakPlace{g.x, g.y, true, false});
    world_.flak.guns.push_back(g);
}

void BombFlight::clear_flak() {
    world_.flak = FlakField{};
    firing_.clear();
}

void BombFlight::tick(const Rules& rules) {
    ++world_.tick;
    before_ = world_.bodies;
    for (const int i : landing_) {
        Body& b = world_.bodies[static_cast<std::size_t>(i)];
        b.outcome = Outcome::Crashed;
        b.z = 0.0f;
    }
    landing_.clear();
    world_.events = std::exchange(due_, {});
    if (world_.flak.places.empty()) {
        for (FlakGun& g : world_.flak.guns) {
            g.since_fired_s += kTickSeconds;
        }
    } else {
        // Their shells burst by the game's own rule, and whatever they do to you is undone: you
        // fly on. Their rounds go nowhere.
        const std::vector<Body> whole = world_.bodies;
        update_flak(world_, rules);
        world_.bodies = whole;
        world_.rounds.clear();
    }
    for (const int i : std::exchange(firing_, {})) {
        world_.flak.guns[static_cast<std::size_t>(i)].since_fired_s = 0.0f;
    }
    Body& you = world_.bodies[0];
    if (you.outcome == Outcome::Flying) {
        you.x += you.speed_u_s / static_cast<float>(kTicksPerSecond);
    }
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
