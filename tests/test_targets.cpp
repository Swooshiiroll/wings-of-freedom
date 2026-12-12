#include "core/targets.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

TEST_CASE("The practice layout has 4 drones at 40, 90, 140 and 200 u, and 8 ground targets") {
    const auto targets = practice_targets(TargetParams{});
    int drones = 0;
    int ground = 0;
    for (const Target& t : targets) {
        if (t.kind == TargetKind::Drone) {
            ++drones;
            CHECK(t.orbit_u > 0.0f);
        } else {
            ++ground;
            CHECK(t.z == doctest::Approx(0.0f));
        }
    }
    CHECK(drones == 4);
    CHECK(ground == 8);
    CHECK(targets[0].z == doctest::Approx(40.0f));
    CHECK(targets[3].z == doctest::Approx(200.0f));
}

TEST_CASE("Drones keep to their orbits and heights, flying along them") {
    const TargetParams p;
    auto targets = practice_targets(p);
    const Target start = targets[1];
    for (int i = 0; i < 600; ++i) {
        move_targets(targets, p, 1.0f / 60.0f);
    }
    const Target& d = targets[1];
    CHECK(std::hypot(d.x - d.cx, d.y - d.cy) == doctest::Approx(d.orbit_u).epsilon(0.001));
    CHECK(d.z == doctest::Approx(start.z));
    // 10 s at 70 u/s round a 220 u orbit is 700 u of arc: about 182 degrees.
    float moved = std::fabs(d.angle_deg - start.angle_deg);
    moved = moved > 180.0f ? 360.0f - moved : moved;
    CHECK(moved == doctest::Approx(177.7f).epsilon(0.02));
    // Ground targets don't move.
    CHECK(targets[5].x == doctest::Approx(targets[5].cx));
}

TEST_CASE("A drone is drawn between ticks, on its orbit, as the planes are") {
    const TargetParams p;
    const float tick = 1.0f / 60.0f;
    for (const std::size_t i : {std::size_t{0}, std::size_t{1}}) { // clockwise and anticlockwise
        auto targets = practice_targets(p);
        move_targets(targets, p, tick * 10.0f); // somewhere along
        const Target last = targets[i];
        move_targets(targets, p, tick);
        const Target& now = targets[i];

        CHECK(target_between(now, p, 1.0f) == now);
        // A tick back is where it was, heading the way it was.
        const Target before = target_between(now, p, 0.0f);
        CHECK(before.x == doctest::Approx(last.x).epsilon(0.0001));
        CHECK(before.y == doctest::Approx(last.y).epsilon(0.0001));
        CHECK(before.heading_deg == doctest::Approx(last.heading_deg).epsilon(0.0001));
        // Halfway, it's still on the circle, between the two, at its height.
        const Target half = target_between(now, p, 0.5f);
        CHECK(std::hypot(half.x - half.cx, half.y - half.cy) ==
              doctest::Approx(half.orbit_u).epsilon(0.0001));
        CHECK(std::hypot(half.x - last.x, half.y - last.y) ==
              doctest::Approx(std::hypot(now.x - half.x, now.y - half.y)).epsilon(0.01));
        CHECK(half.z == now.z);
        CHECK(half.hits == now.hits);
        CHECK(target_between(now, p, 3.0f) == now);
    }
    // On a tight orbit a tick's turn is wide (6.7 degrees), so the arc stands well clear of the
    // straight line between the ticks (its middle is 0.017 u inside the circle): it follows the
    // arc.
    std::vector<Target> tight(1);
    tight[0].kind = TargetKind::Drone;
    tight[0].orbit_u = 10.0f;
    tight[0].angle_deg = 30.0f;
    tight[0].z = 50.0f;
    move_targets(tight, p, 0.0f); // placed on its orbit
    const Target was = tight[0];
    move_targets(tight, p, tick);
    const Target mid = target_between(tight[0], p, 0.5f);
    CHECK(std::abs(std::hypot(mid.x, mid.y) - 10.0f) < 0.0005f);
    CHECK(std::hypot(mid.x - was.x, mid.y - was.y) ==
          doctest::Approx(std::hypot(tight[0].x - mid.x, tight[0].y - mid.y)).epsilon(0.001));
    // A ground target stays put.
    const auto targets = practice_targets(p);
    CHECK(target_between(targets[5], p, 0.0f) == targets[5]);
}

TEST_CASE("A hit counts up and restarts the flash timer") {
    const TargetParams p;
    auto targets = practice_targets(p);
    hit_target(targets[0]);
    hit_target(targets[0]);
    CHECK(targets[0].hits == 2);
    CHECK(targets[0].since_hit_s == doctest::Approx(0.0f));
    move_targets(targets, p, 0.5f);
    CHECK(targets[0].since_hit_s == doctest::Approx(0.5f));
}
