#include "core/weapons.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "core/ai.hpp"
#include "core/base.hpp"
#include "core/fire.hpp"
#include "core/height_aid.hpp"
#include "core/hitbox.hpp"
#include "core/iso.hpp"
#include "core/score.hpp"
#include "core/upgrades.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {
InputCommand fire(bool guns, bool bombs = false, int pitch = 0) {
    InputCommand c;
    c.guns = guns;
    c.cannons = guns; // the whole trigger: machine guns and cannons
    c.heavy = bombs;
    c.pitch = static_cast<std::int8_t>(pitch);
    return c;
}

// The rules with the P-26A's .50 upgrade fitted (a .30 on the left, a .50 on the right), the guns
// these tests are written around.
Rules fifty_rules() {
    Rules r;
    r.planes[0].guns[1] = {Calibre::Heavy, 600.0f, 200, 1.0f, Mount::Fixed};
    return r;
}

// One armed P-26A with the .50 (a .30 on the left, a .50 on the right, 2 x 100 lb bombs), level at
// full throttle (its steady speed, 150 u/s), heading north.
World one_plane(const Rules& r, float z = 100.0f) {
    World w;
    Body b = new_plane(r, PlaneId::P26A, 1440.0f, 2000.0f, 0.0f);
    b.z = z;
    b.speed_u_s = 150.0f;
    b.throttle = 1.0f;
    w.bodies.push_back(b);
    return w;
}

const GunState& gun(const World& w, int g) {
    return w.bodies[0].loadout.guns[static_cast<std::size_t>(g)];
}

Target drone_at(float x, float y, float z) {
    Target t;
    t.kind = TargetKind::Drone;
    t.cx = x;
    t.cy = y;
    t.x = x;
    t.y = y;
    t.z = z;
    return t; // orbit 0: it stays put
}

Target ground_at(float x, float y) {
    Target t;
    t.kind = TargetKind::Ground;
    t.cx = x;
    t.cy = y;
    t.x = x;
    t.y = y;
    return t;
}

void run(World& w, const InputCommand& c, int ticks, const Rules& r) {
    for (int i = 0; i < ticks; ++i) {
        step(w, std::vector<InputCommand>{c}, r);
    }
}

// Steps until something of `kind` happens (or `ticks` run out); the first such event.
bool run_until(World& w, const InputCommand& c, int ticks, const Rules& r, EventKind kind,
               Event& out) {
    for (int i = 0; i < ticks; ++i) {
        step(w, std::vector<InputCommand>{c}, r);
        for (const Event& e : w.events) {
            if (e.kind == kind) {
                out = e;
                return true;
            }
        }
    }
    return false;
}

// Fires one round from a level plane at a still drone straight ahead, `dz` above or below.
int hits_on_drone_ahead(HeightRule rule, float dz, float side = 0.0f) {
    Rules r = fifty_rules();
    r.height_rule = rule;
    World w = one_plane(r);
    w.targets.push_back(drone_at(1440.0f + side, 2150.0f, 100.0f + dz));
    run(w, fire(true), 1, r);
    run(w, fire(false), 50, r);
    return w.targets[0].hits;
}
} // namespace

TEST_CASE("Each gun fires at its real rate: the P-26A's .30 at ~1,000 and .50 at ~600 a minute") {
    const Rules r = fifty_rules();
    World w = one_plane(r);
    run(w, fire(true), 1, r);
    REQUIRE(w.rounds.size() == 2u); // both guns open fire at once
    CHECK(w.rounds[0].x < 1440.0f); // the .30 on the left
    CHECK(w.rounds[0].damage == doctest::Approx(3.5f));
    CHECK(w.rounds[1].x > 1440.0f); // the .50 on the right
    CHECK(w.rounds[1].damage == doctest::Approx(6.0f));
    run(w, fire(true), 6 * kTicksPerSecond - 1, r);
    CHECK(gun(w, 0).fired == doctest::Approx(100.0).epsilon(0.02)); // 6 s at 1,000 a minute
    CHECK(gun(w, 1).fired == doctest::Approx(60.0).epsilon(0.03));  // 6 s at 600 a minute
    CHECK(gun(w, 0).rounds == 500 - gun(w, 0).fired);
    CHECK(gun(w, 1).rounds == 200 - gun(w, 1).fired);
}

TEST_CASE("The guns stop when their rounds run out") {
    const Rules r = fifty_rules();
    World w = one_plane(r);
    w.bodies[0].loadout.guns[0].rounds = 3;
    w.bodies[0].loadout.guns[1].rounds = 2;
    run(w, fire(true), 2 * kTicksPerSecond, r);
    CHECK(gun(w, 0).fired == 3);
    CHECK(gun(w, 1).fired == 2);
    CHECK(rounds_left(w.bodies[0], plane_of(r, w.bodies[0]), Calibre::Rifle) == 0);
    CHECK(rounds_left(w.bodies[0], plane_of(r, w.bodies[0]), Calibre::Heavy) == 0);
}

TEST_CASE("The machine guns hit harder: the owner's balance tune (#429)") {
    const WeaponParams p;
    const auto cal = [&p](Calibre c) { return p.calibres[static_cast<std::size_t>(c)]; };
    CHECK(cal(Calibre::Rifle).damage == 3.5f);
    CHECK(cal(Calibre::Heavy).damage == 6.0f);
    // The cannons keep the weight rule's numbers: the 20 mm still out-hits the .50.
    CHECK(cal(Calibre::Cannon20).damage == 8.0f);
    CHECK(cal(Calibre::Cannon57).damage == 23.0f);
    // A fired round carries its calibre's damage.
    const Rules r = fifty_rules();
    World w = one_plane(r);
    run(w, fire(true), 2, r);
    REQUIRE_FALSE(w.rounds.empty());
    for (const Round& round : w.rounds) {
        CHECK((round.damage == 3.5f || round.damage == 6.0f));
    }
}

TEST_CASE("Every 3rd round from each gun is a tracer") {
    const Rules r = fifty_rules();
    World w = one_plane(r);
    run(w, fire(true), 30, r); // none expired yet
    for (const float calibre_damage : {3.5f, 6.0f}) {
        int i = 0;
        for (const Round& round : w.rounds) {
            if (round.damage != calibre_damage) {
                continue;
            }
            CAPTURE(calibre_damage);
            CAPTURE(i);
            CHECK(round.tracer == (i % 3 == 0));
            ++i;
        }
        CHECK(i >= 4);
    }
}

TEST_CASE(
    "A wing gun's tracer is drawn from the banked wing's gun; its round starts as level (#304)") {
    Rules r = fifty_rules();
    r.height_rule = HeightRule::Forgiving; // no auto-aim: nothing bends the rounds
    // Wing guns well out either side, so the offset is easy to see.
    r.planes[0].guns[0].side_u = -5.0f;
    r.planes[0].guns[1].side_u = 5.0f;
    constexpr float kRad = 3.14159265f / 180.0f;
    struct Case {
        float heading;
        float pitch;
        float bank;
    };
    for (const Case c : {Case{0.0f, 0.0f, 0.0f}, Case{0.0f, 0.0f, 90.0f}, Case{0.0f, 0.0f, -90.0f},
                         Case{0.0f, 0.0f, 45.0f}, Case{60.0f, 0.0f, 30.0f},
                         Case{200.0f, 20.0f, -60.0f}, Case{110.0f, -30.0f, 75.0f}}) {
        World w = one_plane(r);
        Body& b = w.bodies[0];
        b.heading_deg = c.heading;
        b.pitch_deg = c.pitch;
        b.bank_deg = c.bank;
        fire_weapons(w, 0, fire(true), r);
        REQUIRE(w.rounds.size() == 2u);
        const float h = c.heading * kRad;
        const float p = c.pitch * kRad;
        const float nx = std::sin(h) * std::cos(p);
        const float ny = std::cos(h) * std::cos(p);
        const float nz = std::sin(p);
        for (std::size_t g = 0; g < 2; ++g) {
            const Round& round = w.rounds[g];
            const float side = r.planes[0].guns[g].side_u;
            CAPTURE(c.heading);
            CAPTURE(c.pitch);
            CAPTURE(c.bank);
            CAPTURE(g);
            // The round starts as if level: the guns' own spacing, side_u straight across the
            // heading, at the plane's height. Banking only changes how the guns are seen.
            const float rx = round.x - b.x - nx * r.weapon.muzzle_u;
            const float ry = round.y - b.y - ny * r.weapon.muzzle_u;
            CHECK(rx == doctest::Approx(std::cos(h) * side).epsilon(0.001));
            CHECK(ry == doctest::Approx(-std::sin(h) * side).epsilon(0.001));
            CHECK(round.z == doctest::Approx(b.z + nz * r.weapon.muzzle_u));
            // Its tracer is drawn from the gun the banked sprite shows: the drawn offset is the
            // gun's, side_u out along the banked wing, at right angles to the nose.
            const float ox = rx + round.drawn_dx_u;
            const float oy = ry + round.drawn_dy_u;
            const float oz = round.lift_u;
            CHECK(std::sqrt(ox * ox + oy * oy + oz * oz) == doctest::Approx(5.0f).epsilon(0.001));
            CHECK(ox * nx + oy * ny + oz * nz == doctest::Approx(0.0f).epsilon(0.001));
            // Right wing down is positive: the right gun drops by sin(bank), the left one rises.
            CHECK(oz ==
                  doctest::Approx(-side * std::sin(c.bank * kRad) * std::cos(p)).epsilon(0.001));
            // Its height is drawn at the model's height scale, as the sprite's gun is.
            CHECK(tracer_lift_px(round) == doctest::Approx(oz * kModelHeightPxPerU));
            // The rounds still fly along the nose.
            const float speed =
                std::sqrt(round.vx * round.vx + round.vy * round.vy + round.vz * round.vz);
            CHECK(round.vx / speed == doctest::Approx(nx).epsilon(0.001));
            CHECK(round.vy / speed == doctest::Approx(ny).epsilon(0.001));
            CHECK(round.vz / speed == doctest::Approx(nz).epsilon(0.001));
        }
    }
    // Level, heading north: straight out either side, at the plane's own height, as before.
    World w = one_plane(r);
    fire_weapons(w, 0, fire(true), r);
    REQUIRE(w.rounds.size() == 2u);
    CHECK(w.rounds[0].x == doctest::Approx(1440.0f - 5.0f));
    CHECK(w.rounds[1].x == doctest::Approx(1440.0f + 5.0f));
    CHECK(w.rounds[0].z == 100.0f);
    CHECK(w.rounds[1].z == 100.0f);
    for (const Round& round : w.rounds) {
        CHECK(round.lift_u == 0.0f);
        CHECK(round.drawn_dx_u == 0.0f);
        CHECK(round.drawn_dy_u == 0.0f);
    }
    // Banked 90° right: the rounds keep their spacing and height exactly as level; the tracers are
    // drawn from the guns the sprite shows, the right one straight below the centre line and
    // the left one above.
    World banked = one_plane(r);
    banked.bodies[0].bank_deg = 90.0f;
    fire_weapons(banked, 0, fire(true), r);
    REQUIRE(banked.rounds.size() == 2u);
    for (std::size_t g = 0; g < 2; ++g) {
        CHECK(banked.rounds[g].x == w.rounds[g].x);
        CHECK(banked.rounds[g].y == w.rounds[g].y);
        CHECK(banked.rounds[g].z == w.rounds[g].z);
        CHECK(banked.rounds[g].x + banked.rounds[g].drawn_dx_u ==
              doctest::Approx(1440.0f).epsilon(0.0001));
    }
    CHECK(banked.rounds[0].lift_u == doctest::Approx(5.0f));
    CHECK(banked.rounds[1].lift_u == doctest::Approx(-5.0f));
}

TEST_CASE("Banked, a wing gun's rounds start and hit exactly as level, even low down (#304)") {
    // 4 u up (200 ft) and banked 60°, the low wing's gun is drawn 4.3 u below the centre line:
    // under the ground, were its round started there. It flies at the plane's height instead.
    Rules r = fifty_rules();
    r.height_rule = HeightRule::Strict;
    r.planes[0].guns[0].side_u = -5.0f;
    r.planes[0].guns[1].side_u = 5.0f;
    World w = one_plane(r, 4.0f);
    w.bodies[0].bank_deg = 60.0f;
    fire_weapons(w, 0, fire(true), r);
    REQUIRE(w.rounds.size() == 2u);
    for (const Round& round : w.rounds) {
        CHECK(round.z == 4.0f);
    }
    CHECK(w.rounds[1].lift_u < -4.0f);
    // A drone dead ahead at the plane's height: guns 5 u out hit it, guns 9 u out pass either
    // side of it (its hit radius is 8 u), banked as level. The spread never changes with the
    // bank, though the banked sprite shows the guns closer in.
    for (const auto& [side, hits] : {std::pair{5.0f, 2}, std::pair{9.0f, 0}}) {
        Rules spread = r;
        spread.planes[0].guns[0].side_u = -side;
        spread.planes[0].guns[1].side_u = side;
        for (const float bank : {0.0f, 30.0f, 60.0f, 90.0f}) {
            World shoot = one_plane(spread);
            shoot.bodies[0].bank_deg = bank;
            shoot.targets.push_back(drone_at(1440.0f, 2150.0f, 100.0f));
            fire_weapons(shoot, 0, fire(true), spread);
            for (int i = 0; i < 50; ++i) {
                move_projectiles(shoot, spread);
            }
            CAPTURE(side);
            CAPTURE(bank);
            CHECK(shoot.targets[0].hits == hits);
        }
    }
}

TEST_CASE("A banked gun's tracer keeps the barrels' spacing its whole flight (#304)") {
    Rules r = fifty_rules();
    r.height_rule = HeightRule::Forgiving;
    r.planes[0].guns[0].side_u = -5.0f;
    r.planes[0].guns[1].side_u = 5.0f;
    World w = one_plane(r);
    w.bodies[0].bank_deg = 60.0f;
    fire_weapons(w, 0, fire(true), r);
    REQUIRE(w.rounds.size() == 2u);
    const Round left = w.rounds[0];
    const Round right = w.rounds[1];
    REQUIRE(right.lift_u < -4.0f);     // the low wing's gun, drawn below the centre line
    REQUIRE(right.drawn_dx_u < -2.0f); // and seen closer in, across the ground
    // Owner, 2026-12-09: "Keep the barrels' spacing". Every frame of its flight, each streak is
    // offset from its round exactly as its barrel was, so the streaks stay as far apart as the
    // barrels look; the rounds themselves fly on unchanged.
    for (int i = 0; i < 30; ++i) {
        move_projectiles(w, r);
        REQUIRE(w.rounds.size() == 2u);
        for (const auto& [now, then] :
             {std::pair{w.rounds[0], left}, std::pair{w.rounds[1], right}}) {
            CHECK(now.drawn_dx_u == then.drawn_dx_u);
            CHECK(now.drawn_dy_u == then.drawn_dy_u);
            CHECK(now.lift_u == then.lift_u);
            CHECK(now.z == then.z);
        }
    }
}

TEST_CASE(
    "The XF-77 Starling's four wingtip cannons each fire a laser bolt, upper and lower, every one "
    "a tracer") {
    const Rules r;
    World w;
    Body b = new_plane(r, PlaneId::XWing, 1440.0f, 2000.0f, 0.0f);
    b.z = 100.0f;
    w.bodies.push_back(b);
    fire_weapons(w, 0, fire(true), r);
    // Four L-7s, one at each S-foil tip: upper left, upper right, lower left, lower right; a
    // thousand rounds a minute each (one a shot, every shot a tracer) and 200 rounds apiece.
    REQUIRE(w.rounds.size() == 4u);
    constexpr std::array<float, 4> kSide{-14.4f, 14.4f, -14.4f, 14.4f};
    constexpr std::array<float, 4> kHeight{2.70f, 2.70f, -2.70f, -2.70f};
    for (std::size_t g = 0; g < 4; ++g) {
        CAPTURE(g);
        const Round& round = w.rounds[g];
        const GunSpec& spec = plane_type(PlaneId::XWing).guns[g];
        CHECK(round.gun == g);
        CHECK(round.tracer);
        CHECK(round.damage == doctest::Approx(8.0f)); // the 20 mm calibre's
        CHECK(laser_round(w, round));
        // The bolt starts as level, at the plane's height, out across the wing; it is drawn from
        // the cannon's own height too (looks only, as the banked guns' offsets are).
        CHECK(round.x - b.x == doctest::Approx(kSide[g]));
        CHECK(round.y - b.y == doctest::Approx(r.weapon.muzzle_u));
        CHECK(round.z == doctest::Approx(b.z));
        CHECK(round.lift_u == doctest::Approx(kHeight[g]));
        CHECK(tracer_lift_px(round) == doctest::Approx(kHeight[g] * kModelHeightPxPerU));
        CHECK(round.drawn_dx_u == doctest::Approx(0.0f));
        CHECK(round.drawn_dy_u == doctest::Approx(0.0f));
        CHECK(spec.side_u == doctest::Approx(kSide[g]));
        CHECK(spec.height_u == doctest::Approx(kHeight[g]));
        CHECK(spec.rounds == 200);
        CHECK(w.bodies[0].loadout.guns[g].rounds == 199);
    }
    // Banked 90° right, the upper and lower guns turn with the plane: the left wing's two are
    // drawn up and the right wing's two down, the upper guns shifted right (the plane's top now
    // faces right) and the lower ones left. The rounds still fly at the plane's centre height.
    World rolled;
    Body r0 = new_plane(r, PlaneId::XWing, 1440.0f, 2000.0f, 0.0f);
    r0.z = 100.0f;
    r0.bank_deg = 90.0f;
    rolled.bodies.push_back(r0);
    fire_weapons(rolled, 0, fire(true), r);
    REQUIRE(rolled.rounds.size() == 4u);
    constexpr std::array<float, 4> kDrawX{2.70f, 2.70f, -2.70f, -2.70f};
    constexpr std::array<float, 4> kDrawZ{14.4f, -14.4f, 14.4f, -14.4f};
    for (std::size_t g = 0; g < 4; ++g) {
        CAPTURE(g);
        const Round& round = rolled.rounds[g];
        CHECK(round.x + round.drawn_dx_u == doctest::Approx(r0.x + kDrawX[g]));
        CHECK(round.y + round.drawn_dy_u == doctest::Approx(r0.y + r.weapon.muzzle_u));
        CHECK(round.z + round.lift_u == doctest::Approx(r0.z + kDrawZ[g]));
        CHECK(round.z == doctest::Approx(r0.z));
    }
    // Every round from the XF-77 Starling's slots is a laser; another plane's isn't.
    World other;
    other.bodies.push_back(new_plane(r, PlaneId::P26A, 1440.0f, 2000.0f, 0.0f));
    fire_weapons(other, 0, fire(true), r);
    REQUIRE_FALSE(other.rounds.empty());
    for (const Round& round : other.rounds) {
        CHECK_FALSE(laser_round(other, round));
    }
}

TEST_CASE("Rounds fly along the nose at their calibre's speed plus the plane's, for its life") {
    Rules r = fifty_rules();
    World w = one_plane(r);
    w.bodies[0].pitch_deg = 20.0f;
    run(w, fire(true, false, 127), 1, r); // S held, so the nose stays up
    REQUIRE(w.rounds.size() == 2u);
    for (std::size_t i = 0; i < 2; ++i) {
        const Round& round = w.rounds[i];
        const CalibreParams& cal = r.weapon.calibres[i == 0 ? 0 : 1];
        const float speed =
            std::sqrt(round.vx * round.vx + round.vy * round.vy + round.vz * round.vz);
        CHECK(speed == doctest::Approx(cal.speed_u_s + w.bodies[0].speed_u_s).epsilon(0.01));
        CHECK(
            round.vz / speed ==
            doctest::Approx(std::sin(w.bodies[0].pitch_deg * 3.14159265f / 180.0f)).epsilon(0.01));
    }
    run(w, fire(false), 44, r);
    CHECK(w.rounds.size() == 2u);
    run(w, fire(false), 6, r); // the .30 (0.8 s) has gone; the .50 (0.9 s) flies on
    REQUIRE(w.rounds.size() == 1u);
    CHECK(w.rounds[0].damage == doctest::Approx(6.0f));
    run(w, fire(false), 6, r);
    CHECK(w.rounds.empty());
}

TEST_CASE("Forgiving band: hits within 10 u of the target's height, not beyond") {
    CHECK(hits_on_drone_ahead(HeightRule::Forgiving, 8.0f) > 0);
    CHECK(hits_on_drone_ahead(HeightRule::Forgiving, -8.0f) > 0);
    CHECK(hits_on_drone_ahead(HeightRule::Forgiving, 12.0f) == 0);
}

TEST_CASE("Strict: only within 3 u") {
    CHECK(hits_on_drone_ahead(HeightRule::Strict, 2.0f) > 0);
    CHECK(hits_on_drone_ahead(HeightRule::Strict, 5.0f) == 0);
}

TEST_CASE("Auto-aim angles rounds toward a target near the nose and near your height") {
    CHECK(hits_on_drone_ahead(HeightRule::AutoAim, 30.0f) > 0);
    CHECK(hits_on_drone_ahead(HeightRule::AutoAim, -30.0f) > 0);
    CHECK(hits_on_drone_ahead(HeightRule::AutoAim, 50.0f) == 0); // outside the height window
    CHECK(hits_on_drone_ahead(HeightRule::Forgiving, 30.0f) == 0);

    Rules r = fifty_rules();
    r.height_rule = HeightRule::AutoAim;
    World inside = one_plane(r);
    inside.targets.push_back(drone_at(1440.0f + 150.0f * std::tan(0.15f), 2150.0f, 130.0f)); // ~9°
    run(inside, fire(true), 1, r);
    CHECK(inside.rounds[0].vz > 0.0f);
    World outside = one_plane(r);
    outside.targets.push_back(
        drone_at(1440.0f + 150.0f * std::tan(0.35f), 2150.0f, 130.0f)); // ~20°
    run(outside, fire(true), 1, r);
    CHECK(outside.rounds[0].vz == doctest::Approx(0.0f));
}

TEST_CASE("A fast round can't skip past a small target between ticks") {
    Rules r = fifty_rules();
    r.weapon.hit_radius_u = 0.5f; // far less than the 8.5 u a round moves each tick
    World w = one_plane(r);
    w.targets.push_back(drone_at(1440.0f - 1.0f, 2150.0f, 100.0f));
    run(w, fire(true), 1, r);
    run(w, fire(false), 50, r);
    CHECK(w.targets[0].hits == 1);
}

TEST_CASE("A plane's own rounds never hit it, but they hit other planes") {
    const Rules r = fifty_rules();
    World w = one_plane(r);
    Body other = w.bodies[0];
    other.y = 2150.0f;
    other.speed_u_s = 0.0f; // hanging still for the test
    other.throttle = 0.0f;
    w.bodies.push_back(other);
    Event hit;
    REQUIRE(run_until(w, fire(true), 20, r, EventKind::RoundHitPlane, hit));
    CHECK(hit.who == 1);
    CHECK(hit.by == 0);
    CHECK((hit.damage == doctest::Approx(3.5f) || hit.damage == doctest::Approx(6.0f)));
    // The hit names the gun it came from, for its sound (#408): the .30 is slot 0, the .50 slot 1.
    CHECK(hit.gun == (hit.damage == doctest::Approx(3.5f) ? 0 : 1));
}

TEST_CASE("Each round carries the gun slot it came from, for its sound (#408)") {
    const Rules r = fifty_rules();
    World w = one_plane(r);
    run(w, fire(true), 1, r);
    REQUIRE(w.rounds.size() == 2u);
    CHECK(w.rounds[0].gun == 0); // the .30
    CHECK(w.rounds[1].gun == 1); // the .50
    run(w, fire(true), 30, r);
    for (const Round& round : w.rounds) {
        CHECK(round.gun == (round.damage == doctest::Approx(3.5f) ? 0 : 1));
    }
}

TEST_CASE("Every stock and fitted gun names a real gun, for its sound (#408)") {
    // The guns' sound ids (design/sound_guns.md, The gun types), one each.
    std::vector<std::string> ids;
    for (int t = 0; t < kGunTypes; ++t) {
        const std::string id = gun_type_id(static_cast<GunType>(t));
        CHECK(id != "?");
        CHECK(std::find(ids.begin(), ids.end(), id) == ids.end());
        ids.push_back(id);
    }
    CHECK(std::string(gun_type_id(GunType::Browning303)) == "browning-303");
    CHECK(std::string(gun_type_id(GunType::Mg151_20)) == "mg151-20");
    CHECK(std::string(gun_type_id(GunType::M61a2)) == "m61a2");
    // Spot checks against the spec's Who carries which.
    const PlaneType& p26 = plane_type(PlaneId::P26A);
    CHECK(p26.guns[0].type == GunType::Browning30);
    CHECK(p26.guns[0].synced); // through the propeller
    const PlaneType& spit = plane_type(PlaneId::Spitfire1);
    CHECK(spit.guns[0].type == GunType::Browning303);
    CHECK_FALSE(spit.guns[0].synced); // in the wings
    const PlaneType& gladiator = plane_type(PlaneId::Gladiator1);
    CHECK(gladiator.guns[0].type == GunType::Vickers303);
    CHECK(gladiator.guns[2].type == GunType::Lewis303);
    const PlaneType& he111 = plane_type(PlaneId::He111B2);
    CHECK(he111.guns[1].type == GunType::Mg15); // a gunner's
    CHECK(plane_type(PlaneId::F22A).guns[0].type == GunType::M61a2);
    // A gun's type matches its calibre: rifle-calibre guns fire Rifle rounds, and so on.
    const auto calibre_of = [](GunType t) {
        switch (t) {
        case GunType::Browning50:
        case GunType::Mg131:
        case GunType::Ho103:
        case GunType::Type3_13:
            return Calibre::Heavy;
        case GunType::MgFf:
        case GunType::Mg151_20:
        case GunType::HispanoII:
        case GunType::HispanoV:
        case GunType::AnM2_20:
        case GunType::M61a2:
        case GunType::XWingLaser:
        case GunType::Type99_2:
        case GunType::Ho5:
        case GunType::Ho3:
            return Calibre::Cannon20;
        case GunType::Madsen23:
            return Calibre::Cannon23;
        case GunType::Mk108:
            return Calibre::Cannon30;
        case GunType::Mk101:
            return Calibre::Cannon30L;
        case GunType::Bk37:
            return Calibre::Cannon37;
        case GunType::VickersS:
            return Calibre::Cannon40;
        case GunType::Molins57:
            return Calibre::Cannon57;
        default:
            return Calibre::Rifle;
        }
    };
    for (int p = 0; p < kPlaneTypes; ++p) {
        const PlaneType& t = plane_type(static_cast<PlaneId>(p));
        for (int g = 0; g < t.gun_count; ++g) {
            const GunSpec& s = t.guns[static_cast<std::size_t>(g)];
            CAPTURE(t.id);
            CAPTURE(g);
            CHECK(calibre_of(s.type) == s.calibre);
            CHECK((!s.synced || s.mount == Mount::Fixed)); // only a pilot's gun is synchronised
        }
    }
}

TEST_CASE("Rounds that reach the ground make impacts, and strafe ground targets near them") {
    const Rules r = fifty_rules();
    World miss = one_plane(r, 30.0f);
    miss.bodies[0].pitch_deg = -30.0f;
    Event impact;
    REQUIRE(run_until(miss, fire(true, false, -127), 30, r, EventKind::RoundGround, impact));

    World strafe = one_plane(r, 30.0f);
    strafe.bodies[0].pitch_deg = -30.0f;
    strafe.targets.push_back(ground_at(impact.x + 5.0f, impact.y + 5.0f));
    run(strafe, fire(true, false, -127), 12, r);
    CHECK(strafe.targets[0].hits >= 1);
}

TEST_CASE("A bomb falls from the plane's height and speed: from 120 u at 150 u/s, ~245 u ahead") {
    const Rules r = fifty_rules();
    World w = one_plane(r, 120.0f);
    run(w, fire(false, true), 1, r);
    const float released_at = w.bodies[0].y;
    CHECK(w.bodies[0].loadout.bombs == 1); // the P-26A carries two
    Event blast;
    REQUIRE(run_until(w, fire(false), 300, r, EventKind::Blast, blast));
    CHECK(blast.y - released_at == doctest::Approx(245.0f).epsilon(0.02));
    CHECK(blast.x == doctest::Approx(1440.0f));
}

TEST_CASE("Holding X ripples the bombs, one every 0.3 s") {
    const Rules r = fifty_rules();
    World w = one_plane(r, 200.0f);
    run(w, fire(false, true), 1, r);
    CHECK(w.bodies[0].loadout.bombs == 1); // the P-26A carries two
    run(w, fire(false, true), 17, r);
    CHECK(w.bodies[0].loadout.bombs == 1);
    run(w, fire(false, true), 1, r);
    CHECK(w.bodies[0].loadout.bombs == 0);
    // Letting go and pressing again quickly doesn't drop two at once.
    World tap = one_plane(r, 200.0f);
    run(tap, fire(false, true), 1, r);
    run(tap, fire(false), 3, r);
    run(tap, fire(false, true), 1, r);
    CHECK(tap.bodies[0].loadout.bombs == 1);
}

TEST_CASE("A 100 lb bomb's blast falls from 40 at the centre to 0 at 20 u; others by weight") {
    const WeaponParams p;
    const Blast hundred = blast_of(100.0f, p);
    CHECK(hundred.radius_u == doctest::Approx(20.0f));
    CHECK(blast_damage_at(hundred, 0.0f) == doctest::Approx(40.0f));
    CHECK(blast_damage_at(hundred, 10.0f) == doctest::Approx(20.0f));
    CHECK(blast_damage_at(hundred, 20.0f) == doctest::Approx(0.0f));
    CHECK(blast_damage_at(hundred, 35.0f) == doctest::Approx(0.0f));
    // design/planes.md, Bombs by weight.
    CHECK(blast_of(22.05f, p).radius_u == doctest::Approx(12.1f).epsilon(0.01)); // 10 kg
    CHECK(blast_of(22.05f, p).damage == doctest::Approx(24.2f).epsilon(0.01));
    CHECK(blast_of(500.0f, p).radius_u == doctest::Approx(34.2f).epsilon(0.01));
    CHECK(blast_of(551.0f, p).damage == doctest::Approx(70.7f).epsilon(0.01)); // 250 kg
}

TEST_CASE("Your own blast hurts, but the landing bonus ignores it") {
    const Rules r = fifty_rules();
    World low = one_plane(r, 10.0f);
    run(low, fire(false, true), 1, r);
    Event caught;
    REQUIRE(run_until(low, fire(false), 120, r, EventKind::BlastHitPlane, caught));
    Body& b = low.bodies[0];
    const DamageParams& d = plane_of(r, b).damage;
    CHECK(damage_share(b, d) > 0.0f); // really hurt
    CHECK(bonus_share(b, d) == doctest::Approx(0.0f));
    CHECK(tier_of(bonus_share(b, d)) == DamageTier::Untouchable);
    // Anyone else's hit counts as before.
    apply_hit(b, Part::Fuselage, 5.0f, d);
    CHECK(bonus_share(b, d) > 0.0f);
    CHECK(tier_of(bonus_share(b, d)) == DamageTier::Scratch);
}

TEST_CASE("Bombing from low catches your own plane; from higher it doesn't") {
    const Rules r = fifty_rules();
    World low = one_plane(r, 10.0f);
    run(low, fire(false, true), 1, r);
    Event caught;
    REQUIRE(run_until(low, fire(false), 120, r, EventKind::BlastHitPlane, caught));
    CHECK(caught.who == 0);
    CHECK(caught.by == 0);
    CHECK(caught.damage == doctest::Approx(20.0f).epsilon(0.15));

    World high = one_plane(r, 25.0f);
    run(high, fire(false, true), 1, r);
    Event none;
    CHECK_FALSE(run_until(high, fire(false), 120, r, EventKind::BlastHitPlane, none));
}

TEST_CASE(
    "The bomb marker predicts exactly where the bomb lands, and the blast hits targets there") {
    const Rules r = fifty_rules();
    World w = one_plane(r, 120.0f);
    run(w, fire(false, true), 1, r);
    // The bomb left this tick, with the plane as it is now.
    const GroundSpot spot = bomb_impact(w.bodies[0], r.weapon, r.flight);
    w.targets.push_back(ground_at(spot.x + 15.0f, spot.y));
    w.targets.push_back(drone_at(spot.x, spot.y, 12.0f));
    w.targets.push_back(ground_at(spot.x + 60.0f, spot.y)); // too far
    Event blast;
    REQUIRE(run_until(w, fire(false), 300, r, EventKind::Blast, blast));
    CHECK(blast.x == doctest::Approx(spot.x).epsilon(1e-5));
    CHECK(blast.y == doctest::Approx(spot.y).epsilon(1e-5));
    CHECK(w.targets[0].hits == 1);
    CHECK(w.targets[1].hits == 1);
    CHECK(w.targets[2].hits == 0);
}

TEST_CASE("C keeps bombs selected: there's nothing else to switch to yet") {
    const Rules r = fifty_rules();
    World w = one_plane(r);
    InputCommand c;
    c.switch_heavy = true;
    run(w, c, 1, r);
    CHECK(w.bodies[0].loadout.heavy == Heavy::Bombs);
}

TEST_CASE("The same commands give exactly the same rounds, bombs and hits") {
    Rules r = fifty_rules();
    r.height_rule = HeightRule::AutoAim;
    World a = one_plane(r);
    World b = one_plane(r);
    a.targets = practice_targets(r.targets);
    b.targets = practice_targets(r.targets);
    for (int i = 0; i < 400; ++i) {
        InputCommand c = fire(i % 50 < 30, i % 90 == 0, i % 70 < 20 ? 127 : -40);
        c.turn = static_cast<std::int8_t>(i % 120 < 60 ? 60 : -60);
        step(a, std::vector<InputCommand>{c}, r);
        step(b, std::vector<InputCommand>{c}, r);
        REQUIRE(a.events == b.events);
    }
    CHECK(a.bodies == b.bodies);
    CHECK(a.rounds == b.rounds);
    CHECK(a.bombs == b.bombs);
    CHECK(a.targets == b.targets);
}

TEST_CASE("Height rules have names for the option and the command line") {
    HeightRule h = HeightRule::Forgiving;
    CHECK(parse_height_rule("tight", h));
    CHECK(h == HeightRule::Strict);
    h = HeightRule::AutoAim;
    CHECK(parse_height_rule("loose", h));
    CHECK(h == HeightRule::Forgiving);
    CHECK(parse_height_rule("strict", h)); // the old names still read (#361)
    CHECK(h == HeightRule::Strict);
    CHECK(parse_height_rule("forgiving", h));
    CHECK(h == HeightRule::Forgiving);
    CHECK(parse_height_rule("auto", h));
    CHECK(h == HeightRule::AutoAim);
    CHECK_FALSE(parse_height_rule("sometimes", h));
    CHECK(std::string(height_rule_name(HeightRule::Forgiving)) == "loose");
    CHECK(std::string(height_rule_name(HeightRule::Strict)) == "tight");
}

TEST_CASE("A bomb leaves with the plane's real up or down speed; a round keeps the nose angle") {
    const Rules r = fifty_rules();
    World w = one_plane(r, 300.0f);
    w.bodies[0].pitch_deg = -30.0f;
    run(w, fire(true, true, -127), 1, r); // diving, guns and a bomb
    REQUIRE(w.bombs.size() == 1u);
    REQUIRE_FALSE(w.rounds.empty());
    const Body& b = w.bodies[0];
    const float nose_z = std::sin(b.pitch_deg * 3.14159265f / 180.0f);
    // The plane loses height at a third of speed x sin(pitch), and so does the bomb (give or take
    // the tick's gravity).
    CHECK(w.bombs[0].vz ==
          doctest::Approx(nose_z * b.speed_u_s * r.flight.height_share).epsilon(0.1));
    const Round& round = w.rounds[0];
    const float speed = std::sqrt(round.vx * round.vx + round.vy * round.vy + round.vz * round.vz);
    CHECK(round.vz / speed == doctest::Approx(nose_z).epsilon(0.02));
}

TEST_CASE("Your rounds follow your aim rule, an AI pilot's the enemy's") {
    // A drone 6 u (300 ft) above the line of fire: Forgiving hits it, Strict doesn't.
    for (const bool ai : {false, true}) {
        Rules r = fifty_rules();
        r.height_rule = HeightRule::Strict;
        World w = one_plane(r); // the enemy's rule: the game rules' default, Loose (Forgiving)
        if (ai) {
            Pilot p;
            p.body = 0;
            w.pilots.push_back(p);
        }
        w.targets.push_back(drone_at(1440.0f, 2150.0f, 106.0f));
        fire_weapons(w, 0, fire(true), r);
        for (int i = 0; i < 50; ++i) {
            move_projectiles(w, r);
        }
        CAPTURE(ai);
        CHECK((w.targets[0].hits > 0) == ai);
    }
}

TEST_CASE("Player Aiming Tolerance: the host's rule for every player's rounds, or their own") {
    // The same drone 6 u above the line of fire: Loose (Forgiving) hits it, Tight (Strict) doesn't.
    // The seat's own choice is the opposite of the rule each time, so only the rule can decide.
    struct Case {
        PlayerAim rule;
        HeightRule own;
        bool hits;
    };
    for (const Case c : {Case{PlayerAim::Loose, HeightRule::Strict, true},
                         Case{PlayerAim::Tight, HeightRule::Forgiving, false},
                         Case{PlayerAim::User, HeightRule::Forgiving, true},
                         Case{PlayerAim::User, HeightRule::Strict, false}}) {
        Rules r = fifty_rules();
        r.height_rule = HeightRule::AutoAim; // singleplayer's own: not a seat's
        World w = one_plane(r);
        w.seats.resize(1); // a network game's seat 0, flying body 0
        w.seats[0].state = SeatState::Flying;
        w.seats[0].aim = c.own;
        w.match.rules.player_aim = c.rule;
        w.targets.push_back(drone_at(1440.0f, 2150.0f, 106.0f));
        fire_weapons(w, 0, fire(true), r);
        for (int i = 0; i < 50; ++i) {
            move_projectiles(w, r);
        }
        CAPTURE(static_cast<int>(c.rule));
        CAPTURE(static_cast<int>(c.own));
        CHECK((w.targets[0].hits > 0) == c.hits);
        // The level bars beside it say the same (#441): red only when a round would hit.
        const float margin = height_aid_margin_u(r.weapon, your_height_rule(w, c.own));
        CHECK(chevron_place(w.bodies[0].z, w.targets[0].z, margin, 100.0f).level == c.hits);
    }
}

TEST_CASE("Your gauge goes by the rule your rounds do: the host's, or your own (#441)") {
    World w = one_plane(fifty_rules());
    for (const HeightRule own : {HeightRule::Forgiving, HeightRule::Strict, HeightRule::AutoAim}) {
        CAPTURE(static_cast<int>(own));
        // Singleplayer has no seats, and no Player Aiming Tolerance.
        w.seats.clear();
        w.match.rules.player_aim = PlayerAim::Tight;
        CHECK(your_height_rule(w, own) == own);
        // A multiplayer battle: the game's rule, or under User your own.
        w.seats.resize(1);
        CHECK(your_height_rule(w, own) == HeightRule::Strict);
        w.match.rules.player_aim = PlayerAim::Loose;
        CHECK(your_height_rule(w, own) == HeightRule::Forgiving);
        w.match.rules.player_aim = PlayerAim::None;
        CHECK(your_height_rule(w, own) == HeightRule::AutoAim);
        w.match.rules.player_aim = PlayerAim::User;
        CHECK(your_height_rule(w, own) == own);
    }
}

TEST_CASE("The wings are part of the target; a round out to one side strikes that wing") {
    const Rules r;
    Body b = new_plane(r, PlaneId::P26A, 1000.0f, 1000.0f, 0.0f); // heading north
    const WingShape& w = wing_shape(plane_type(b.type).model);
    CHECK(w.span > r.weapon.hit_radius_u); // the tips reach past the body
    const auto shot = [&](float offset) {  // flying north, `offset` east of the middle
        return plane_hit(b, r.weapon, 1000.0f + offset, 980.0f, 1000.0f + offset, 1020.0f);
    };
    REQUIRE(shot(0.5f));
    CHECK(shot(0.5f)->strike.zone == Zone::Body); // along the body: by the odds
    REQUIRE(shot(6.0f));
    CHECK(shot(6.0f)->strike.zone == Zone::Wing);
    CHECK(shot(6.0f)->strike.right);
    REQUIRE(shot(-(w.span - 0.5f))); // out by the tip, where the body alone missed
    CHECK(shot(-(w.span - 0.5f))->strike.zone == Zone::Wing);
    CHECK_FALSE(shot(-(w.span - 0.5f))->strike.right);
    CHECK_FALSE(shot(w.span + 1.0f));
    b.damage.left_wing = 0.0f; // gone: nothing out there to hit
    CHECK_FALSE(shot(-(w.span - 0.5f)));
    b.damage.left_wing = 40.0f;
    b.heading_deg = 90.0f; // turned: the wings now run north and south
    CHECK_FALSE(shot(w.span - 0.5f));
    const auto across = plane_hit(b, r.weapon, 980.0f, 1000.0f - (w.span - 0.5f), 1020.0f,
                                  1000.0f - (w.span - 0.5f));
    REQUIRE(across);
    CHECK(across->strike.zone == Zone::Wing);
    CHECK(across->strike.right); // south of an east-bound plane is its right
}

TEST_CASE("A twin's nacelle out on the wing takes the engine hit") {
    const Rules r;
    const Body b = new_plane(r, PlaneId::He111B2, 1000.0f, 1000.0f, 0.0f);
    const WingShape& w = wing_shape(plane_type(b.type).model);
    REQUIRE(w.engine_out > 0.0f);
    const float nacelle = (w.engine_in + w.engine_out) * 0.5f;
    const auto shot = [&](float offset) {
        return plane_hit(b, r.weapon, 1000.0f + offset, 970.0f, 1000.0f + offset, 1030.0f);
    };
    REQUIRE(shot(-nacelle));
    CHECK(shot(-nacelle)->strike.zone == Zone::Engine);
    CHECK_FALSE(shot(-nacelle)->strike.right);
    REQUIRE(shot(nacelle));
    CHECK(shot(nacelle)->strike.zone == Zone::Engine);
    CHECK(shot(nacelle)->strike.right);
    REQUIRE(shot(w.span - 1.0f));
    CHECK(shot(w.span - 1.0f)->strike.zone == Zone::Wing);
    CHECK(shot(w.span - 1.0f)->strike.right);
}

TEST_CASE("A round fired at a wingtip hits and damages that wing") {
    Rules r = fifty_rules();
    r.planes[0].damage.wing = {100, 0, 0}; // no misses
    World w = one_plane(r);
    Body other = w.bodies[0];
    const WingShape& shape = wing_shape(plane_type(other.type).model);
    other.x += shape.span - 0.5f; // its left tip is on your line of fire
    other.y = 2150.0f;
    other.speed_u_s = 0.0f;
    other.throttle = 0.0f;
    other.x = w.bodies[0].x + shape.span - 0.5f;
    w.bodies.push_back(other);
    Event hit;
    REQUIRE(run_until(w, fire(true), 20, r, EventKind::RoundHitPlane, hit));
    CHECK(hit.who == 1);
    CHECK(static_cast<Part>(hit.part) == Part::LeftWing);
    CHECK(w.bodies[1].damage.left_wing < r.damage.wing_hp);
}

TEST_CASE("From a side, a fighter is hit where the round crosses it: engine, pilot, tail") {
    const Rules r;
    for (const PlaneId id :
         {PlaneId::P12E,       PlaneId::P26A,       PlaneId::P36A,        PlaneId::Ar65E,
          PlaneId::He51B,      PlaneId::Bf109B,     PlaneId::Fury1,       PlaneId::Gauntlet2,
          PlaneId::Gladiator1, PlaneId::Hurricane1, PlaneId::Spitfire1,   PlaneId::Bf109E3,
          PlaneId::Bf109F4,    PlaneId::Fw190A3,    PlaneId::Ju87D,       PlaneId::P40B,
          PlaneId::P40E,       PlaneId::F4F4,       PlaneId::Hurricane2c, PlaneId::Spitfire5b,
          PlaneId::A2N3,       PlaneId::Ki10,       PlaneId::A5M4,        PlaneId::Ki27b,
          PlaneId::A6M2,       PlaneId::Ki43,       PlaneId::Ki44,        PlaneId::Ki61,
          PlaneId::A6M5,       PlaneId::Ki84,       PlaneId::N1K2}) {
        CAPTURE(plane_type(id).name);
        const Body b = new_plane(r, id, 1000.0f, 1000.0f, 0.0f); // heading north
        const BodyShape& s = body_shape(plane_type(id).model);
        REQUIRE_FALSE(s.engine.empty());
        REQUIRE_FALSE(s.cockpit.empty());
        // A point behind both the tail cone's start and the pilot (a biplane's sits over it).
        float aft = s.tail_front;
        for (const Stretch& c : s.cockpit) {
            aft = std::min(aft, c.back);
        }
        // Flying west across the body, `v` ahead of its middle.
        const auto zone = [&](float v) {
            const auto hit = plane_hit(b, r.weapon, 1030.0f, 1000.0f + v, 970.0f, 1000.0f + v);
            REQUIRE(hit);
            return hit->strike.zone;
        };
        CHECK(zone(s.nose - 0.3f) == Zone::Nose);
        CHECK(zone((s.cockpit.back().back + s.cockpit.back().front) * 0.5f) == Zone::Cockpit);
        CHECK(zone(aft - 0.5f) == Zone::Rear);
        CHECK(zone(s.rear + 0.3f) == Zone::Rear);
        CHECK_FALSE(plane_hit(b, r.weapon, 1030.0f, 1000.0f + s.nose + 8.0f, 970.0f,
                              1000.0f + s.nose + 8.0f));
    }
}

TEST_CASE("From a side, a twin's near engine is in the way while that wing stands") {
    const Rules r;
    // A bomber, the Bf 110C twin fighter (#246) and Japan's Ki-45.
    for (const PlaneId id : {PlaneId::He111B2, PlaneId::Bf110C, PlaneId::Ki45}) {
        CAPTURE(plane_type(id).name);
        Body b = new_plane(r, id, 1000.0f, 1000.0f, 0.0f);
        const BodyShape& s = body_shape(plane_type(b.type).model);
        const float v = (s.nacelle.back + s.nacelle.front) * 0.5f;
        const auto from_east = [&] {
            return plane_hit(b, r.weapon, 1060.0f, 1000.0f + v, 940.0f, 1000.0f + v);
        };
        REQUIRE(from_east());
        CHECK(from_east()->strike.zone == Zone::Engine);
        CHECK(from_east()->strike.right);
        b.damage.right_wing = 0.0f; // its engine went with it
        REQUIRE(from_east());
        CHECK(from_east()->strike.zone != Zone::Engine);
    }
}

TEST_CASE("A stern chase spread across a fighter finds its engine and tail") {
    const Rules r;
    const Body b = new_plane(r, PlaneId::P26A, 1000.0f, 1000.0f, 0.0f);
    const DamageParams& d = plane_of(r, b).damage;
    const float span = wing_shape(plane_type(b.type).model).span;
    Rng rng(5);
    std::array<float, kParts> share{};
    constexpr int kRounds = 20000;
    for (int i = 0; i < kRounds; ++i) {
        const float u = span * (static_cast<float>(i % 1000) / 499.5f - 1.0f);
        const auto hit = plane_hit(b, r.weapon, 1000.0f + u, 960.0f, 1000.0f + u, 1040.0f);
        REQUIRE(hit);
        const Part p = strike_part(b, hit->strike, HitFrom::Behind, d, rng);
        share[static_cast<std::size_t>(p)] += 100.0f / kRounds;
    }
    const auto at = [&share](Part p) { return share[static_cast<std::size_t>(p)]; };
    CHECK(at(Part::Engine) > 17.0f);
    CHECK(at(Part::Engine) < 23.0f);
    CHECK(at(Part::Tail) > 6.0f);
    CHECK(at(Part::Tail) < 11.0f);
    MESSAGE("engine " << at(Part::Engine) << " tail " << at(Part::Tail) << " fuselage "
                      << at(Part::Fuselage) << " pilot " << at(Part::Cockpit) << " wings "
                      << at(Part::LeftWing) + at(Part::RightWing));
}

TEST_CASE("The developer keys damage one part, a quarter at a time") {
    const Rules r;
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P26A, 1000.0f, 1000.0f, 0.0f));
    Body& b = w.bodies[0];
    debug_damage(w, 0, Part::LeftWing, r);
    CHECK(b.damage.left_wing == doctest::Approx(30.0f));
    CHECK(b.damage.right_wing == doctest::Approx(40.0f));
    CHECK(b.damage.engine == doctest::Approx(40.0f));
    REQUIRE(w.events.size() == 1u);
    CHECK(static_cast<Part>(w.events[0].part) == Part::LeftWing);
    debug_damage(w, 0, Part::Tail, r);
    CHECK(b.damage.tail == doctest::Approx(22.5f));
    debug_damage(w, 0, Part::Cockpit, r);
    CHECK(b.damage.wounds == 1);
    // Three presses on the engine leave a quarter, which is enough to set it alight (by chance;
    // sure here).
    for (int i = 0; i < 3; ++i) {
        debug_damage(w, 0, Part::Engine, r);
    }
    CHECK(b.damage.engine == doctest::Approx(10.0f));
    DamageParams sure = plane_of(r, b).damage;
    sure.fire.first_chance = 1.0f;
    CHECK(update_fire(b, sure, false, 1000.0f, w.rng, kTickSeconds) == FireChange::Caught);
    // Four destroy a part.
    for (int i = 0; i < 3; ++i) {
        debug_damage(w, 0, Part::LeftWing, r);
    }
    CHECK(b.damage.left_wing == doctest::Approx(0.0f));
    CHECK(b.damage.going_down);
}

TEST_CASE(
    "Enemy planes have weaker engines; yours and your escort's don't, and tails are tougher") {
    const Rules r;
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P26A, 1000.0f, 1000.0f, 0.0f));
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, skill_of(r.ai, 1), 1200.0f, 1200.0f, 200.0f,
                  180.0f);
    const auto engine = [&](const Body& b) {
        CHECK(b.damage.engine == doctest::Approx(plane_of(r, b).damage.engine_hp));
        return b.damage.engine;
    };
    CHECK(engine(w.bodies[0]) == doctest::Approx(40.0f));
    CHECK(engine(w.bodies[1]) == doctest::Approx(25.0f));
    CHECK(w.bodies[1].damage.tail == doctest::Approx(30.0f));
    spawn_raid(w, r, PlaneId::He111B2, 2, {}, skill_of(r.ai, 1), 1500.0f, 1500.0f, 200.0f, 180.0f);
    CHECK(engine(w.bodies[2]) == doctest::Approx(37.5f));
    CHECK(w.bodies[2].damage.engine2 == doctest::Approx(37.5f));
    CHECK(w.bodies[2].damage.tail == doctest::Approx(60.0f));
    // Your escort, called from base.
    w.base.closed_s = 60.0f;
    REQUIRE(call_sos(w, r));
    for (int i = 0; i < 60 * 40 && w.base.escort_in_s >= 0.0f; ++i) {
        base_tick(w, r, kTickSeconds);
    }
    REQUIRE(escorts_flying(w) > 0);
    CHECK_FALSE(w.bodies.back().enemy);
    CHECK(engine(w.bodies.back()) == doctest::Approx(40.0f));
}

TEST_CASE("The 40 mm hits harder than the 20 mm and flies slower; the IID's aiming guns fire only "
          "tracer") {
    // Owner, 2026-12-05: about 18 a hit, from the 3 lb shot; a slow round, hard to hit a plane
    // with.
    const WeaponParams p;
    const auto& c40 = p.calibres[static_cast<std::size_t>(Calibre::Cannon40)];
    const auto& c20 = p.calibres[static_cast<std::size_t>(Calibre::Cannon20)];
    CHECK(c40.damage == doctest::Approx(18.0f));
    CHECK(c40.damage > c20.damage);
    CHECK(c40.speed_u_s < c20.speed_u_s);
    // Every round from a tracer gun is a tracer; from any other, one in tracer_every.
    Rules r;
    r.fits = {Fit{PlaneId::Hurricane2c, outfit_with(FitPart::Guns, 2)}}; // the IID's guns
    r.rederive();
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::Hurricane2c, 1000.0f, 1000.0f, 0.0f, 0));
    run(w, fire(true), kTicksPerSecond, r);
    int browning = 0;
    int tracers = 0;
    int big = 0;
    for (const Round& round : w.rounds) {
        const bool rifle = round.damage == doctest::Approx(r.weapon.calibres[0].damage);
        browning += rifle ? 1 : 0;
        tracers += rifle && round.tracer ? 1 : 0;
        big += round.damage == doctest::Approx(c40.damage) ? 1 : 0;
    }
    CHECK(browning > 0);
    CHECK(tracers == browning);
    CHECK(big > 0);
}

TEST_CASE("The new calibres (#265): their hits, speeds and names, as approved") {
    const WeaponParams p;
    const auto cal = [&p](Calibre c) { return p.calibres[static_cast<std::size_t>(c)]; };
    CHECK(cal(Calibre::Cannon23).damage == doctest::Approx(9.0f));
    CHECK(cal(Calibre::Cannon30).damage == doctest::Approx(13.0f)); // the MK 108's mine shell
    CHECK(cal(Calibre::Cannon30L).damage == doctest::Approx(11.0f));
    CHECK(cal(Calibre::Cannon37).damage == doctest::Approx(14.0f));
    CHECK(cal(Calibre::Cannon57).damage == doctest::Approx(23.0f));
    // The MK 108 is the slow 30 mm, the MK 101 the fast one; the MK 108's round lives longer.
    CHECK(cal(Calibre::Cannon30).speed_u_s < cal(Calibre::Cannon30L).speed_u_s);
    CHECK(cal(Calibre::Cannon30).life_s == doctest::Approx(1.0f));
    // The slow-firing 37 and 57 mm fire nothing but tracer; the rest one in tracer_every.
    CHECK(cal(Calibre::Cannon37).all_tracers);
    CHECK(cal(Calibre::Cannon57).all_tracers);
    CHECK_FALSE(cal(Calibre::Cannon30).all_tracers);
    CHECK(std::string(calibre_name(Calibre::Cannon23)) == "23mm");
    CHECK(std::string(calibre_name(Calibre::Cannon30)) == "30mm");
    CHECK(std::string(calibre_name(Calibre::Cannon30L)) == "30mm"); // both 30 mm read alike
    CHECK(std::string(calibre_name(Calibre::Cannon37)) == "37mm");
    CHECK(std::string(calibre_name(Calibre::Cannon57)) == "57mm");
}

TEST_CASE("A 57 mm fires every round as a tracer, at its own damage") {
    Rules r;
    r.planes[0].guns[0] = {Calibre::Cannon57, 55.0f, 25, 0.0f, Mount::Fixed};
    r.planes[0].gun_count = 1;
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P26A, 1000.0f, 1000.0f, 0.0f, 0));
    // At 55 a minute a round lives shorter than the gap between rounds: look at every tick.
    int seen = 0;
    for (int tick = 0; tick < 3 * kTicksPerSecond; ++tick) {
        run(w, fire(true), 1, r);
        for (const Round& round : w.rounds) {
            CHECK(round.tracer);
            CHECK(round.damage == doctest::Approx(23.0f));
            ++seen;
        }
    }
    CHECK(seen > 0);
    // Three rounds left the gun in 3 s, so rounds after the first (always a tracer) were tracers
    // too.
    CHECK(w.bodies[0].loadout.guns[0].rounds <= 22);
}

TEST_CASE("A falling bomb is drawn between ticks, as the planes are (#324)") {
    const Rules r;
    World w;
    Bomb m;
    m.x = 1000.0f;
    m.y = 2000.0f;
    m.z = 500.0f; // 25,000 ft
    m.vx = 200.0f;
    m.vy = -60.0f;
    m.vz = -30.0f;
    w.bombs.push_back(m);
    move_projectiles(w, r);
    REQUIRE(w.bombs.size() == 1u);
    const Bomb& now = w.bombs[0];
    REQUIRE(now.x > m.x); // it moved

    // At the tick itself it's where the simulation has it...
    CHECK(bomb_between(now, 1.0f) == now);
    // ...a tick back, where it was...
    const Bomb before = bomb_between(now, 0.0f);
    CHECK(before.x == doctest::Approx(m.x));
    CHECK(before.y == doctest::Approx(m.y));
    CHECK(before.z == doctest::Approx(m.z));
    // ...and halfway, halfway along its fall, still heading the same way and as heavy.
    const Bomb half = bomb_between(now, 0.5f);
    CHECK(half.x == doctest::Approx((m.x + now.x) * 0.5f));
    CHECK(half.y == doctest::Approx((m.y + now.y) * 0.5f));
    CHECK(half.z == doctest::Approx((m.z + now.z) * 0.5f));
    CHECK(half.vx == now.vx);
    CHECK(half.vz == now.vz);
    CHECK(half.radius_u == now.radius_u);
    CHECK(half.owner == now.owner);
    // Out of range is the nearest end.
    CHECK(bomb_between(now, 2.0f) == now);
    CHECK(bomb_between(now, -1.0f).x == doctest::Approx(m.x));
}

TEST_CASE("A round in flight is drawn between ticks, as the planes are (#324)") {
    const Rules r;
    World w;
    Round m;
    m.x = 1000.0f;
    m.y = 2000.0f;
    m.z = 300.0f;
    m.vx = 120.0f; // east, south and climbing: every axis moves
    m.vy = -300.0f;
    m.vz = 45.0f;
    m.life_s = 1.0f;
    m.tracer = true;
    m.damage = 2.5f;
    w.rounds.push_back(m);
    move_projectiles(w, r);
    REQUIRE(w.rounds.size() == 1u);
    const Round& now = w.rounds[0];
    REQUIRE(now.x > m.x); // it moved

    // At the tick itself it's where the simulation has it...
    CHECK(round_between(now, 1.0f) == now);
    // ...a tick back, where it was...
    const Round before = round_between(now, 0.0f);
    CHECK(before.x == doctest::Approx(m.x));
    CHECK(before.y == doctest::Approx(m.y));
    CHECK(before.z == doctest::Approx(m.z));
    // ...and halfway, halfway along, the same round.
    const Round half = round_between(now, 0.5f);
    CHECK(half.x == doctest::Approx((m.x + now.x) * 0.5f));
    CHECK(half.y == doctest::Approx((m.y + now.y) * 0.5f));
    CHECK(half.z == doctest::Approx((m.z + now.z) * 0.5f));
    CHECK(half.vx == now.vx);
    CHECK(half.vz == now.vz);
    CHECK(half.tracer == now.tracer);
    CHECK(half.life_s == now.life_s);
    CHECK(half.damage == now.damage);
    CHECK(half.owner == now.owner);
    // Out of range is the nearest end.
    CHECK(round_between(now, 2.0f) == now);
    CHECK(round_between(now, -1.0f).z == doctest::Approx(m.z));
}

TEST_CASE("A new tracer is never drawn behind where it was fired from (#324)") {
    const Rules r = fifty_rules();
    World w = one_plane(r);   // level, heading north
    run(w, fire(true), 1, r); // fired and moved in the one tick, as every round is
    REQUIRE(w.rounds.size() == 2u);
    const Round& now = w.rounds[0];
    const Body& b = w.bodies[0];
    // A tick back it's at the muzzle it left this tick (9 u ahead of the plane), not behind it.
    const Round before = round_between(now, 0.0f);
    CHECK(std::abs(before.y - (b.y + r.weapon.muzzle_u)) < 0.01f);
    CHECK(before.y < now.y);
}

TEST_CASE("Japan's fighters name their real guns, and which fire through the propeller") {
    struct Row {
        PlaneId plane;
        std::vector<std::pair<GunType, bool>> guns; // the type, and synced
    };
    const std::pair vickers{GunType::Vickers303, true};
    const std::pair type89{GunType::Type89, true};
    const std::pair ho103_wing{GunType::Ho103, false};
    const std::pair ho103_nose{GunType::Ho103, true};
    const std::pair type99_1{GunType::MgFf, false};
    const std::pair type99_2{GunType::Type99_2, false};
    const std::pair ho5{GunType::Ho5, false};
    for (const Row& row :
         {Row{PlaneId::A2N3, {vickers, vickers}}, Row{PlaneId::Ki10, {type89, type89}},
          Row{PlaneId::A5M4, {vickers, vickers}}, Row{PlaneId::Ki27b, {type89, type89}},
          Row{PlaneId::A6M2, {type99_1, type99_1, vickers, vickers}},
          Row{PlaneId::Ki43, {ho103_nose, type89}},
          Row{PlaneId::Ki45,
              {ho103_wing, ho103_wing, {GunType::Ho3, false}, {GunType::Mg15, false}}},
          Row{PlaneId::Ki44, {ho103_wing, ho103_wing, type89, type89}},
          Row{PlaneId::Ki61, {ho103_wing, ho103_wing, ho103_nose, ho103_nose}},
          Row{PlaneId::A6M5, {type99_2, type99_2, vickers, vickers}},
          Row{PlaneId::Ki84, {ho5, ho5, ho103_nose, ho103_nose}},
          Row{PlaneId::N1K2, {type99_2, type99_2, type99_2, type99_2}}}) {
        const PlaneType& t = plane_type(row.plane);
        CAPTURE(std::string(t.id));
        REQUIRE(static_cast<std::size_t>(t.gun_count) == row.guns.size());
        for (std::size_t g = 0; g < row.guns.size(); ++g) {
            CAPTURE(g);
            CHECK(t.guns[g].type == row.guns[g].first);
            CHECK(t.guns[g].synced == row.guns[g].second);
        }
    }
    // And their gun upgrades: the entry each fit changes.
    struct Fit {
        PlaneId plane;
        int step;
        std::size_t gun;
        GunType type;
        bool synced;
    };
    for (const Fit& f : {Fit{PlaneId::A2N3, 1, 2, GunType::Vickers303, false},
                         Fit{PlaneId::Ki10, 1, 2, GunType::Type89, false},
                         Fit{PlaneId::A5M4, 2, 0, GunType::MgFf, false},
                         Fit{PlaneId::Ki27b, 1, 0, GunType::Ho103, true},
                         Fit{PlaneId::Ki43, 2, 0, GunType::Ho5, true},
                         Fit{PlaneId::Ki45, 1, 0, GunType::Ho5, false},
                         Fit{PlaneId::Ki45, 1, 2, GunType::Ho3, false},
                         Fit{PlaneId::Ki44, 1, 2, GunType::Ho103, true},
                         Fit{PlaneId::Ki61, 1, 0, GunType::Mg151_20, false},
                         Fit{PlaneId::A6M5, 2, 2, GunType::Type3_13, true},
                         Fit{PlaneId::A6M5, 3, 2, GunType::Type3_13, false},
                         Fit{PlaneId::Ki84, 1, 2, GunType::Ho5, true},
                         Fit{PlaneId::N1K2, 1, 0, GunType::Type99_2, false},
                         Fit{PlaneId::N1K2, 1, 2, GunType::Type3_13, true}}) {
        const PlaneType t = fitted_type(f.plane, outfit_with(FitPart::Guns, f.step));
        CAPTURE(std::string(t.id));
        CAPTURE(f.step);
        CHECK(t.guns[f.gun].type == f.type);
        CHECK(t.guns[f.gun].synced == f.synced);
    }
}
