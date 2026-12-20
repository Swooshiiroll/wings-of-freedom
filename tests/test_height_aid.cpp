#include "core/height_aid.hpp"

#include <cstddef>
#include <vector>

#include "core/flight.hpp"
#include "core/mp_screens.hpp"
#include "core/radar.hpp"
#include "core/targeting.hpp"
#include "core/targets.hpp"
#include "core/weapons.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// You, a P-12E heading north at 120 u/s, at (5000, 5000) and 200 u. Its first gun reaches about
// 400 u.
World you(const Rules& r) {
    World w;
    Body b = new_plane(r, PlaneId::P12E, 5000.0f, 5000.0f, 0.0f);
    b.z = 200.0f;
    b.speed_u_s = 120.0f;
    w.bodies.push_back(b);
    return w;
}

// A plane flown by an AI pilot `north` u ahead of you and `up` u above, heading north at 100 u/s:
// an enemy, or your escort with `friendly`. Returns its body.
int flier(World& w, const Rules& r, float north, float up, bool friendly = false) {
    Body b = new_plane(r, PlaneId::He51B, w.bodies[0].x, w.bodies[0].y + north, 0.0f);
    b.z = w.bodies[0].z + up;
    b.speed_u_s = 100.0f;
    const int body = static_cast<int>(w.bodies.size());
    Pilot p = new_pilot(body, Style::Turn, Skill{}, w.rng);
    p.friendly = friendly;
    w.pilots.push_back(p);
    w.bodies.push_back(b);
    return body;
}

// A practice drone `north` u ahead of you at height `z`.
Target drone(const World& w, float north, float z) {
    Target t;
    t.kind = TargetKind::Drone;
    t.x = w.bodies[0].x;
    t.y = w.bodies[0].y + north;
    t.z = z;
    t.heading_deg = 90.0f;
    return t;
}

} // namespace

TEST_CASE("The height chevrons turn level inside your Aiming Tolerance's margin (#394)") {
    const WeaponParams weapon;
    CHECK(height_aid_margin_u(weapon, HeightRule::Forgiving) == weapon.band_forgiving_u);
    CHECK(height_aid_margin_u(weapon, HeightRule::Strict) == weapon.band_strict_u);
    CHECK(height_aid_margin_u(weapon, HeightRule::AutoAim) == weapon.autoaim_height_u);
    CHECK(weapon.band_forgiving_u == 10.0f);
    CHECK(weapon.band_strict_u == 3.0f);
    CHECK(weapon.autoaim_height_u == 40.0f);
}

TEST_CASE("The height chevrons mark where you are, up its sides to the ends at full_u apart") {
    // Level: the bars at the middle.
    ChevronPlace m = chevron_place(200.0f, 200.0f, 10.0f, 100.0f);
    CHECK(m.level);
    CHECK(m.share == 0.0f);
    // On the margin's edge, still level; just past it, chevrons just off the middle.
    CHECK(chevron_place(210.0f, 200.0f, 10.0f, 100.0f).level);
    CHECK(chevron_place(190.0f, 200.0f, 10.0f, 100.0f).level);
    m = chevron_place(211.0f, 200.0f, 10.0f, 100.0f);
    CHECK_FALSE(m.level);
    CHECK(m.share == doctest::Approx(0.11f));
    // You 50 u above it: halfway up its sides. It 50 u above you: halfway down.
    CHECK(chevron_place(250.0f, 200.0f, 10.0f, 100.0f).share == doctest::Approx(0.5f));
    CHECK(chevron_place(200.0f, 250.0f, 10.0f, 100.0f).share == doctest::Approx(-0.5f));
    // Way high or low: they stop at the ends.
    CHECK(chevron_place(200.0f, 100.0f, 10.0f, 100.0f).share == doctest::Approx(1.0f));
    CHECK(chevron_place(600.0f, 100.0f, 10.0f, 100.0f).share == 1.0f);
    CHECK(chevron_place(0.0f, 900.0f, 10.0f, 100.0f).share == -1.0f);
    // Tight's 3 u margin: 5 u off isn't level.
    CHECK_FALSE(chevron_place(205.0f, 200.0f, 3.0f, 100.0f).level);
    CHECK(chevron_place(205.0f, 200.0f, 10.0f, 100.0f).level);
}

TEST_CASE("Every plane gets chevrons by its side, near or far (#418); none going down or on you") {
    const Rules r;
    World w = you(r);
    const int near = flier(w, r, 150.0f, 30.0f);
    const int far = flier(w, r, 3000.0f, 0.0f);
    const int falling = flier(w, r, 150.0f, -30.0f);
    w.bodies[static_cast<std::size_t>(falling)].damage.going_down = true;
    const int escort = flier(w, r, 120.0f, 0.0f, true);
    const int home = flier(w, r, 100.0f, 0.0f, true);
    w.pilots.back().leaving = true;

    const int far_escort = flier(w, r, -2500.0f, 80.0f, true);

    const std::vector<int> side = height_aid_sides(w, 0);
    REQUIRE(side.size() == w.bodies.size());
    CHECK(side[0] == kNoArrow); // you
    CHECK(side[static_cast<std::size_t>(near)] == kEnemyArrows);
    CHECK(side[static_cast<std::size_t>(far)] == kEnemyArrows); // out of reach, still marked
    CHECK(side[static_cast<std::size_t>(falling)] == kNoArrow);
    CHECK(side[static_cast<std::size_t>(escort)] == kEscortArrows);
    CHECK(side[static_cast<std::size_t>(far_escort)] == kEscortArrows);
    CHECK(side[static_cast<std::size_t>(home)] == kNoArrow);
    // The far one is out of the gauge's reach: range no longer matters (#418).
    CHECK(lead_on(r, w.bodies[0], w.bodies[static_cast<std::size_t>(near)]).reach);
    CHECK_FALSE(lead_on(r, w.bodies[0], w.bodies[static_cast<std::size_t>(far)]).reach);
}

TEST_CASE("Teammates get their seat's chevrons while flying; an empty or grounded seat none") {
    const Rules r;
    World w = you(r);
    for (int i = 1; i <= 3; ++i) {
        Body b = new_plane(r, PlaneId::P12E, w.bodies[0].x + 40.0f * static_cast<float>(i),
                           w.bodies[0].y - 30.0f, 0.0f);
        b.z = w.bodies[0].z;
        w.bodies.push_back(b);
    }
    w.seats.resize(4);
    w.seats[0].state = SeatState::Flying; // you
    w.seats[1].state = SeatState::Flying;
    w.seats[2].state = SeatState::Empty;
    w.seats[3].state = SeatState::AtBase;
    const int enemy = flier(w, r, 200.0f, 60.0f);

    const std::vector<int> side = height_aid_sides(w, 0);
    CHECK(side[0] == kNoArrow);
    CHECK(side[1] == kPlayerArrows + 1);
    CHECK(side[2] == kNoArrow);
    CHECK(side[3] == kNoArrow);
    CHECK(side[static_cast<std::size_t>(enemy)] == kEnemyArrows);
    // From the teammate's seat, you're theirs to see.
    CHECK(height_aid_sides(w, 1)[0] == kPlayerArrows);
    // A flying teammate far off keeps theirs (#418).
    w.bodies[1].y += 4000.0f;
    CHECK(height_aid_sides(w, 0)[1] == kPlayerArrows + 1);
}

TEST_CASE(
    "Every practice drone gets an enemy's chevrons, near or far (#418); a ground target none") {
    const Rules r;
    const World w = you(r);
    CHECK(drone_aided(drone(w, 150.0f, 140.0f)));
    CHECK(drone_aided(drone(w, 3000.0f, 140.0f)));
    Target ground = drone(w, 150.0f, 0.0f);
    ground.kind = TargetKind::Ground;
    CHECK_FALSE(drone_aided(ground));
}

TEST_CASE("The chevrons are white for a target, red when level (#415); a friend's never red") {
    CHECK(height_aid_colour(kEnemyArrows, false) == kTargetingWhite);
    CHECK(height_aid_colour(kEnemyArrows, true) == kTargetingLevel);
    CHECK(kTargetingLevel == rgb(255, 48, 48));
    CHECK_FALSE(kTargetingLevel == kTargetingGold); // the bracket keeps its amber
    // It stands apart from what's drawn near it (as test_mp_screens checks the player colours).
    CHECK(colour_distance(kTargetingLevel, kTargetingWhite) > 80.0f);
    CHECK(colour_distance(kTargetingLevel, kEscortArrow) > 80.0f);
    CHECK(height_aid_colour(kEscortArrows, false) == kEscortArrow);
    CHECK(height_aid_colour(kEscortArrows, true) == kEscortArrow);
    for (int seat = 0; seat < 8; ++seat) {
        CAPTURE(seat);
        CHECK(height_aid_colour(kPlayerArrows + seat, false) == player_colour(seat));
        CHECK(height_aid_colour(kPlayerArrows + seat, true) == player_colour(seat));
        CHECK(colour_distance(player_colour(seat), kTargetingLevel) > 80.0f);
    }
}

TEST_CASE("lead_on is the targeting gauge's own lead") {
    const Rules r;
    World w = you(r);
    const int e = flier(w, r, 200.0f, 20.0f);
    w.bodies[static_cast<std::size_t>(e)].pitch_deg = 10.0f;
    const AimSolution s = aim_at(w, r, 0, e);
    const Lead l = lead_on(r, w.bodies[0], w.bodies[static_cast<std::size_t>(e)]);
    REQUIRE(s.locked);
    CHECK(s.lead == l.reach);
    CHECK(s.aim_z == doctest::Approx(l.z));
}
