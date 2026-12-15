#include "core/ai.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/base.hpp"
#include "core/fire.hpp"
#include "core/map.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr float kPi = 3.14159265f;

// Rules where nothing rams (so a test can watch positions), and pilots are perfect shots.
Rules sharp_rules() {
    Rules r;
    r.damage.collision_radius_u = 0.0f;
    r.rederive();
    return r;
}

// The player (a P-26A) at the middle of the map, heading north, level at 150 u/s.
World with_player(const Rules& r, float x = 1440.0f, float y = 1200.0f, float z = 200.0f) {
    World w;
    Body b = new_plane(r, PlaneId::P26A, x, y, 0.0f);
    b.z = z;
    b.speed_u_s = 150.0f;
    b.throttle = 1.0f;
    w.bodies.push_back(b);
    return w;
}

// An enemy He 51 with a pilot of `style`, with no aim error, quick looks and the full look-ahead.
Body& add_enemy(World& w, const Rules& r, Style style, float x, float y, float z, float heading) {
    Body b = new_plane(r, PlaneId::He51B, x, y, heading);
    b.z = z;
    b.speed_u_s = 120.0f;
    b.throttle = 1.0f;
    w.pilots.push_back(
        new_pilot(static_cast<int>(w.bodies.size()), style, Skill{0.0f, 0.1f, 1.0f}, w.rng));
    w.bodies.push_back(b);
    return w.bodies.back();
}

void run(World& w, const Rules& r, float seconds, const InputCommand& player = {}) {
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks; ++i) {
        step(w, std::vector<InputCommand>{player}, r);
    }
}

// Whether two planes are within collision reach (the default collision numbers).
bool touching(const Body& a, const Body& b) {
    const DamageParams d;
    const float reach = d.collision_radius_u * (plane_type(a.type).size + plane_type(b.type).size);
    return std::hypot(a.x - b.x, a.y - b.y) < reach && std::abs(a.z - b.z) <= d.collision_height_u;
}

// How far (degrees) body `a` is off the tail of body `b`: 0 dead astern.
float off_tail(const Body& a, const Body& b) {
    const float to_a = std::atan2(a.x - b.x, a.y - b.y) * 180.0f / kPi;
    return std::abs(std::remainder(to_a - (b.heading_deg + 180.0f), 360.0f));
}

// How a scripted player flies a dogfight.
enum class Fly { Straight, Circle, Weave, Chase };

InputCommand flown(Fly how, float t, const World& w) {
    InputCommand c;
    if (how == Fly::Circle) {
        c.turn = 127;
    } else if (how == Fly::Weave) {
        c.turn = std::fmod(t, 8.0f) < 4.0f ? std::int8_t{127} : std::int8_t{-127};
    } else if (how == Fly::Chase) {
        // After the enemy, matching its height.
        const Body& me = w.bodies[0];
        const Body& e = w.bodies[1];
        const float to = std::atan2(e.x - me.x, e.y - me.y) * 180.0f / kPi;
        const float off = std::remainder(to - me.heading_deg, 360.0f);
        c.turn = static_cast<std::int8_t>(std::clamp(off / 8.0f, -1.0f, 1.0f) * 127.0f);
        const float pitch = std::clamp((e.z - me.z) * 0.8f, -30.0f, 30.0f);
        c.pitch = static_cast<std::int8_t>(std::clamp((pitch - me.pitch_deg) / 4.0f, -1.0f, 1.0f) *
                                           127.0f);
        c.throttle = 127;
    }
    return c;
}

// One enemy against a player who can't be hurt, for a while: what happened.
struct Fight {
    int contacts = 0; // times the two came within collision reach
    int hits = 0;     // rounds that hit the player
    float top = 0.0f; // the highest the enemy got
};

Fight dogfight(Style style, Fly how, std::uint64_t seed, float seconds) {
    Rules r;
    const float reach = r.damage.collision_radius_u * 2.0f;
    const float tall = r.damage.collision_height_u;
    r.damage.collision_radius_u = 0.0f; // count contacts without ending the fight
    r.rederive();
    World w = with_player(r, 14400.0f, 14400.0f);
    w.rng = Rng{seed};
    const float a = static_cast<float>(seed) * 1.7f;
    add_enemy(w, r, style, 14400.0f + 900.0f * std::sin(a), 14400.0f + 900.0f * std::cos(a), 200.0f,
              std::fmod(a * 180.0f / kPi + 180.0f, 360.0f));
    Fight f;
    bool touching = false;
    const int ticks = static_cast<int>(seconds * kTicksPerSecond);
    for (int i = 0; i < ticks; ++i) {
        repair(w.bodies[0], plane_of(r, w.bodies[0]).damage);
        const float t = static_cast<float>(i) * kTickSeconds;
        step(w, std::vector<InputCommand>{flown(how, t, w)}, r);
        for (const Event& e : w.events) {
            f.hits += e.kind == EventKind::RoundHitPlane && e.who == 0 ? 1 : 0;
        }
        const Body& p = w.bodies[0];
        const Body& e = w.bodies[1];
        const bool now = std::hypot(e.x - p.x, e.y - p.y) < reach && std::abs(e.z - p.z) <= tall;
        f.contacts += now && !touching ? 1 : 0;
        touching = now;
        f.top = std::max(f.top, e.z);
    }
    return f;
}

// A wave's fighters against a player flying through them (straight, weaving or circling), with
// nothing colliding, for a while: how often two planes that can collide came within reach.
struct Melee {
    int with_you = 0;   // an enemy and the player
    int each_other = 0; // two enemies
};

Melee wave_pass(int wave, std::uint64_t seed, float seconds, Fly how) {
    Rules r;
    const float radius = r.damage.collision_radius_u;
    const float tall = r.damage.collision_height_u;
    r.damage.collision_radius_u = 0.0f; // count contacts without ending the fight
    r.wave.first_s = 0.0f;              // the wave sets out at once
    r.rederive();
    World w = with_player(r, 14400.0f, 3000.0f);
    w.rng = Rng{seed};
    w.waves = start_waves(r, Nation::Germany, wave);
    Melee m;
    std::vector<char> touching;
    const int ticks = static_cast<int>(seconds * kTicksPerSecond);
    for (int i = 0; i < ticks; ++i) {
        repair(w.bodies[0], plane_of(r, w.bodies[0]).damage);
        const float t = static_cast<float>(i) * kTickSeconds;
        step(w, std::vector<InputCommand>{flown(how, t, w)}, r);
        const std::size_t n = w.bodies.size();
        if (touching.size() != n * n) {
            touching.assign(n * n, 0); // the wave has arrived
        }
        for (std::size_t a = 0; a < n; ++a) {
            for (std::size_t b = a + 1; b < n; ++b) {
                const Body& p = w.bodies[a];
                const Body& q = w.bodies[b];
                const float reach = radius * (plane_type(p.type).size + plane_type(q.type).size);
                const bool now = p.outcome == Outcome::Flying && q.outcome == Outcome::Flying &&
                                 std::hypot(p.x - q.x, p.y - q.y) < reach &&
                                 std::abs(p.z - q.z) <= tall;
                char& was = touching[a * n + b];
                if (now && was == 0) {
                    (a == 0 ? m.with_you : m.each_other) += 1;
                }
                was = now ? 1 : 0;
            }
        }
    }
    return m;
}

} // namespace

TEST_CASE("Enemies dodge you: flying without aiming at them, you're never rammed, but get hit") {
    for (const Style style : {Style::Turn, Style::DiveClimb, Style::HeadOn}) {
        int hits = 0;
        int turning = 0; // contacts while you turn: rare, as you can cut across them
        for (const Fly how : {Fly::Straight, Fly::Circle, Fly::Weave}) {
            for (std::uint64_t seed = 1; seed <= 6; ++seed) {
                const Fight f = dogfight(style, how, seed, 60.0f);
                CAPTURE(static_cast<int>(style));
                CAPTURE(seed);
                if (how == Fly::Straight) {
                    CHECK(f.contacts == 0);
                } else {
                    turning += f.contacts;
                }
                hits += f.hits;
            }
        }
        CAPTURE(static_cast<int>(style));
        CHECK(turning <= 2); // in 12 minutes of it
        CHECK(hits > 100);   // dodging hasn't made them harmless
    }
}

TEST_CASE("A fighter head-on with you evades, keeps its way out, and the two never touch") {
    for (const Style style : {Style::Turn, Style::HeadOn}) {
        CAPTURE(static_cast<int>(style));
        const Rules r = sharp_rules();
        World w = with_player(r, 14400.0f, 14400.0f);
        add_enemy(w, r, style, 14400.0f, 15300.0f, 200.0f, 180.0f);
        bool broke = false;
        bool touched = false;
        int changes = 0; // of its way out, while it evades
        Escape way = Escape::Left;
        for (int i = 0; i < 5 * kTicksPerSecond; ++i) {
            step(w, std::vector<InputCommand>{InputCommand{}}, r);
            const Pilot& p = w.pilots[0];
            if (p.doing == Phase::Break) {
                changes += broke && p.escape != way ? 1 : 0;
                broke = true;
                way = p.escape;
            }
            touched = touched || touching(w.bodies[0], w.bodies[1]);
        }
        CHECK(broke);
        CHECK(w.pilots[0].dodge_from == 0);
        CHECK(changes == 0);
        CHECK_FALSE(touched);
    }
}

TEST_CASE("Two enemy fighters coming at each other evade, and never touch") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f; // watch the flying
    // Two players far apart, north and south, and two enemies between them, each after the one
    // beyond the other: head-on into each other.
    const auto meet = [](const Rules& rules) {
        World w = with_player(rules, 14400.0f, 20000.0f);
        Body south = new_plane(rules, PlaneId::P26A, 14400.0f, 8000.0f, 180.0f);
        south.z = 200.0f;
        south.speed_u_s = 150.0f;
        w.bodies.push_back(south);
        add_enemy(w, rules, Style::Turn, 14400.0f, 13700.0f, 200.0f, 0.0f);
        add_enemy(w, rules, Style::Turn, 14400.0f, 14300.0f, 200.0f, 180.0f);
        for (std::size_t k = 0; k < 2; ++k) {
            // Fixed on its target, and seeing it as it flies.
            Pilot& p = w.pilots[k];
            const Body& t = w.bodies[k];
            p.target = static_cast<int>(k);
            p.skill.reaction_s = 1000.0f;
            p.look_s = 1000.0f;
            p.seen_x = t.x;
            p.seen_y = t.y;
            p.seen_z = t.z;
            p.seen_vy = k == 0 ? 150.0f : -150.0f;
        }
        bool touched = false;
        std::array<bool, 2> broke{};
        for (int i = 0; i < 5 * kTicksPerSecond; ++i) {
            step(w, std::vector<InputCommand>{InputCommand{}, InputCommand{}}, rules);
            touched = touched || touching(w.bodies[2], w.bodies[3]);
            for (std::size_t k = 0; k < 2; ++k) {
                const Pilot& p = w.pilots[k];
                const int other = k == 0 ? 3 : 2;
                broke[k] = broke[k] || (p.doing == Phase::Break && p.dodge_from == other);
            }
        }
        return std::pair{touched, broke[0] && broke[1]};
    };
    const auto [touched, broke] = meet(r);
    CHECK(broke);
    CHECK_FALSE(touched);
    // Not evading, they would have met.
    Rules blind = r;
    blind.ai.avoid_u = 0.0f;
    CHECK(meet(blind).first);
}

TEST_CASE("A fighter evades a bomber, and the bomber holds its course") {
    const Rules r = sharp_rules();
    // A bomber flying south, and a fighter after you to the north, head-on with it.
    const auto run_raid = [&r](bool fighter, bool& touched, bool& broke) {
        World w = with_player(r, 14400.0f, 15500.0f);
        spawn_raid(w, r, PlaneId::He111B2, 1, {}, skill_of(r.ai, 1), 14400.0f, 15000.0f, 200.0f,
                   180.0f);
        if (fighter) {
            add_enemy(w, r, Style::Turn, 14400.0f, 14300.0f, 200.0f, 0.0f);
        }
        for (int i = 0; i < 5 * kTicksPerSecond; ++i) {
            step(w, std::vector<InputCommand>{InputCommand{}}, r);
            if (fighter) {
                touched = touched || touching(w.bodies[1], w.bodies[2]);
                broke = broke || (w.pilots[1].doing == Phase::Break && w.pilots[1].dodge_from == 1);
            }
        }
        return w.bodies[1];
    };
    bool touched = false;
    bool broke = false;
    const Body with = run_raid(true, touched, broke);
    bool unused = false;
    const Body alone = run_raid(false, unused, unused);
    CHECK(broke);
    CHECK_FALSE(touched);
    CHECK(with.x == doctest::Approx(alone.x));
    CHECK(with.y == doctest::Approx(alone.y));
    CHECK(with.z == doctest::Approx(alone.z));
    CHECK(with.heading_deg == doctest::Approx(alone.heading_deg));
}

TEST_CASE("Your escort and an enemy fighter evade each other") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f;
    World w = with_player(r, 14400.0f, 10000.0f);
    add_enemy(w, r, Style::Turn, 14400.0f, 10300.0f, 200.0f, 0.0f); // your escort, ahead of you
    w.bodies[1].enemy = false;
    w.pilots[0].friendly = true;
    w.pilots[0].duty = Duty::Cover;
    add_enemy(w, r, Style::Turn, 14400.0f, 10900.0f, 200.0f, 180.0f); // coming at it
    bool touched = false;
    bool escort_broke = false;
    bool enemy_broke = false;
    for (int i = 0; i < 5 * kTicksPerSecond; ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
        touched = touched || touching(w.bodies[1], w.bodies[2]);
        escort_broke =
            escort_broke || (w.pilots[0].doing == Phase::Break && w.pilots[0].dodge_from == 2);
        enemy_broke =
            enemy_broke || (w.pilots[1].doing == Phase::Break && w.pilots[1].dodge_from == 1);
    }
    CHECK(escort_broke);
    CHECK(enemy_broke);
    CHECK_FALSE(touched);
}

TEST_CASE("Every player is evaded, not just the first") {
    const Rules r = sharp_rules();
    // A second player, head-on with an enemy; the first far away.
    World w = with_player(r, 3000.0f, 3000.0f);
    Body second = new_plane(r, PlaneId::P26A, 14400.0f, 14400.0f, 0.0f);
    second.z = 200.0f;
    second.speed_u_s = 150.0f;
    w.bodies.push_back(second);
    add_enemy(w, r, Style::Turn, 14400.0f, 14700.0f, 200.0f, 180.0f);
    Pilot p = w.pilots[0];
    (void)ai_command(p, w, r, w.rng);
    CHECK(p.doing == Phase::Break);
    CHECK(p.dodge_from == 1);
}

TEST_CASE("A player's plane is evaded even when nothing can run into it") {
    const Rules r = sharp_rules();
    // An enemy head-on with you, 300 u off: does it break for you?
    const auto breaks = [](const Rules& rules, bool unhurt, Collisions c = Collisions::On) {
        World w = with_player(rules, 14400.0f, 14400.0f);
        w.match.rules.collisions = c;
        w.bodies[0].unhurt = unhurt;
        add_enemy(w, rules, Style::Turn, 14400.0f, 14700.0f, 200.0f, 180.0f);
        Pilot p = w.pilots[0];
        (void)ai_command(p, w, rules, w.rng);
        return p.doing == Phase::Break && p.dodge_from == 0;
    };
    // With Mid-air collisions Off (owner, 2026-12-02): the Collisions rule's Enemies Only, and Off.
    CHECK(breaks(r, false, Collisions::EnemiesOnly));
    CHECK(breaks(r, false, Collisions::Off));
    // On the practice range with Damage off, where your plane is unhurt.
    CHECK(breaks(r, true));

    // Your SOS escort can't run into you (design/base.md), and still keeps clear of you.
    World cover = with_player(r, 14400.0f, 14400.0f);
    add_enemy(cover, r, Style::Turn, 14400.0f, 14600.0f, 200.0f, 180.0f);
    cover.bodies[1].enemy = false;
    cover.pilots[0].friendly = true;
    cover.pilots[0].duty = Duty::Cover;
    Pilot p = cover.pilots[0];
    (void)ai_command(p, cover, r, cover.rng);
    CHECK(p.doing == Phase::Break);
    CHECK(p.dodge_from == 0);
}

TEST_CASE("Two AI planes that can't collide don't evade each other") {
    const Rules r = sharp_rules();
    // Two of your SOS escorts on station, head-on with each other, you far away.
    World w = with_player(r, 3000.0f, 3000.0f);
    add_enemy(w, r, Style::Turn, 14400.0f, 14400.0f, 200.0f, 0.0f);
    add_enemy(w, r, Style::Turn, 14400.0f, 14700.0f, 200.0f, 180.0f);
    for (std::size_t k = 0; k < 2; ++k) {
        w.bodies[k + 1].enemy = false;
        w.pilots[k].friendly = true;
        w.pilots[k].duty = Duty::Cover;
    }
    REQUIRE_FALSE(can_collide(w, r, 1, 2));
    Pilot p = w.pilots[0];
    (void)ai_command(p, w, r, w.rng);
    CHECK(p.doing == Phase::Guard);
    // The same two as enemies would.
    for (std::size_t k = 0; k < 2; ++k) {
        w.bodies[k + 1].enemy = true;
        w.pilots[k].friendly = false;
        w.pilots[k].duty = Duty::Hunt;
    }
    p = w.pilots[0];
    (void)ai_command(p, w, r, w.rng);
    CHECK(p.doing == Phase::Break);
    CHECK(p.dodge_from == 2);
}

TEST_CASE("Which planes can collide is as the Collisions rule has it") {
    enum class Who { Player, Unhurt, Escort, Enemy };
    for (const Collisions on : {Collisions::On, Collisions::EnemiesOnly, Collisions::Off}) {
        for (const Who a : {Who::Player, Who::Unhurt, Who::Escort, Who::Enemy}) {
            for (const Who b : {Who::Player, Who::Unhurt, Who::Escort, Who::Enemy}) {
                CAPTURE(static_cast<int>(on));
                CAPTURE(static_cast<int>(a));
                CAPTURE(static_cast<int>(b));
                Rules r;
                World w = with_player(r, 14400.0f, 14400.0f);
                w.match.rules.collisions = on;
                w.bodies.push_back(w.bodies[0]); // on top of each other
                for (int i = 0; i < 2; ++i) {
                    const Who who = i == 0 ? a : b;
                    w.bodies[static_cast<std::size_t>(i)].unhurt = who == Who::Unhurt;
                    if (who == Who::Escort || who == Who::Enemy) {
                        w.pilots.push_back(new_pilot(i, Style::Turn, Skill{}, w.rng));
                        w.pilots.back().friendly = who == Who::Escort;
                    }
                }
                const bool can = can_collide(w, r, 0, 1);
                CHECK(can == can_collide(w, r, 1, 0));
                collide(w, r);
                CHECK(can ==
                      (w.bodies[0].damage.going_down || w.bodies[1].damage.going_down)); // #239
            }
        }
    }
}

TEST_CASE("An escape that would reach the floor, the ceiling or a stall isn't taken") {
    const Rules r = sharp_rules();
    // Head-on with you 300 u off, you `above` it by a little: the way it takes. Two more fighters
    // flank it, just clear, so turning either way would run into one of them.
    const auto way = [&r](float z, float above, float speed, bool flanked = true) {
        World w = with_player(r, 14400.0f, 14400.0f, z + above);
        add_enemy(w, r, Style::Turn, 14400.0f, 14700.0f, z, 180.0f).speed_u_s = speed;
        for (const float side : {-70.0f, 70.0f}) {
            if (flanked) {
                add_enemy(w, r, Style::Turn, 14400.0f + side, 14700.0f, z, 180.0f).speed_u_s =
                    speed;
            }
        }
        Pilot p = w.pilots[0];
        (void)ai_command(p, w, r, w.rng);
        REQUIRE(p.doing == Phase::Break);
        return p.escape;
    };
    const float ceiling =
        plane_of(r, new_plane(r, PlaneId::He51B, 0.0f, 0.0f, 0.0f)).flight.ceiling_u;
    // Unflanked, a hard turn clears soonest.
    const Escape free = way(300.0f, 3.0f, 120.0f, false);
    CHECK((free == Escape::Left || free == Escape::Right));
    // Flanked, in open sky it dives under you, or climbs over you.
    CHECK(way(300.0f, 3.0f, 120.0f) == Escape::Dive);
    CHECK(way(300.0f, -3.0f, 120.0f) == Escape::Climb);
    // Not near the floor, or into the ceiling.
    CHECK(way(r.ai.floor_u + 15.0f, 3.0f, 120.0f) != Escape::Dive);
    CHECK(way(ceiling - 8.0f, -3.0f, 120.0f) != Escape::Climb);
    // Nor slowing to a stall.
    const Body probe = new_plane(r, PlaneId::He51B, 0.0f, 0.0f, 0.0f);
    const float slow = stall_speed(probe, plane_of(r, probe).flight) * 1.2f + 3.0f;
    CHECK(way(300.0f, -3.0f, slow) != Escape::Climb);
}

TEST_CASE("An escape that would leave the map isn't taken") {
    const Rules r = sharp_rules();
    // 40 u inside the west edge, heading north, with you head-on and passing on its right: it would
    // turn away from you, left, but that's off the map, where it would be lost.
    const auto way = [&r](float x) {
        World w = with_player(r, x + 20.0f, 14400.0f);
        w.bodies[0].heading_deg = 180.0f;
        add_enemy(w, r, Style::Turn, x, 14100.0f, 200.0f, 0.0f);
        Pilot p = w.pilots[0];
        (void)ai_command(p, w, r, w.rng);
        REQUIRE(p.doing == Phase::Break);
        return p.escape;
    };
    CHECK(way(14400.0f) == Escape::Left); // in open sky
    CHECK(way(40.0f) != Escape::Left);
}

TEST_CASE("Among many planes near it, an escape still looks out for the nearest") {
    const Rules r = sharp_rules();
    // Head-on with you, flanked 70 u each side, so it dives under you (as above); and fourteen more
    // fighters behind it, flying away, before them in the world: more third planes than an escape
    // looks out for (twelve).
    World w = with_player(r, 14400.0f, 14400.0f, 303.0f);
    add_enemy(w, r, Style::Turn, 14400.0f, 14700.0f, 300.0f, 180.0f);
    for (int i = 0; i < 14; ++i) {
        add_enemy(w, r, Style::Turn, 14400.0f + static_cast<float>(i % 7 - 3) * 80.0f,
                  15100.0f + static_cast<float>(i / 7) * 150.0f, 300.0f, 0.0f);
    }
    for (const float side : {-70.0f, 70.0f}) {
        add_enemy(w, r, Style::Turn, 14400.0f + side, 14700.0f, 300.0f, 180.0f);
    }
    Pilot p = w.pilots[0];
    (void)ai_command(p, w, r, w.rng);
    REQUIRE(p.doing == Phase::Break);
    CHECK(p.escape == Escape::Dive);
}

TEST_CASE("A pilot with a limp engine doesn't count on climbing out like a healthy one") {
    const Rules r = sharp_rules();
    // Head-on with you, flanked 70 u each side, you 3 u below it, at 82 u/s. Healthy, it climbs
    // over you; on the extinguisher's limp mode (a share of the power) that climb would slow it
    // toward a stall, so it dives under you instead.
    const auto way = [&r](bool limp) {
        World w = with_player(r, 14400.0f, 14400.0f, 297.0f);
        add_enemy(w, r, Style::Turn, 14400.0f, 14700.0f, 300.0f, 180.0f).speed_u_s = 82.0f;
        w.bodies[1].damage.limp = limp;
        for (const float side : {-70.0f, 70.0f}) {
            add_enemy(w, r, Style::Turn, 14400.0f + side, 14700.0f, 300.0f, 180.0f).speed_u_s =
                82.0f;
        }
        Pilot p = w.pilots[0];
        (void)ai_command(p, w, r, w.rng);
        REQUIRE(p.doing == Phase::Break);
        return p.escape;
    };
    CHECK(way(false) == Escape::Climb);
    CHECK(way(true) == Escape::Dive);
}

TEST_CASE("A rookie sees a collision coming later than a veteran; full sight from wave 6") {
    const AiParams a;
    CHECK(skill_of(a, 1).avoid_frac == doctest::Approx(0.5f));
    CHECK(skill_of(a, 3).avoid_frac == doctest::Approx(0.7f));
    CHECK(skill_of(a, 6).avoid_frac == doctest::Approx(1.0f));
    CHECK(skill_of(a, 50).avoid_frac == doctest::Approx(1.0f));
    const Rules r = sharp_rules();
    std::array<float, 2> seen_at{};
    for (std::size_t k = 0; k < 2; ++k) {
        World w = with_player(r, 14400.0f, 14400.0f);
        add_enemy(w, r, Style::Turn, 14400.0f, 16000.0f, 200.0f, 180.0f);
        w.pilots[0].skill.avoid_frac = skill_of(r.ai, k == 0 ? 1 : 10).avoid_frac;
        for (int i = 0; i < 10 * kTicksPerSecond && w.pilots[0].doing != Phase::Break; ++i) {
            step(w, std::vector<InputCommand>{InputCommand{}}, r);
            seen_at[k] = std::hypot(w.bodies[1].x - w.bodies[0].x, w.bodies[1].y - w.bodies[0].y);
        }
    }
    CAPTURE(seen_at[0]);
    CAPTURE(seen_at[1]);
    CHECK(seen_at[0] < seen_at[1] * 0.7f);
}

TEST_CASE("Evading, a pilot still fires when it has a shot") {
    const Rules r = sharp_rules();
    World w = with_player(r);
    add_enemy(w, r, Style::Turn, 1440.0f, 1400.0f, 200.0f, 180.0f); // 200 u, nose on
    Pilot p = w.pilots[0];
    const InputCommand c = ai_command(p, w, r, w.rng);
    CHECK(p.doing == Phase::Break);
    CHECK(c.guns);
}

TEST_CASE("Evading you, a pilot picks again when another plane becomes clearly the sooner danger") {
    const Rules r = sharp_rules();
    // Head-on with you, 350 u off: it evades you.
    World w = with_player(r, 14400.0f, 14400.0f);
    add_enemy(w, r, Style::Turn, 14400.0f, 14750.0f, 200.0f, 180.0f);
    Pilot p = w.pilots[0];
    (void)ai_command(p, w, r, w.rng);
    REQUIRE(p.doing == Phase::Break);
    REQUIRE(p.dodge_from == 0);
    // Then another fighter 70 u in front of it, coming the other way, passes far sooner.
    add_enemy(w, r, Style::Turn, 14400.0f, 14680.0f, 200.0f, 0.0f);
    (void)ai_command(p, w, r, w.rng);
    CHECK(p.doing == Phase::Break);
    CHECK(p.dodge_from == 2);
}

TEST_CASE("A pilot picks its way out again when the plane it evades turns into it, not otherwise") {
    const Rules r = sharp_rules();
    // You, head-on and 20 u to its left: it's evading you with a hard left, into your side, chosen
    // when your pass looked `then` (a share of the zone) apart. Now it looks about 0.33.
    const auto after = [&r](float then) {
        World w = with_player(r, 14420.0f, 14400.0f);
        add_enemy(w, r, Style::Turn, 14400.0f, 14700.0f, 200.0f, 180.0f);
        Pilot p = w.pilots[0];
        p.dodge_s = 0.3f;
        p.escape = Escape::Left;
        p.dodge_from = 0;
        p.dodge_apart = then;
        (void)ai_command(p, w, r, w.rng);
        REQUIRE(p.doing == Phase::Break);
        REQUIRE(p.dodge_from == 0);
        return p;
    };
    // Your pass has come far nearer since (you turned into it): it picks again, out of your way.
    const Pilot turned = after(0.9f);
    CHECK(turned.escape != Escape::Left);
    CHECK(turned.dodge_apart < 0.5f);
    // No nearer than when it chose: it keeps its way.
    const Pilot same = after(0.4f);
    CHECK(same.escape == Escape::Left);
    CHECK(same.dodge_apart == doctest::Approx(0.4f));
}

TEST_CASE("Between two bombers flying abreast, a fighter doesn't keep swapping its way out") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f;
    // You fly north between two bombers 80 u apart coming south. A fighter ahead of you turns,
    // passes you head-on, comes round onto your tail and follows you between them, turning.
    // Choosing again on every change of the sooner danger, its way out changed 16 to 28 times in
    // these 9 s.
    for (const float off : {-30.0f, -15.0f, 0.0f, 15.0f, 30.0f}) {
        CAPTURE(off);
        World w = with_player(r, 14400.0f, 13000.0f);
        for (const float x : {14360.0f, 14440.0f}) {
            spawn_raid(w, r, PlaneId::He111B2, 1, {}, skill_of(r.ai, 1), x, 15000.0f, 200.0f,
                       180.0f);
        }
        add_enemy(w, r, Style::Turn, 14400.0f + off, 14000.0f, 200.0f, 0.0f);
        int changes = 0; // of its way out, while it evades a bomber
        bool broke = false;
        Escape way = Escape::Left;
        bool touched = false;
        for (int i = 0; i < 9 * kTicksPerSecond; ++i) {
            step(w, std::vector<InputCommand>{InputCommand{}}, r);
            const Pilot& p = w.pilots[2];
            if (p.doing == Phase::Break && p.dodge_from != 0) {
                changes += broke && p.escape != way ? 1 : 0;
                broke = true;
                way = p.escape;
            }
            touched =
                touched || touching(w.bodies[3], w.bodies[1]) || touching(w.bodies[3], w.bodies[2]);
        }
        CHECK(broke);
        CHECK(changes <= 6);
        CHECK_FALSE(touched);
    }
}

TEST_CASE("A fighter on fire evades a plane head-on with it, and otherwise dives to blow it out") {
    const Rules r = sharp_rules();
    // On fire, with you head-on 300 u off, or far away.
    const auto flown = [&r](bool near) {
        World w = with_player(r, near ? 14400.0f : 3000.0f, near ? 14400.0f : 3000.0f);
        add_enemy(w, r, Style::Turn, 14400.0f, 14700.0f, 200.0f, 180.0f);
        w.bodies[1].damage.burning[0] = true;
        REQUIRE(on_fire(w.bodies[1]));
        Pilot p = w.pilots[0];
        (void)ai_command(p, w, r, w.rng);
        return p;
    };
    const Pilot near = flown(true);
    CHECK(near.doing == Phase::Break);
    CHECK(near.dodge_from == 0);
    CHECK(flown(false).doing == Phase::Douse);
}

TEST_CASE("Your escort heading home still evades an enemy coming at it") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f;
    // Your SOS escort, sent home and flying south, you far away; an enemy fighter coming north at
    // it 300 u off, or far away.
    const auto flown = [&r](bool near) {
        World w = with_player(r, 3000.0f, 3000.0f);
        add_enemy(w, r, Style::Turn, 14400.0f, 14400.0f, 200.0f, 180.0f);
        w.bodies[1].enemy = false;
        Pilot& escort = w.pilots[0];
        escort.friendly = true;
        escort.duty = Duty::Cover;
        escort.leaving = true;
        add_enemy(w, r, Style::Turn, near ? 14400.0f : 20000.0f, near ? 14100.0f : 20000.0f, 200.0f,
                  0.0f);
        Pilot p = w.pilots[0];
        (void)ai_command(p, w, r, w.rng);
        return p;
    };
    const Pilot near = flown(true);
    CHECK(near.doing == Phase::Break);
    CHECK(near.dodge_from == 2);
    CHECK(flown(false).doing == Phase::Return);
}

TEST_CASE("Inside the edge margin, a pilot evades first and turns back once clear") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f;
    r.ai.edge_margin_u = 2000.0f; // so it's still inside the margin once clear
    // Near the west edge, heading east back into the battle area, with you head-on 300 u off.
    World w = with_player(r, 1300.0f, 14400.0f);
    w.bodies[0].heading_deg = 270.0f;
    add_enemy(w, r, Style::Turn, 1000.0f, 14400.0f, 200.0f, 90.0f);
    step(w, std::vector<InputCommand>{InputCommand{}}, r);
    CHECK(w.pilots[0].doing == Phase::Break);
    CHECK(w.pilots[0].dodge_from == 0);
    // Flown on: once clear of you, it's turning back, still inside the margin.
    bool cleared = false;
    bool touched = false;
    for (int i = 0; i < 4 * kTicksPerSecond && !cleared; ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
        touched = touched || touching(w.bodies[0], w.bodies[1]);
        cleared = w.pilots[0].doing != Phase::Break;
    }
    CHECK(cleared);
    CHECK_FALSE(touched);
    CHECK(w.pilots[0].doing == Phase::Return);
    CHECK(w.bodies[1].x < r.ai.edge_margin_u);
}

TEST_CASE("A pilot expects a turning plane to keep turning") {
    const Rules r = sharp_rules();
    // You at 150 u/s, heading north, banked 30 degrees right: where your turn takes you in 1 s.
    const Body probe = new_plane(r, PlaneId::P26A, 0.0f, 0.0f, 0.0f);
    const FlightParams& f = plane_of(r, probe).flight;
    const float rate = turn_lean(30.0f, f) * turn_rate(f, 150.0f) * kPi / 180.0f; // radians a s
    const float radius = 150.0f / rate;
    const float meet_x = radius * (1.0f - std::cos(rate));
    const float meet_y = radius * std::sin(rate);
    // Straight on, you'd pass that far to its side: wider than the zone.
    REQUIRE(meet_x > r.ai.avoid_u * 1.2f);
    // An enemy flying north beside you, at 120 u/s, there at the same moment.
    const auto breaks = [&r, meet_x, meet_y](float bank) {
        World w = with_player(r, 14400.0f, 14400.0f);
        w.bodies[0].bank_deg = bank;
        add_enemy(w, r, Style::Turn, 14400.0f + meet_x, 14400.0f + meet_y - 120.0f, 200.0f, 0.0f);
        Pilot p = w.pilots[0];
        (void)ai_command(p, w, r, w.rng);
        return p.doing == Phase::Break && p.dodge_from == 0;
    };
    CHECK(breaks(30.0f));
    CHECK_FALSE(breaks(0.0f));
}

TEST_CASE("ai.avoid_u = 0 switches evading off; with ai.avoid_s = 0 only a plane already near is") {
    // An enemy head-on with you, `gap` off: does it break?
    const auto breaks = [](float avoid_s, float avoid_u, float gap) {
        Rules r = sharp_rules();
        r.ai.avoid_s = avoid_s;
        r.ai.avoid_u = avoid_u;
        World w = with_player(r, 14400.0f, 14400.0f);
        add_enemy(w, r, Style::Turn, 14400.0f, 14400.0f + gap, 200.0f, 180.0f);
        Pilot p = w.pilots[0];
        (void)ai_command(p, w, r, w.rng);
        return p.doing == Phase::Break;
    };
    CHECK(breaks(1.5f, 60.0f, 300.0f));
    CHECK_FALSE(breaks(1.5f, 0.0f, 300.0f));
    CHECK_FALSE(breaks(1.5f, 0.0f, 40.0f));
    // No look ahead: nothing coming is seen, but a plane already inside the zone still is.
    CHECK_FALSE(breaks(0.0f, 60.0f, 300.0f));
    CHECK(breaks(0.0f, 60.0f, 40.0f));
}

TEST_CASE("Your SOS escort forming up behind you never breaks for you (#198)") {
    // The inner stations are 45 u to your side and 55 u behind (core/base.cpp), and an escort
    // guards 20 u above you (core/ai.cpp, as enemy escorts do); the avoid zone is 15 u tall, so
    // drawing level with you it passes over the zone, not through it. It never quite holds its
    // station: it closes from behind, overshoots and falls back every 20 s or so (#226). At 15 u
    // up the inner two broke 85 ticks in the first 30 s, 108 in the next 60 s and 64 when you
    // throttled back with one on station.
    const Rules r;
    World w = with_player(r, 14400.0f, 3000.0f);
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r));
    for (int i = 0; i < 25 * kTicksPerSecond && escorts_flying(w) < r.base.escorts; ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
    }
    REQUIRE(escorts_flying(w) == r.base.escorts);
    const std::size_t n = w.pilots.size();
    // How far escort `p` is off its station in world `at`.
    const auto off_station = [](const World& at, const Pilot& p) {
        const Body& me = at.bodies[0];
        const Body& b = at.bodies[static_cast<std::size_t>(p.body)];
        const float h = me.heading_deg * kPi / 180.0f;
        const float tx = me.x + std::sin(h) * p.station_ahead_u + std::cos(h) * p.station_right_u;
        const float ty = me.y + std::cos(h) * p.station_ahead_u - std::sin(h) * p.station_right_u;
        return std::hypot(tx - b.x, ty - b.y);
    };
    std::vector<int> early(n, 0);    // ticks in Break in the first 30 s after it arrives
    std::vector<int> later(n, 0);    // in the next 60 s
    std::vector<int> back(n, 0);     // and, instead, in 6 s of you throttling back from 30 s on
    std::vector<float> off(n, 0.0f); // its mean distance off station in the 60 s
    std::vector<char> near(n, 0);    // it came within 100 u of its station
    // Flies `at` for `ticks` with `in`, adding up each escort's ticks in Break.
    const auto fly = [&](World& at, int ticks, const InputCommand& in, std::vector<int>& breaks) {
        for (int i = 0; i < ticks; ++i) {
            step(at, std::vector<InputCommand>{in}, r);
            for (std::size_t k = 0; k < n; ++k) {
                const Pilot& p = at.pilots[k];
                const float d = off_station(at, p);
                breaks[k] += p.doing == Phase::Break ? 1 : 0;
                near[k] = near[k] != 0 || d < 100.0f ? 1 : 0;
                if (&breaks == &later) {
                    off[k] += d / static_cast<float>(ticks);
                }
            }
        }
    };
    fly(w, 30 * kTicksPerSecond, InputCommand{}, early);
    World slowing = w;
    fly(w, 60 * kTicksPerSecond, InputCommand{}, later);
    // The other way on from 30 s: when an inner escort is next on station, overtaking you, you
    // throttle right back and it comes up past you.
    int waited = 0;
    for (; waited < 30 * kTicksPerSecond && off_station(slowing, slowing.pilots[1]) >= 30.0f;
         ++waited) {
        step(slowing, std::vector<InputCommand>{InputCommand{}}, r);
    }
    REQUIRE(waited < 30 * kTicksPerSecond);
    InputCommand ease;
    ease.throttle = -127;
    fly(slowing, 6 * kTicksPerSecond, ease, back);
    for (std::size_t k = 0; k < n; ++k) {
        const Pilot& p = w.pilots[k];
        CAPTURE(k);
        MESSAGE("escort " << k << " (station " << p.station_right_u << " right, "
                          << p.station_ahead_u << " ahead): " << early[k] << ", " << later[k]
                          << " and " << back[k]
                          << " ticks in Break (first 30 s, next 60 s, throttled back 6 s); "
                          << off[k] << " u off station on average in the 60 s");
        CHECK(early[k] == 0);
        CHECK(later[k] == 0);
        CHECK(back[k] == 0);
        CHECK(near[k] != 0);
        CHECK(w.bodies[static_cast<std::size_t>(p.body)].outcome == Outcome::Flying);
        CHECK(slowing.bodies[static_cast<std::size_t>(p.body)].outcome == Outcome::Flying);
    }
}

TEST_CASE("A wave flown through: few contacts at wave 1 or wave 8 (a fixed-seed measure, #198)") {
    // Limited: ten fixed seeds of three scripted players, not balance data (that's the headless
    // runner's, #178). Before #198 these were, with you / between enemies, at waves 1 and 8:
    // straight 0/0 and 1/1, weaving 0/0 and 4/122, circling 1/0 and 11/143.
    for (const Fly how : {Fly::Straight, Fly::Weave, Fly::Circle}) {
        for (const int wave : {1, 8}) {
            Melee total;
            for (std::uint64_t seed = 1; seed <= 10; ++seed) {
                const Melee m = wave_pass(wave, seed, 120.0f, how);
                total.with_you += m.with_you;
                total.each_other += m.each_other;
            }
            const char* flying = how == Fly::Straight ? "straight"
                                 : how == Fly::Weave  ? "weaving"
                                                      : "circling";
            MESSAGE("you " << std::string(flying) << ", wave " << wave << ": " << total.with_you
                           << " contacts with you, " << total.each_other
                           << " between enemies, in 10 x 120 s");
            CAPTURE(std::string(flying));
            CAPTURE(wave);
            CHECK(total.with_you <= 3);
            CHECK(total.each_other <= 3);
        }
    }
}

TEST_CASE("Chased in a dogfight, enemies don't climb away") {
    for (const Style style : {Style::Turn, Style::DiveClimb, Style::HeadOn}) {
        for (std::uint64_t seed = 1; seed <= 8; ++seed) {
            const Fight f = dogfight(style, Fly::Chase, seed, 90.0f);
            CAPTURE(static_cast<int>(style));
            CAPTURE(seed);
            CHECK(f.top < 200.0f + 220.0f); // from 200 u: never off toward the ceiling
        }
    }
}

TEST_CASE("In close there's no setting up, and a climb gives up after a while") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f;
    for (const Style style : {Style::DiveClimb, Style::HeadOn}) {
        World w = with_player(r);
        add_enemy(w, r, style, 1640.0f, 1200.0f, 200.0f, 270.0f); // 200 u off
        run(w, r, kTickSeconds);
        CHECK(w.pilots[0].phase == Phase::Attack);
    }
    // Far off and far below: it can't get above, so it attacks anyway.
    World w = with_player(r, 14400.0f, 14400.0f, 500.0f);
    add_enemy(w, r, Style::DiveClimb, 14400.0f, 17400.0f, 100.0f, 180.0f);
    run(w, r, 1.0f);
    CHECK(w.pilots[0].phase == Phase::Climb);
    // Up to the target's height and the dive's, below its own ceiling (#259): the He 51B's
    // 25,300 ft is the lower.
    const float ceiling = plane_of(r, w.bodies[1]).flight.ceiling_u;
    CHECK(w.pilots[0].climb_to_u ==
          doctest::Approx(std::min(ceiling - 10.0f, 580.0f)).epsilon(0.02));
    run(w, r, r.ai.climb_max_s);
    CHECK(w.pilots[0].phase != Phase::Climb);
}

TEST_CASE("Later waves aim better and react faster, down to the best") {
    const AiParams p;
    CHECK(skill_of(p, 1).aim_error_deg == doctest::Approx(8.0f));
    CHECK(skill_of(p, 1).reaction_s == doctest::Approx(0.5f));
    CHECK(skill_of(p, 4).aim_error_deg < skill_of(p, 1).aim_error_deg);
    CHECK(skill_of(p, 4).reaction_s < skill_of(p, 1).reaction_s);
    CHECK(skill_of(p, 50).aim_error_deg == doctest::Approx(2.0f));
    CHECK(skill_of(p, 50).reaction_s == doctest::Approx(0.15f));
}

TEST_CASE("A pilot turns toward its target, and only fires close and nose on") {
    const Rules r = sharp_rules();
    World w = with_player(r);
    // East of the player, heading north: the player is to the west, so it turns left.
    add_enemy(w, r, Style::Turn, 1900.0f, 1200.0f, 200.0f, 0.0f);
    Pilot p = w.pilots[0];
    InputCommand c = ai_command(p, w, r, w.rng);
    CHECK(c.turn < 0);
    CHECK_FALSE(c.guns); // 460 u away
    // Right behind it, close, nose on.
    w.bodies[1].x = 1440.0f;
    w.bodies[1].y = 1080.0f;
    p = w.pilots[0];
    c = ai_command(p, w, r, w.rng);
    CHECK(c.guns);
    // Same spot, looking the other way: no.
    w.bodies[1].heading_deg = 180.0f;
    p = w.pilots[0];
    CHECK_FALSE(ai_command(p, w, r, w.rng).guns);
}

TEST_CASE("A pilot pulls out of a low dive instead of hitting the ground") {
    const Rules r = sharp_rules();
    World w = with_player(r, 1440.0f, 1200.0f, 10.0f);
    Body& e = add_enemy(w, r, Style::Turn, 1440.0f, 900.0f, 70.0f, 0.0f);
    e.pitch_deg = -40.0f;
    e.speed_u_s = 180.0f;
    float lowest = 1000.0f;
    for (int i = 0; i < 4 * kTicksPerSecond; ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
        lowest = std::min(lowest, w.bodies[1].z);
    }
    CHECK(w.bodies[1].outcome == Outcome::Flying);
    CHECK(lowest > 20.0f);
}

TEST_CASE("Pilots stay inside the battle area, even chasing a player along its edge") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f; // watch the flying, not the shooting
    World w = with_player(r, 120.0f, 4500.0f);
    add_enemy(w, r, Style::Turn, 600.0f, 4400.0f, 200.0f, 270.0f);
    add_enemy(w, r, Style::HeadOn, 400.0f, 4300.0f, 200.0f, 300.0f);
    add_enemy(w, r, Style::DiveClimb, 500.0f, 4200.0f, 200.0f, 320.0f);
    InputCommand circle;
    circle.turn = 127; // the player circles by the corner
    for (int i = 0; i < 40 * kTicksPerSecond; ++i) {
        step(w, std::vector<InputCommand>{circle}, r);
        for (std::size_t k = 1; k < w.bodies.size(); ++k) {
            const Body& b = w.bodies[k];
            REQUIRE(b.outcome == Outcome::Flying);
            REQUIRE(b.x > 0.0f);
            REQUIRE(b.x < static_cast<float>(kMapWidthU));
            REQUIRE(b.y > 0.0f);
            REQUIRE(b.y < static_cast<float>(kMapDepthU));
        }
    }
}

TEST_CASE("A turn-fighter gets onto a straight-flying plane's tail and stays near it") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f;
    World w = with_player(r, 1440.0f, 600.0f);
    // Starting ahead and to the side, coming the other way.
    add_enemy(w, r, Style::Turn, 1650.0f, 1100.0f, 200.0f, 180.0f);
    InputCommand slow;
    slow.throttle = -127; // ease off, short of a stall, so the He 51 can keep up
    run(w, r, 1.2f, slow);
    run(w, r, 8.8f);
    // Over the next ten seconds, most of the time behind you and close.
    int behind = 0;
    for (int i = 0; i < 10 * kTicksPerSecond; ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
        const float d = std::hypot(w.bodies[1].x - w.bodies[0].x, w.bodies[1].y - w.bodies[0].y);
        behind += off_tail(w.bodies[1], w.bodies[0]) < 60.0f && d < 300.0f ? 1 : 0;
    }
    CHECK(behind > 7 * kTicksPerSecond);
}

TEST_CASE("Dive-and-climb gets above its target before it attacks") {
    Rules r = sharp_rules();
    r.ai.fire_range_u = 0.0f;
    World w = with_player(r);
    add_enemy(w, r, Style::DiveClimb, 2640.0f, 1400.0f, 200.0f, 270.0f); // from a distance
    InputCommand circle;
    circle.turn = 127;
    bool attacked = false;
    float height_at_attack = 0.0f;
    for (int i = 0; i < 40 * kTicksPerSecond && !attacked; ++i) {
        step(w, std::vector<InputCommand>{circle}, r);
        if (w.pilots[0].phase == Phase::Attack) {
            attacked = true;
            height_at_attack = w.bodies[1].z - w.bodies[0].z;
        }
    }
    CHECK(attacked);
    CHECK(height_at_attack > 50.0f);
}

TEST_CASE("Enemy fighters can hit a plane that flies straight") {
    Rules r = sharp_rules();
    World w = with_player(r, 1440.0f, 600.0f);
    add_enemy(w, r, Style::Turn, 1440.0f, 450.0f, 200.0f, 0.0f);
    InputCommand slow;
    slow.throttle = -127;
    int hits = 0;
    for (int i = 0; i < 12 * kTicksPerSecond; ++i) {
        step(w, std::vector<InputCommand>{slow}, r);
        for (const Event& e : w.events) {
            hits += e.kind == EventKind::RoundHitPlane && e.who == 0 && e.by == 1 ? 1 : 0;
        }
    }
    CHECK(hits > 3);
}

TEST_CASE("Enemy fighters never run out of ammunition or fuel") {
    const Rules r = sharp_rules();
    World w = with_player(r);
    add_enemy(w, r, Style::Turn, 1440.0f, 1080.0f, 200.0f, 0.0f);
    w.bodies[1].fuel = 0.1f;
    w.bodies[1].loadout.guns[0].rounds = 3;
    run(w, r, 2.0f);
    const PlaneRules& plane = plane_of(r, w.bodies[1]);
    CHECK(w.bodies[1].loadout.guns[0].rounds == plane.guns[0].rounds);
    CHECK(w.bodies[1].fuel == doctest::Approx(1.0f));
    CHECK(w.bodies[1].engine_on);
}

TEST_CASE("A kill is an enemy going down after the player has hit or rammed it") {
    const Rules r = sharp_rules();
    World w = with_player(r);
    add_enemy(w, r, Style::Turn, 1440.0f, 2500.0f, 200.0f, 0.0f);
    add_enemy(w, r, Style::Turn, 2000.0f, 2500.0f, 200.0f, 0.0f);
    // The first is hit by the player's round, then goes down; the second goes down on its own.
    Round round;
    round.x = w.bodies[1].x;
    round.y = w.bodies[1].y - 4.0f;
    round.z = w.bodies[1].z;
    round.vy = 500.0f;
    round.life_s = 0.5f;
    round.owner = 0;
    w.rounds.push_back(round);
    run(w, r, 0.1f);
    CHECK(w.pilots[0].hurt);
    CHECK(w.waves.kills == 0);
    w.bodies[1].damage.going_down = true;
    w.bodies[2].damage.going_down = true;
    step(w, std::vector<InputCommand>{InputCommand{}}, r);
    CHECK(w.waves.kills == 1);
    CHECK(std::count_if(w.events.begin(), w.events.end(),
                        [](const Event& e) { return e.kind == EventKind::EnemyDown; }) == 1);
    run(w, r, 1.0f);
    CHECK(w.waves.kills == 1); // counted once
}
