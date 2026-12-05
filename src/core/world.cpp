#include "core/world.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/fire.hpp"
#include "core/hitbox.hpp"
#include "core/map.hpp"

namespace wof {

void apply_edges(Body& b, const EdgeParams& e, float dt, bool closed) noexcept {
    if (b.outcome != Outcome::Flying) {
        return;
    }
    if (b.z <= 0.0f) {
        b.z = 0.0f;
        // A plane already going down ends as what sent it down.
        b.outcome = b.damage.going_down ? b.damage.cause : Outcome::Crashed;
        return;
    }
    if (b.y < 0.0f && !b.damage.going_down) { // falling over the line isn't getting home
        if (!closed) {
            b.outcome = Outcome::ReturnedHome;
            b.edge_warning = false;
            b.edge_countdown_s = -1.0f;
            return;
        }
        b.y = 0.0f; // no landing yet: round it goes
        b.turning_back = true;
    }
    const auto w = static_cast<float>(kMapWidthU);
    const auto d = static_cast<float>(kMapDepthU);
    const bool outside = b.x < 0.0f || b.x > w || b.y > d;
    b.edge_warning =
        !outside && (b.x < e.warning_u || b.x > w - e.warning_u || b.y > d - e.warning_u);
    if (!outside) {
        b.edge_countdown_s = -1.0f;
        return;
    }
    if (b.edge_countdown_s < 0.0f) {
        b.edge_countdown_s = e.countdown_s;
    }
    b.edge_countdown_s -= dt;
    if (b.edge_countdown_s <= 0.0f) {
        b.edge_countdown_s = 0.0f;
        b.outcome = Outcome::LeftArea;
    }
}

const PlaneRules& plane_of(const Rules& rules, const Body& b) noexcept {
    static const PlaneRules kFallback =
        derive_plane(plane_type(PlaneId::P26A), FlightParams{}, DamageParams{}, PlaneScale{});
    if (rules.planes.empty()) {
        return kFallback;
    }
    if (b.fit >= 0 && static_cast<std::size_t>(b.fit) < rules.fitted.size()) {
        const PlaneRules& fitted = rules.fitted[static_cast<std::size_t>(b.fit)];
        if (static_cast<std::uint8_t>(fitted.id) == b.type) {
            return fitted;
        }
    }
    const std::vector<PlaneRules>& roster =
        b.enemy && rules.enemy_planes.size() == rules.planes.size() ? rules.enemy_planes
                                                                    : rules.planes;
    return roster[std::min<std::size_t>(b.type, roster.size() - 1)];
}

Body new_plane(const Rules& rules, PlaneId type, float x, float y, float heading_deg,
               int fit) noexcept {
    Body b;
    b.type = static_cast<std::uint8_t>(type);
    b.fit = static_cast<std::int8_t>(fit);
    const PlaneRules& plane = plane_of(rules, b);
    b = start_body(plane.flight, x, y, heading_deg);
    b.type = static_cast<std::uint8_t>(type);
    b.fit = static_cast<std::int8_t>(fit);
    arm(b, plane);
    repair(b, plane.damage);
    return b;
}

namespace {

// After a collision's blow: if it destroyed a plane, stopped its engine or sent it down, that is
// what brought it down (core/damage.hpp's downed_by). One already falling keeps its first cause.
void blame_collision(Body& b, bool was_running, bool was_falling) noexcept {
    const bool stopped = was_running && !b.engine_on;
    const bool downed = b.outcome != Outcome::Flying || b.damage.going_down;
    if (!was_falling && (stopped || downed)) {
        b.damage.rammed = true;
        b.damage.burned = false;
    }
}

// Spreads damage evenly over a plane's five HP parts (collisions).
void spread(Body& b, float damage, const DamageParams& d) noexcept {
    const bool twin = b.damage.engines > 1;
    const float each = damage / (twin ? 6.0f : 5.0f);
    for (const Part p : {Part::Engine, Part::LeftWing, Part::RightWing, Part::Fuselage}) {
        apply_hit(b, p, each, d);
    }
    apply_hit(b, Part::Tail, each, d);
    if (twin) {
        apply_hit(b, Part::Engine2, each, d);
    }
}

void destroy(Body& b) noexcept {
    b.outcome = Outcome::ShotDown;
    b.engine_on = false;
}

} // namespace

void collide(World& w, const Rules& rules) {
    const DamageParams& d = rules.damage; // the shared collision numbers
    // A player's plane is one with no AI pilot.
    const auto player = [&w](std::size_t body) {
        return std::none_of(w.pilots.begin(), w.pilots.end(),
                            [body](const Pilot& p) { return p.body == static_cast<int>(body); });
    };
    for (std::size_t i = 0; i < w.bodies.size(); ++i) {
        for (std::size_t j = i + 1; j < w.bodies.size(); ++j) {
            Body& a = w.bodies[i];
            Body& b = w.bodies[j];
            if (a.outcome != Outcome::Flying || b.outcome != Outcome::Flying) {
                continue;
            }
            if (a.unhurt || b.unhurt || (!rules.player_collisions && (player(i) || player(j)))) {
                continue;
            }
            // Your escort never runs into you or itself (design/base.md).
            const Team side_a = team_of(w, static_cast<int>(i));
            const Team side_b = team_of(w, static_cast<int>(j));
            if (side_a != Team::Enemy && side_b != Team::Enemy &&
                (side_a == Team::Escort || side_b == Team::Escort)) {
                continue;
            }
            const float across = std::hypot(a.x - b.x, a.y - b.y);
            const float reach =
                d.collision_radius_u * (plane_type(a.type).size + plane_type(b.type).size);
            if (across >= reach || std::abs(a.z - b.z) > d.collision_height_u) {
                continue;
            }
            // Whoever goes down from a crash with an enemy in it counts as your kill: both of
            // them, when two enemies run into each other (owner, 2026-11-29). Into your escort,
            // it's the escort's.
            for (Pilot& p : w.pilots) {
                if (p.body == static_cast<int>(i) && side_b == Team::Escort) {
                    p.escort_by = static_cast<int>(j);
                } else if (p.body == static_cast<int>(j) && side_a == Team::Escort) {
                    p.escort_by = static_cast<int>(i);
                } else if (p.body == static_cast<int>(i) || p.body == static_cast<int>(j)) {
                    p.hurt = true;
                }
            }
            // What each was doing before the blow, for what to blame (below).
            const bool ran_a = a.engine_on;
            const bool ran_b = b.engine_on;
            const bool fell_a = a.damage.going_down;
            const bool fell_b = b.damage.going_down;
            // The weaker plane is destroyed; the other takes what the weaker one had left.
            const float ta = total_hp(a);
            const float tb = total_hp(b);
            int destroyed = -1;
            if (ta < tb) {
                destroy(a);
                spread(b, ta, plane_of(rules, b).damage);
                destroyed = static_cast<int>(i);
            } else if (tb < ta) {
                destroy(b);
                spread(a, tb, plane_of(rules, a).damage);
                destroyed = static_cast<int>(j);
            } else {
                destroy(a);
                destroy(b);
            }
            blame_collision(a, ran_a, fell_a);
            blame_collision(b, ran_b, fell_b);
            w.events.push_back(
                Event{EventKind::Collision, destroyed,
                      destroyed == static_cast<int>(i) ? static_cast<int>(j) : static_cast<int>(i),
                      (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f, 0.0f});
        }
    }
}

void debug_hits(World& w, std::size_t body, HitFrom from, float damage, int count,
                const Rules& rules) {
    Body& b = w.bodies[body];
    // The plane's shape, to aim across: its nose is along (s, c), its right wing along (c, -s).
    const float h = b.heading_deg * std::numbers::pi_v<float> / 180.0f;
    const float s = std::sin(h);
    const float c = std::cos(h);
    const ModelId model = plane_type(b.type).model;
    const float span = wing_shape(model).span;
    const BodyShape& shape = body_shape(model);
    constexpr float kRun = 60.0f; // from well outside the plane
    for (int i = 0; i < count && b.outcome == Outcome::Flying; ++i) {
        const DamageParams& dp = plane_of(rules, b).damage;
        Part p = Part::Fuselage;
        if (from == HitFrom::Burst) {
            p = burst_part(b, dp, w.rng);
        } else {
            // A point on the plane: across it from ahead or astern, along it from a side.
            const float at = static_cast<float>(w.rng.next_below(1001)) / 1000.0f;
            const bool lengthways = from == HitFrom::Ahead || from == HitFrom::Behind;
            const float u = lengthways ? span * (2.0f * at - 1.0f) : 0.0f;
            const float v = lengthways ? 0.0f : shape.rear + at * (shape.nose - shape.rear);
            const float x = b.x + u * c + v * s;
            const float y = b.y - u * s + v * c;
            // The way the round flies.
            float dx = from == HitFrom::Ahead ? -s : s;
            float dy = from == HitFrom::Ahead ? -c : c;
            if (!lengthways) {
                dx = from == HitFrom::Left ? c : -c;
                dy = from == HitFrom::Left ? -s : s;
            }
            const auto hit = plane_hit(b, rules.weapon, x - dx * kRun, y - dy * kRun, x + dx * kRun,
                                       y + dy * kRun);
            if (!hit) {
                continue; // past a wing already lost
            }
            p = strike_part(b, hit->strike, from, dp, w.rng);
        }
        apply_hit(b, p, damage, dp);
        Event e{from == HitFrom::Burst ? EventKind::BlastHitPlane : EventKind::RoundHitPlane,
                static_cast<int>(body),
                -1,
                b.x,
                b.y,
                b.z,
                damage};
        e.part = static_cast<std::int8_t>(p);
        w.events.push_back(e);
    }
}

void debug_damage(World& w, std::size_t body, Part part, const Rules& rules) {
    Body& b = w.bodies[body];
    if (b.outcome != Outcome::Flying) {
        return;
    }
    const DamageParams& d = plane_of(rules, b).damage;
    float amount = d.wound_damage;
    switch (part) {
    case Part::Engine:
    case Part::Engine2:
        amount = d.engine_hp / 4.0f;
        break;
    case Part::LeftWing:
    case Part::RightWing:
        amount = d.wing_hp / 4.0f;
        break;
    case Part::Fuselage:
        amount = d.fuselage_hp / 4.0f;
        break;
    case Part::Tail:
        amount = d.tail_hp / 4.0f;
        break;
    case Part::Cockpit:
    case Part::NoseGunner:
    case Part::DorsalGunner:
    case Part::VentralGunner:
        break;
    }
    apply_hit(b, part, amount, d);
    Event e{EventKind::RoundHitPlane, static_cast<int>(body), -1, b.x, b.y, b.z, amount};
    e.part = static_cast<std::int8_t>(part);
    w.events.push_back(e);
}

namespace {

// The pilot flying body `i`, or nullptr (a player's).
Pilot* pilot_of(World& w, std::size_t i) noexcept {
    for (Pilot& p : w.pilots) {
        if (p.body == static_cast<int>(i)) {
            return &p;
        }
    }
    return nullptr;
}

// Enemy fighters never run out (design/flight.md, Enemies), nor does a player's endless plane in
// training: guns, bombs and fuel are topped up.
void top_up(Body& b, const PlaneRules& plane) noexcept {
    for (int g = 0; g < plane.gun_count && g < kGunSlots; ++g) {
        const auto i = static_cast<std::size_t>(g);
        b.loadout.guns[i].rounds = plane.guns[i].rounds;
    }
    b.loadout.bombs = plane.bombs;
    b.fuel = 1.0f;
}

// A kill is an enemy going down (or gone) after the player or the escort damaged it, or after any
// collision (marked in collide). EnemyDown's `by` is 0 for yours, or the escort plane's.
void credit_kills(World& w) {
    for (const Event& e : w.events) {
        if ((e.kind != EventKind::RoundHitPlane && e.kind != EventKind::BlastHitPlane) ||
            e.who <= 0 || e.by < 0) {
            continue;
        }
        const Team from = team_of(w, e.by);
        if (Pilot* p = pilot_of(w, static_cast<std::size_t>(e.who)); p != nullptr) {
            if (from == Team::Player && e.by == 0) {
                p->hurt = true;
            } else if (from == Team::Escort) {
                p->escort_by = e.by;
            }
        }
    }
    for (Pilot& p : w.pilots) {
        const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
        const bool lost = b.damage.going_down || b.outcome == Outcome::Crashed ||
                          b.outcome == Outcome::ShotDown || b.outcome == Outcome::PilotKilled;
        if (!p.friendly && (p.hurt || p.escort_by >= 0) && !p.counted && lost) {
            p.counted = true;
            const int by = p.hurt ? 0 : p.escort_by;
            w.waves.kills += by == 0 ? 1 : 0;
            w.events.push_back(Event{EventKind::EnemyDown, p.body, by, b.x, b.y, b.z, 0.0f});
        }
    }
}

// A bomber, or an attack plane still on its run, that leaves by the south edge has reached your
// base, and keeps a closed runway closed longer.
void count_through(World& w, const Rules& rules) {
    for (Pilot& p : w.pilots) {
        const Body& b = w.bodies[static_cast<std::size_t>(p.body)];
        const bool raider = p.duty == Duty::Bomb || p.duty == Duty::Attack;
        if (raider && !p.through && b.outcome == Outcome::ReturnedHome) {
            p.through = true;
            ++w.waves.through;
            if (w.base.closed_s > 0.0f) {
                w.base.closed_s += rules.base.bomber_delay_s;
            }
            w.events.push_back(Event{EventKind::BomberThrough, p.body, -1, b.x, b.y, b.z, 0.0f});
        }
    }
}

} // namespace

void step(World& world, std::span<const InputCommand> commands, const Rules& rules) {
    world.events.clear();
    // Only players' commands come in here, so any of them can call the next wave.
    const bool called = std::any_of(commands.begin(), commands.end(),
                                    [](const InputCommand& c) { return c.next_wave; });
    update_waves(world, rules, called);
    if (std::any_of(commands.begin(), commands.end(),
                    [](const InputCommand& c) { return c.sos; })) {
        call_sos(world, rules);
    }
    base_tick(world, rules, kTickSeconds);
    update_flak(world, rules);
    move_targets(world.targets, rules.targets, kTickSeconds);
    for (std::size_t i = 0; i < world.bodies.size(); ++i) {
        Body& b = world.bodies[i];
        if (b.outcome != Outcome::Flying) {
            continue;
        }
        // Each plane flies by its own type's rules, on its player's command or its AI pilot's.
        const PlaneRules& plane = plane_of(rules, b);
        Pilot* pilot = pilot_of(world, i);
        InputCommand cmd = pilot != nullptr      ? ai_command(*pilot, world, rules, world.rng)
                           : i < commands.size() ? commands[i]
                                                 : InputCommand{};
        if (b.turning_back) {
            // Over a closed runway: round to the north, whatever the keys say.
            const float off = std::fmod(360.0f - b.heading_deg, 360.0f);
            cmd.turn = off <= 180.0f ? kAxisFull : -kAxisFull;
            cmd.pitch = 0;
            cmd.level = AutoLevel::On;
        }
        const Handling h = handling_of(b, plane.damage);
        Aero aero = plane.aero;
        if (b.damage.limp) {
            // The extinguisher's limp mode: a share of the healthy engine's power, whatever its
            // damage, enough to fly home on (design/damage.md).
            aero.power *= plane.damage.fire.limp_power;
        } else if (h.top_speed_share < 1.0f) {
            // A damaged engine: a lower top speed, and the thrust (so acceleration) to match.
            FlightParams weaker = plane.flight;
            weaker.max_level_u_s *= h.top_speed_share;
            aero = aero_of(weaker);
        }
        fly(b, cmd, plane.flight, aero, kTickSeconds, h);
        if (!b.damage.going_down) {
            fire_weapons(world, i, cmd, rules);
            if (plane.damage.gunners > 0) { // a bomber's, or a fighter's rear gunner (yours too)
                fire_gunners(world, i, rules);
            }
        }
        if (pilot != nullptr || world.bodies[i].endless) {
            top_up(world.bodies[i], plane);
        }
        // The south edge turns you back while the runway is closed, and your escort back until
        // it's heading home.
        const bool closed =
            pilot == nullptr ? world.base.closed_s > 0.0f : pilot->friendly && !pilot->leaving;
        apply_edges(world.bodies[i], rules.edge, kTickSeconds, closed);
        Body& moved = world.bodies[i];
        const float north = std::min(moved.heading_deg, 360.0f - moved.heading_deg);
        if (moved.turning_back && north < 8.0f && moved.y > 5.0f) {
            moved.turning_back = false;
        }
    }
    move_projectiles(world, rules);
    collide(world, rules);
    provoke_attackers(world, rules);
    // Engine fires, after this tick's hits: players' extinguishers come in with their commands.
    for (std::size_t i = 0; i < world.bodies.size(); ++i) {
        Body& b = world.bodies[i];
        if (b.outcome != Outcome::Flying || b.damage.going_down) {
            continue;
        }
        const PlaneRules& plane = plane_of(rules, b);
        const bool pull =
            pilot_of(world, i) == nullptr && i < commands.size() && commands[i].extinguish;
        const FireChange change = update_fire(b, plane.damage, pull, plane.flight.dive_limit_u_s,
                                              world.rng, kTickSeconds);
        if (change != FireChange::None) {
            world.events.push_back(Event{EventKind::Fire, static_cast<int>(i), -1, b.x, b.y, b.z,
                                         static_cast<float>(change)});
        }
    }
    // An enemy with no engine left is doomed (your own plane glides home).
    for (const Pilot& p : world.pilots) {
        Body& b = world.bodies[static_cast<std::size_t>(p.body)];
        if (b.outcome == Outcome::Flying) {
            start_engine_fall(b);
        }
    }
    credit_kills(world);
    count_through(world, rules);
    ++world.tick;
}

} // namespace wof
