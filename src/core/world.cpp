#include "core/world.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>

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

Aero aero_now(const Body& b, const PlaneRules& plane, const Handling& h) noexcept {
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
    return aero;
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

// After a collision's blow: if it broke a plane, stopped its engine or sent it down, that is
// what brought it down (core/damage.hpp's downed_by). One already falling keeps its first cause.
// True if it did.
bool blame_collision(Body& b, bool was_running, bool was_falling) noexcept {
    const bool stopped = was_running && !b.engine_on;
    const bool downed = b.outcome != Outcome::Flying || b.damage.going_down;
    if (!was_falling && (stopped || downed)) {
        b.damage.rammed = true;
        b.damage.burned = false;
        return true;
    }
    return false;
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

} // namespace

Part collision_part(const Body& b, const Body& other, const Rules& rules) noexcept {
    const DamageParams& d = plane_of(rules, b).damage;
    // Its nose is along (s, c); the other plane is ahead of it or astern.
    const float h = b.heading_deg * std::numbers::pi_v<float> / 180.0f;
    const float dx = other.x - b.x;
    const float dy = other.y - b.y;
    const bool ahead = dx * std::sin(h) + dy * std::cos(h) >= 0.0f;
    // What's in the nose: the engine, or on a twin with its engines out on the wings, the body.
    const bool outboard = b.damage.engines > 1 && !d.engines_inboard;
    const auto nose = [&](bool right) {
        return outboard ? Part::Fuselage
                        : (right && b.damage.engines > 1 ? Part::Engine2 : Part::Engine);
    };
    const float across = std::hypot(dx, dy);
    if (across < 1e-3f) {
        return Part::Fuselage; // right on top of it: its middle, so it breaks behind the wing
    }
    // From well outside this plane on the other's side, in through its middle and out the far side:
    // the first of its hit zones the line touches is the part nearest the other plane. (The other's
    // middle may already be over a wingtip, so the line starts beyond the widest plane.) Its middle
    // is the middle of its wings' chord, not the model's origin, which can lie behind the wing (the
    // redone models keep their old origins, #183-#188): so a plane alongside meets the wing.
    constexpr float kOutside = 60.0f; // u: past any plane's half-span
    const float ux = dx / across;
    const float uy = dy / across;
    const WingShape& wings = wing_shape(plane_type(b.type).model);
    const float mid = 0.5f * (wings.back + wings.front);
    const float cx = b.x + mid * std::sin(h);
    const float cy = b.y + mid * std::cos(h);
    const std::optional<HitSpot> hit =
        plane_touch(b, rules.weapon, cx + ux * kOutside, cy + uy * kOutside, cx - ux * kOutside,
                    cy - uy * kOutside);
    if (!hit) {
        return Part::Fuselage; // a safety net: the line runs through its middle, so it can't miss
    }
    const HitSpot s = *hit;
    switch (s.zone) {
    case Zone::Wing:
        return s.right ? Part::RightWing : Part::LeftWing;
    case Zone::Engine:
        return s.right && b.damage.engines > 1 ? Part::Engine2 : Part::Engine;
    case Zone::Nose:
        return nose(s.right);
    case Zone::Cockpit:
        return Part::Cockpit;
    case Zone::Middle:
        return Part::Fuselage;
    case Zone::Rear:
        return Part::Tail;
    case Zone::Body: // (plane_touch names a place along the body, never this)
        break;
    }
    return ahead ? nose(false) : Part::Tail;
}

void break_part(Body& b, Part p, const DamageParams& d) noexcept {
    const Damage& m = b.damage;
    switch (p) {
    case Part::LeftWing:
        apply_hit(b, p, m.left_wing + 1.0f, d);
        break;
    case Part::RightWing:
        apply_hit(b, p, m.right_wing + 1.0f, d);
        break;
    case Part::Engine:
        apply_hit(b, p, m.engine + 1.0f, d);
        break;
    case Part::Engine2:
        apply_hit(b, p, m.engine2 + 1.0f, d);
        break;
    case Part::Cockpit:
        apply_hit(b, p, d.wound_damage * static_cast<float>(d.pilot_wounds) + 1.0f, d);
        break;
    case Part::Fuselage: // it breaks behind the wing and the tail goes
    case Part::Tail:
    case Part::NoseGunner:
    case Part::DorsalGunner:
    case Part::VentralGunner:
        apply_hit(b, Part::Tail, m.tail + 1.0f, d);
        break;
    }
}

void collide(World& w, const Rules& rules) {
    const DamageParams& d = rules.damage; // the shared collision numbers
    for (std::size_t i = 0; i < w.bodies.size(); ++i) {
        for (std::size_t j = i + 1; j < w.bodies.size(); ++j) {
            Body& a = w.bodies[i];
            Body& b = w.bodies[j];
            const int ia = static_cast<int>(i);
            const int jb = static_cast<int>(j);
            const std::pair<int, int> pair{ia, jb};
            const auto had = std::find(w.touching.begin(), w.touching.end(), pair);
            if (a.outcome != Outcome::Flying || b.outcome != Outcome::Flying) {
                if (had != w.touching.end()) {
                    w.touching.erase(had);
                }
                continue;
            }
            const float across = std::hypot(a.x - b.x, a.y - b.y);
            const float reach =
                d.collision_radius_u * (plane_type(a.type).size + plane_type(b.type).size);
            if (across >= reach || std::abs(a.z - b.z) > d.collision_height_u) {
                if (had != w.touching.end()) {
                    w.touching.erase(had); // apart again: they could collide afresh
                }
                continue;
            }
            if (had != w.touching.end()) {
                continue; // the collision they've had, still overlapping
            }
            // Who can run into whom at all is the pilots' rule too (core/ai), so they evade
            // exactly what can hit them: not your escort and you or itself, nothing training keeps
            // unhurt, and with Mid-air collisions off nothing with a player (design/base.md).
            if (!can_collide(w, rules, ia, jb)) {
                continue;
            }
            const Team side_a = team_of(w, ia);
            const Team side_b = team_of(w, jb);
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
            // The weaker plane breaks: it loses the part nearest the other plane and falls by that
            // part's rule (design/crash_sites.md, Mid-air collisions); the other takes what the
            // weaker one had left. Equal totals break both.
            const float ta = total_hp(a);
            const float tb = total_hp(b);
            const Part pa = collision_part(a, b, rules);
            const Part pb = collision_part(b, a, rules);
            int broken = -1;
            if (ta < tb) {
                break_part(a, pa, plane_of(rules, a).damage);
                spread(b, ta, plane_of(rules, b).damage);
                broken = static_cast<int>(i);
            } else if (tb < ta) {
                break_part(b, pb, plane_of(rules, b).damage);
                spread(a, tb, plane_of(rules, a).damage);
                broken = static_cast<int>(j);
            } else {
                break_part(a, pa, plane_of(rules, a).damage);
                break_part(b, pb, plane_of(rules, b).damage);
            }
            w.touching.push_back(pair);
            if (blame_collision(a, ran_a, fell_a)) {
                note_rammed(w, ia, jb);
            }
            if (blame_collision(b, ran_b, fell_b)) {
                note_rammed(w, jb, ia);
            }
            // Multiplayer: what each lost, against the other (kills go by damage; a teamkill by the
            // hit that sent the plane down, #423). A plane the blow sends down counts as all it
            // had: a broken cockpit costs no hit points.
            const auto lost = [](const Body& p, float before, bool was_falling) {
                const bool downed = p.outcome != Outcome::Flying || p.damage.going_down;
                const float loss = before - total_hp(p);
                return downed && !was_falling ? std::max(loss, before) : loss;
            };
            note_hurt(w, rules, ia, jb, lost(a, ta, fell_a));
            note_hurt(w, rules, jb, ia, lost(b, tb, fell_b));
            w.events.push_back(
                Event{EventKind::Collision, broken,
                      broken == static_cast<int>(i) ? static_cast<int>(j) : static_cast<int>(i),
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

// One tick of a plane's flight on a command, by its own type's rules: all fly_body() and
// fly_players() do to fly it.
void fly_plane(Body& b, const InputCommand& cmd, const PlaneRules& plane) {
    const Handling h = handling_of(b, plane.damage);
    fly(b, cmd, plane.flight, aero_now(b, plane, h), kTickSeconds, h);
}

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

// The player who did the most damage to a pilot's plane (multiplayer), or -1 if none did (it went
// down in a collision of enemies).
int most_damage(const Pilot& p) noexcept {
    int pick = -1;
    float best = 0.0f;
    for (int s = 0; s < kMaxSeats; ++s) {
        if (p.damage_by[static_cast<std::size_t>(s)] > best) {
            best = p.damage_by[static_cast<std::size_t>(s)];
            pick = s;
        }
    }
    return pick;
}

// A kill is an enemy going down (or gone) after the player or the escort damaged it, or after any
// collision (marked in collide). EnemyDown's `by` is 0 for yours, or the escort plane's. In
// multiplayer every player's hits count, and `by` is the player who did it the most damage
// (design/multiplayer.md), or -1 when no player hurt it.
void credit_kills(World& w) {
    const bool seats = seated(w);
    for (const Event& e : w.events) {
        if ((e.kind != EventKind::RoundHitPlane && e.kind != EventKind::BlastHitPlane) ||
            e.who <= 0 || e.by < 0) {
            continue;
        }
        const Team from = team_of(w, e.by);
        if (Pilot* p = pilot_of(w, static_cast<std::size_t>(e.who)); p != nullptr) {
            if (from == Team::Player && (seats ? seat_of(w, e.by) >= 0 : e.by == 0)) {
                p->hurt = true;
                if (seats) {
                    p->damage_by[static_cast<std::size_t>(e.by)] += e.damage;
                }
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
            const int by = p.hurt ? (seats ? most_damage(p) : 0) : p.escort_by;
            w.waves.kills += (seats ? p.hurt : by == 0) ? 1 : 0;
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
            // While a cooldown runs; under Once, or before a cooldown has started, it's decided
            // with #248 (owner), so nothing yet.
            if (w.base.closed_s > 0.0f && !w.base.pending) {
                w.base.closed_s += rules.base.bomber_delay_s;
            }
            w.events.push_back(Event{EventKind::BomberThrough, p.body, -1, b.x, b.y, b.z, 0.0f});
        }
    }
}

} // namespace

void fly_body(World& world, const Rules& rules, std::size_t i, InputCommand cmd, bool gunners) {
    Body& b = world.bodies[i];
    const PlaneRules& plane = plane_of(rules, b);
    const Pilot* pilot = pilot_of(world, i);
    if (b.turning_back) {
        // Over a closed runway: round to the north, whatever the keys say.
        const float off = std::fmod(360.0f - b.heading_deg, 360.0f);
        cmd.turn = off <= 180.0f ? kAxisFull : -kAxisFull;
        cmd.pitch = 0;
        cmd.pitch_follows = false;
        cmd.level = AutoLevel::On;
    }
    fly_plane(b, cmd, plane);
    if (!b.damage.going_down) {
        fire_weapons(world, i, cmd, rules);
        // A bomber's, or a fighter's rear gunner (yours too).
        if (gunners && plane.damage.gunners > 0) {
            fire_gunners(world, i, rules);
        }
    }
    if (pilot != nullptr || world.bodies[i].endless) {
        top_up(world.bodies[i], plane);
    }
    // The south edge turns you back while the runway is closed, and your escort back until it's
    // heading home.
    const bool closed =
        pilot == nullptr ? runway_shut(world.base) : pilot->friendly && !pilot->leaving;
    apply_edges(world.bodies[i], rules.edge, kTickSeconds, closed);
    Body& moved = world.bodies[i];
    const float north = std::min(moved.heading_deg, 360.0f - moved.heading_deg);
    if (moved.turning_back && north < 8.0f && moved.y > 5.0f) {
        moved.turning_back = false;
    }
}

void step(World& world, std::span<const InputCommand> commands, const Rules& rules) {
    world.events.clear();
    // Only players' commands come in here, so any of them can call the next wave.
    const bool called = std::any_of(commands.begin(), commands.end(),
                                    [](const InputCommand& c) { return c.next_wave; });
    update_waves(world, rules, called);
    if (seated(world)) {
        seats_sos(world, rules, commands); // asked for, then confirmed by the others flying
    } else if (std::any_of(commands.begin(), commands.end(),
                           [](const InputCommand& c) { return c.sos; })) {
        call_sos(world, rules);
    }
    base_tick(world, rules, kTickSeconds);
    update_flak(world, rules);
    move_targets(world.targets, rules.targets, kTickSeconds);
    for (std::size_t i = 0; i < world.bodies.size(); ++i) {
        if (world.bodies[i].outcome != Outcome::Flying) {
            continue;
        }
        // Each plane flies by its own type's rules, on its player's command or its AI pilot's.
        Pilot* pilot = pilot_of(world, i);
        const InputCommand cmd = pilot != nullptr      ? ai_command(*pilot, world, rules, world.rng)
                                 : i < commands.size() ? commands[i]
                                                       : InputCommand{};
        fly_body(world, rules, i, cmd);
    }
    move_projectiles(world, rules);
    seats_hits(world, rules); // the rounds' and blasts' hits, before the collisions' (#423)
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
    seats_tick(world, rules); // multiplayer's landings, crashes, take-offs and points
    ++world.tick;
}

void fly_players(World& world, std::span<const InputCommand> commands, const Rules& rules) {
    const std::size_t players = std::min(commands.size(), world.bodies.size());
    for (std::size_t i = 0; i < players; ++i) {
        Body& b = world.bodies[i];
        // An AI pilot's plane flies on its pilot's command, never a player's (as in step()).
        if (b.outcome == Outcome::Flying && pilot_of(world, i) == nullptr) {
            fly_plane(b, commands[i], plane_of(rules, b));
        }
    }
}

} // namespace wof
