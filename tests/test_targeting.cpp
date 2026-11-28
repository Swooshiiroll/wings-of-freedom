#include "core/targeting.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "core/iso.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr float kPi = 3.14159265f;

// You, a P-12E heading north at 120 u/s, at (5000, 5000) and 200 u.
World you(const Rules& r) {
    World w;
    Body b = new_plane(r, PlaneId::P12E, 5000.0f, 5000.0f, 0.0f);
    b.z = 200.0f;
    b.speed_u_s = 120.0f;
    w.bodies.push_back(b);
    return w;
}

// An enemy at an offset from you (east, north, up), flying a heading at a speed. Returns its body.
int enemy(World& w, const Rules& r, float east, float north, float up, float heading,
          float speed = 100.0f) {
    Body b = new_plane(r, PlaneId::He51B, w.bodies[0].x + east, w.bodies[0].y + north, heading);
    b.z = w.bodies[0].z + up;
    b.speed_u_s = speed;
    const int body = static_cast<int>(w.bodies.size());
    w.pilots.push_back(new_pilot(body, Style::Turn, Skill{}, w.rng));
    w.bodies.push_back(b);
    return body;
}

// Fires one burst's first rounds at once and flies them, the enemy flying straight: any hit?
bool shot_hits(World w, const Rules& r, int target) {
    InputCommand fire;
    fire.guns = true;
    fire_weapons(w, 0, fire, r);
    REQUIRE_FALSE(w.rounds.empty());
    Body& t = w.bodies[static_cast<std::size_t>(target)];
    const float h = t.heading_deg * kPi / 180.0f;
    for (int i = 0; i < 2 * kTicksPerSecond && !w.rounds.empty(); ++i) {
        t.x += std::sin(h) * t.speed_u_s * kTickSeconds;
        t.y += std::cos(h) * t.speed_u_s * kTickSeconds;
        w.events.clear();
        move_projectiles(w, r);
        if (std::any_of(w.events.begin(), w.events.end(), [target](const Event& e) {
                return e.kind == EventKind::RoundHitPlane && e.who == target;
            })) {
            return true;
        }
    }
    return false;
}

// Points you where the gauge says.
void follow(World& w, const AimSolution& s) {
    w.bodies[0].heading_deg = wrap_heading(w.bodies[0].heading_deg + s.turn_deg);
    w.bodies[0].pitch_deg += s.pitch_deg;
}

} // namespace

TEST_CASE("The lock takes the enemy nearest your nose, keeps it, and T moves outwards") {
    const Rules r;
    World w = you(r);
    const int side = enemy(w, r, 600.0f, 600.0f, 0.0f, 0.0f);  // 45 degrees off
    const int ahead = enemy(w, r, 100.0f, 900.0f, 0.0f, 0.0f); // 6 degrees off
    const int behind = enemy(w, r, 0.0f, -300.0f, 0.0f, 0.0f); // 180
    TargetLock lock;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == ahead);
    w.bodies[0].heading_deg = 45.0f; // another is now nearer the nose: still locked
    update_lock(lock, w, 0, false);
    CHECK(lock.body == ahead);
    w.bodies[0].heading_deg = 0.0f;
    update_lock(lock, w, 0, true);
    CHECK(lock.body == side);
    update_lock(lock, w, 0, true);
    CHECK(lock.body == behind);
    update_lock(lock, w, 0, true);
    CHECK(lock.body == ahead); // round again
    w.bodies[static_cast<std::size_t>(ahead)].damage.going_down = true;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == side);
    w.bodies[static_cast<std::size_t>(side)].outcome = Outcome::ShotDown;
    w.bodies[static_cast<std::size_t>(behind)].outcome = Outcome::ShotDown;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == -1);
    CHECK_FALSE(aim_at(w, r, 0, lock.body).locked);
}

TEST_CASE("Only enemy planes are locked, never your own") {
    const Rules r;
    World w = you(r);
    Body other = w.bodies[0]; // a second player's plane: no pilot
    other.y += 100.0f;
    w.bodies.push_back(other);
    TargetLock lock;
    update_lock(lock, w, 0, false);
    CHECK(lock.body == -1);
}

TEST_CASE("The needles say which way to turn and whether to climb, and centre when lined up") {
    const Rules r;
    World w = you(r);
    const int right_high = enemy(w, r, 800.0f, 800.0f, 60.0f, 0.0f);
    AimSolution s = aim_at(w, r, 0, right_high);
    REQUIRE(s.locked);
    CHECK(s.turn_deg == doctest::Approx(45.0f).epsilon(0.05));
    CHECK(s.pitch_deg > 1.0f);
    CHECK(s.range_u == doctest::Approx(std::hypot(800.0f, 800.0f)));
    CHECK_FALSE(s.lead); // far out: pointing at the plane
    CHECK_FALSE(s.on_target);
    follow(w, s);
    s = aim_at(w, r, 0, right_high);
    CHECK(s.turn_deg == doctest::Approx(0.0f).epsilon(0.05));
    CHECK(s.pitch_deg == doctest::Approx(0.0f).epsilon(0.05));
    const int left_low = enemy(w, r, -900.0f, 100.0f, -80.0f, 0.0f);
    w.bodies[0].heading_deg = 0.0f;
    w.bodies[0].pitch_deg = 0.0f;
    s = aim_at(w, r, 0, left_low);
    CHECK(s.turn_deg < -60.0f);
    CHECK(s.pitch_deg < -1.0f);
}

TEST_CASE("In gun reach it shows where to shoot, ahead of a crossing plane, and that hits") {
    const Rules r;
    World w = you(r);
    const int crossing = enemy(w, r, 0.0f, 220.0f, 8.0f, 90.0f, 110.0f); // flying east
    AimSolution s = aim_at(w, r, 0, crossing);
    REQUIRE(s.lead);
    CHECK(s.turn_deg > 8.0f); // ahead of it, not at it
    CHECK_FALSE(s.on_target); // nose still straight
    CHECK_FALSE(shot_hits(w, r, crossing));
    follow(w, s);
    s = aim_at(w, r, 0, crossing);
    CHECK(s.on_target);
    CHECK(shot_hits(w, r, crossing));
}

TEST_CASE("The light agrees with the rounds as you swing across a target") {
    Rules r;
    for (const HeightRule rule : {HeightRule::Forgiving, HeightRule::Strict}) {
        r.height_rule = rule;
        World w = you(r);
        const int t = enemy(w, r, 0.0f, 200.0f, 5.0f, 40.0f, 90.0f);
        follow(w, aim_at(w, r, 0, t));
        const float heading = w.bodies[0].heading_deg;
        int agreed = 0;
        int tried = 0;
        for (float off = -8.0f; off <= 8.0f; off += 1.0f) {
            World turned = w;
            turned.bodies[0].heading_deg = wrap_heading(heading + off);
            const bool lit = aim_at(turned, r, 0, t).on_target;
            agreed += lit == shot_hits(turned, r, t) ? 1 : 0;
            ++tried;
        }
        CAPTURE(height_rule_name(rule));
        CHECK(agreed >= tried - 2); // only at the very edges may they differ
    }
}

TEST_CASE("Beyond its reach, or off to one side, the light stays out") {
    const Rules r;
    World w = you(r);
    const int far = enemy(w, r, 0.0f, 900.0f, 0.0f, 0.0f);
    AimSolution s = aim_at(w, r, 0, far);
    CHECK_FALSE(s.lead);
    CHECK_FALSE(s.on_target);
    const int close = enemy(w, r, 60.0f, 150.0f, 0.0f, 0.0f);
    CHECK_FALSE(aim_at(w, r, 0, close).on_target);
}
