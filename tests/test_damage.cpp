#include "core/damage.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/waves.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {
World with_plane(const Rules& r, float z = 150.0f) {
    World w;
    Body b = new_plane(r, PlaneId::P26A, 1440.0f, 2400.0f, 0.0f);
    b.z = z;
    b.speed_u_s = 150.0f;
    b.throttle = 1.0f;
    w.bodies.push_back(b);
    return w;
}

void run(World& w, const InputCommand& c, int ticks, const Rules& r) {
    for (int i = 0; i < ticks; ++i) {
        step(w, std::vector<InputCommand>{c, c}, r);
    }
}

InputCommand turning() {
    InputCommand c;
    c.turn = 127;
    return c;
}

// HP plus the pilot's damage: everything a hit can take away.
float everything(const Body& b) {
    return total_hp(b) - b.damage.pilot;
}
} // namespace

TEST_CASE("Stages: OK above 75%, WARNING to 50%, DANGER to 25%, CRITICAL below, then destroyed") {
    CHECK(stage_of(40.0f, 40.0f) == Stage::Ok);
    CHECK(stage_of(30.4f, 40.0f) == Stage::Ok);
    CHECK(stage_of(30.0f, 40.0f) == Stage::Warning);
    CHECK(stage_of(20.0f, 40.0f) == Stage::Danger);
    CHECK(stage_of(10.4f, 40.0f) == Stage::Danger);
    CHECK(stage_of(10.0f, 40.0f) == Stage::Critical);
    CHECK(stage_of(0.5f, 40.0f) == Stage::Critical);
    CHECK(stage_of(0.0f, 40.0f) == Stage::Destroyed);
    CHECK(pilot_stage(0, 3) == Stage::Ok);
    CHECK(pilot_stage(1, 3) == Stage::Warning);
    CHECK(pilot_stage(2, 3) == Stage::Critical);
    CHECK(pilot_stage(3, 3) == Stage::Destroyed);
}

TEST_CASE("A damaged engine lowers the top speed: at half HP, about 80% (120 u/s)") {
    Rules r;
    World w = with_plane(r);
    w.bodies[0].damage.engine = 20.0f;
    run(w, turning(), 90 * kTicksPerSecond, r); // circling, so it stays over the map
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    CHECK(w.bodies[0].speed_u_s == doctest::Approx(120.0f).epsilon(0.025));
}

TEST_CASE("A destroyed engine stops, and the plane glides") {
    const Rules r;
    World w = with_plane(r);
    apply_hit(w.bodies[0], Part::Engine, 40.0f, r.damage);
    CHECK_FALSE(w.bodies[0].engine_on);
    CHECK(part_stage(w.bodies[0], Part::Engine, r.damage) == Stage::Destroyed);
    run(w, turning(), 10 * kTicksPerSecond, r);
    CHECK(w.bodies[0].z < 150.0f);
    CHECK_FALSE(w.bodies[0].engine_on);
}

TEST_CASE("Damaged wings slow the turn, to 60% at 1 HP, and the weaker wing sets it") {
    const DamageParams d;
    Body b;
    repair(b, d);
    b.damage.left_wing = 1.0f;
    CHECK(handling_of(b, d).turn_share == doctest::Approx(0.61f).epsilon(0.001));
    b.damage.left_wing = 20.0f;
    b.damage.right_wing = 30.0f;
    CHECK(handling_of(b, d).turn_share == doctest::Approx(0.8f));
    b.damage.left_wing = 40.0f;
    b.damage.right_wing = 40.0f;
    CHECK(handling_of(b, d).turn_share == doctest::Approx(1.0f));
    CHECK(handling_of(b, d).top_speed_share == doctest::Approx(1.0f));
    CHECK(handling_of(b, d).leak_per_s == doctest::Approx(0.0f));
}

TEST_CASE("A damaged fuselage leaks, up to a full tank in 60 s at 1 HP") {
    const DamageParams d;
    Body b;
    repair(b, d);
    b.damage.fuselage = 1.0f;
    CHECK(1.0f / handling_of(b, d).leak_per_s == doctest::Approx(61.0f).epsilon(0.01));
    b.damage.fuselage = 30.0f;
    CHECK(handling_of(b, d).leak_per_s == doctest::Approx(0.5f / 60.0f));

    // In flight it drains the tank much faster than the engine alone.
    Rules r;
    World leaky = with_plane(r);
    World sound = with_plane(r);
    leaky.bodies[0].damage.fuselage = 1.0f;
    run(leaky, turning(), 30 * kTicksPerSecond, r);
    run(sound, turning(), 30 * kTicksPerSecond, r);
    CHECK(sound.bodies[0].fuel - leaky.bodies[0].fuel ==
          doctest::Approx(30.0f / 61.0f).epsilon(0.03));
}

TEST_CASE("A destroyed fuselage loses all the fuel; then the tail takes the hits, and losing it is "
          "going down") {
    const DamageParams d;
    Body b;
    repair(b, d);
    b.fuel = 0.8f;
    apply_hit(b, Part::Fuselage, 55.0f, d);
    CHECK(b.fuel == doctest::Approx(0.8f));
    apply_hit(b, Part::Fuselage, 10.0f, d); // 5 over: to the tail
    CHECK(b.damage.fuselage == doctest::Approx(0.0f));
    CHECK(b.fuel == doctest::Approx(0.0f));
    CHECK_FALSE(b.engine_on);
    CHECK(b.damage.tail == doctest::Approx(25.0f));
    CHECK_FALSE(b.damage.going_down);
    Rng rng(1);
    // Fuselage hits now go to the tail.
    CHECK(strike_part(b, {Zone::Middle, false}, HitFrom::Left, d, rng) == Part::Tail);
    CHECK(burst_part(b, d, rng) != Part::Fuselage);
    apply_hit(b, Part::Fuselage, 25.0f, d);
    CHECK(b.damage.tail == doctest::Approx(0.0f));
    CHECK(b.damage.going_down);
    CHECK(b.damage.cause == Outcome::ShotDown);
    CHECK((missing_parts(b) & part_bit(Part::Tail)) != 0u);
}

TEST_CASE("A lost wing: the plane dives and rolls toward it, controls dead, and ends shot down") {
    const Rules r;
    World a = with_plane(r, 300.0f);
    apply_hit(a.bodies[0], Part::LeftWing, 40.0f, r.damage);
    CHECK(a.bodies[0].damage.going_down);
    CHECK(a.bodies[0].damage.fall == Fall::Wing);
    CHECK(a.bodies[0].damage.spin < 0.0f); // toward the lost wing
    CHECK(missing_parts(a.bodies[0]) == part_bit(Part::LeftWing));
    World b = a;
    // The controls do nothing now: whatever's pressed, it falls the same way.
    InputCommand pull;
    pull.pitch = 127;
    pull.turn = 127;
    pull.guns = true;
    run(a, InputCommand{}, 20, r);
    run(b, pull, 20, r);
    CHECK(a.bodies[0] == b.bodies[0]);
    CHECK(b.rounds.empty());
    CHECK(a.bodies[0].bank_deg < -60.0f); // the left side dropping
    run(a, InputCommand{}, 2 * kTicksPerSecond, r);
    CHECK(a.bodies[0].pitch_deg == doctest::Approx(r.damage.fall.wing_pitch_deg));
    CHECK(a.bodies[0].heading_deg > 270.0f); // drifting left of north
    run(a, InputCommand{}, 60 * kTicksPerSecond, r);
    CHECK(a.bodies[0].outcome == Outcome::ShotDown);
}

TEST_CASE("A lost tail tumbles end over end and twists, still falling along its course") {
    const Rules r;
    World w = with_plane(r, 300.0f);
    apply_hit(w.bodies[0], Part::Tail, 30.0f, r.damage);
    CHECK(w.bodies[0].damage.fall == Fall::Tail);
    bool under = false; // upside down on the way round
    bool up = false;
    float last_z = w.bodies[0].z;
    const float y0 = w.bodies[0].y;
    for (int i = 0; i < 4 * kTicksPerSecond && w.bodies[0].outcome == Outcome::Flying; ++i) {
        run(w, InputCommand{}, 1, r);
        const Body& b = w.bodies[0];
        under = under || std::abs(b.pitch_deg) > 150.0f;
        up = up || b.pitch_deg > 60.0f;
        if (i > kTicksPerSecond) {
            CHECK(b.z < last_z); // whatever way it faces, it loses height
        }
        last_z = b.z;
    }
    CHECK(under);
    CHECK(up);
    CHECK(w.bodies[0].y > y0); // carried on north, as it was heading
    run(w, InputCommand{}, 60 * kTicksPerSecond, r);
    CHECK(w.bodies[0].outcome == Outcome::ShotDown);
}

TEST_CASE("A killed pilot's plane dives and slowly rolls over") {
    const Rules r;
    World w = with_plane(r, 300.0f);
    apply_hit(w.bodies[0], Part::Cockpit, 15.0f, r.damage);
    CHECK(w.bodies[0].damage.fall == Fall::Pilot);
    run(w, InputCommand{}, kTicksPerSecond, r);
    CHECK(std::abs(w.bodies[0].bank_deg) == doctest::Approx(60.0f).epsilon(0.05));
    CHECK(w.bodies[0].pitch_deg == doctest::Approx(-15.0f).epsilon(0.05));
    run(w, InputCommand{}, 4 * kTicksPerSecond, r);
    CHECK(w.bodies[0].pitch_deg == doctest::Approx(r.damage.fall.pilot_pitch_deg));
    run(w, InputCommand{}, 60 * kTicksPerSecond, r);
    CHECK(w.bodies[0].outcome == Outcome::PilotKilled);
}

TEST_CASE("Your own dead engine only glides; an enemy's sends it slowly over into a crash") {
    const Rules r;
    World w = with_plane(r, 300.0f);
    apply_hit(w.bodies[0], Part::Engine, 40.0f, r.damage);
    run(w, InputCommand{}, kTicksPerSecond, r);
    CHECK_FALSE(w.bodies[0].engine_on);
    CHECK_FALSE(w.bodies[0].damage.going_down);

    World e = with_plane(r, 300.0f);
    Body enemy = new_plane(r, PlaneId::He51B, 1440.0f, 3000.0f, 90.0f);
    enemy.z = 300.0f;
    enemy.speed_u_s = 120.0f;
    e.pilots.push_back(new_pilot(1, Style::Turn, Skill{0.0f, 0.1f}, e.rng));
    e.bodies.push_back(enemy);
    apply_hit(e.bodies[1], Part::Engine, 40.0f, r.damage);
    e.events.clear();
    e.pilots[0].hurt = true; // you hit it
    run(e, InputCommand{}, 1, r);
    CHECK(e.bodies[1].damage.going_down);
    CHECK(e.bodies[1].damage.fall == Fall::Engine);
    CHECK(e.waves.kills == 1); // counted as it starts to fall
    CHECK_FALSE(wave_up(e));
    const float course = e.bodies[1].damage.course_deg;
    run(e, InputCommand{}, 4 * kTicksPerSecond, r);
    CHECK(e.bodies[1].pitch_deg == doctest::Approx(-35.0f).epsilon(0.1)); // halfway over
    CHECK(e.bodies[1].heading_deg == doctest::Approx(course));
    CHECK(std::abs(e.bodies[1].bank_deg) < 1.0f);
    run(e, InputCommand{}, 60 * kTicksPerSecond, r);
    CHECK(e.bodies[1].outcome == Outcome::ShotDown);
}

TEST_CASE("An enemy only out of fuel keeps gliding") {
    const Rules r;
    World w = with_plane(r, 300.0f);
    Body enemy = new_plane(r, PlaneId::He51B, 1440.0f, 3000.0f, 90.0f);
    enemy.z = 300.0f;
    enemy.speed_u_s = 120.0f;
    w.pilots.push_back(new_pilot(1, Style::Turn, Skill{0.0f, 0.1f}, w.rng));
    w.bodies.push_back(enemy);
    apply_hit(w.bodies[1], Part::Fuselage, 60.0f, r.damage); // all the fuel lost, engine sound
    run(w, InputCommand{}, kTicksPerSecond, r);
    CHECK_FALSE(w.bodies[1].engine_on);
    CHECK_FALSE(w.bodies[1].damage.going_down);
}

TEST_CASE("Worse damage takes over a fall; a killed pilot stays killed") {
    const DamageParams d;
    Body b;
    repair(b, d);
    apply_hit(b, Part::Engine, 40.0f, d);
    start_engine_fall(b);
    CHECK(b.damage.fall == Fall::Engine);
    b.heading_deg = 123.0f; // the course was set when the fall began
    apply_hit(b, Part::Cockpit, 15.0f, d);
    CHECK(b.damage.fall == Fall::Pilot);
    CHECK(b.damage.cause == Outcome::PilotKilled);
    CHECK(b.damage.course_deg == doctest::Approx(0.0f));
    apply_hit(b, Part::RightWing, 40.0f, d);
    CHECK(b.damage.fall == Fall::Wing);
    CHECK(b.damage.spin > 0.0f); // toward the lost wing
    CHECK(b.damage.cause == Outcome::PilotKilled);
    apply_hit(b, Part::Tail, 30.0f, d);
    CHECK(b.damage.fall == Fall::Wing); // between wing and tail, the first stays
    Body c;
    repair(c, d);
    apply_hit(c, Part::Tail, 30.0f, d);
    apply_hit(c, Part::LeftWing, 40.0f, d);
    apply_hit(c, Part::Cockpit, 15.0f, d);
    CHECK(c.damage.fall == Fall::Tail);
    CHECK(c.damage.cause == Outcome::ShotDown);
}

TEST_CASE("Every 5 damage on the pilot is a wound, and the third kills") {
    const Rules r;
    World w = with_plane(r, 60.0f);
    Body& b = w.bodies[0];
    apply_hit(b, Part::Cockpit, 4.9f, r.damage);
    CHECK(b.damage.wounds == 0);
    apply_hit(b, Part::Cockpit, 0.2f, r.damage);
    CHECK(b.damage.wounds == 1);
    CHECK(part_stage(b, Part::Cockpit, r.damage) == Stage::Warning);
    apply_hit(b, Part::Cockpit, 5.0f, r.damage);
    CHECK(part_stage(b, Part::Cockpit, r.damage) == Stage::Critical);
    CHECK_FALSE(b.damage.going_down);
    apply_hit(b, Part::Cockpit, 5.0f, r.damage);
    CHECK(b.damage.wounds == 3);
    CHECK(b.damage.going_down);
    run(w, InputCommand{}, 30 * kTicksPerSecond, r);
    CHECK(w.bodies[0].outcome == Outcome::PilotKilled);
}

TEST_CASE("Where a hit comes from, relative to the nose") {
    Body b;
    b.heading_deg = 0.0f;
    CHECK(hit_from(b, 0.0f, 1.0f) == HitFrom::Ahead);
    CHECK(hit_from(b, 0.9f, 1.0f) == HitFrom::Ahead);
    CHECK(hit_from(b, 0.0f, -1.0f) == HitFrom::Behind);
    CHECK(hit_from(b, 1.0f, 0.0f) == HitFrom::Right);
    CHECK(hit_from(b, -1.0f, 0.2f) == HitFrom::Left);
    b.heading_deg = 90.0f;
    CHECK(hit_from(b, 1.0f, 0.0f) == HitFrom::Ahead);
    CHECK(hit_from(b, 0.0f, 1.0f) == HitFrom::Left);
}

namespace {

// The share, in percent, of each part over many strikes.
std::array<float, kParts> shares(const Body& b, HitSpot spot, HitFrom from, const DamageParams& d) {
    Rng rng(42);
    constexpr int kDraws = 20000;
    std::array<float, kParts> out{};
    for (int i = 0; i < kDraws; ++i) {
        out[static_cast<std::size_t>(strike_part(b, spot, from, d, rng))] += 100.0f / kDraws;
    }
    return out;
}

float at(const std::array<float, kParts>& s, Part p) {
    return s[static_cast<std::size_t>(p)];
}

} // namespace

TEST_CASE("Along the body the part is by the odds, which differ from ahead and astern") {
    const DamageParams d;
    Body b;
    repair(b, d);
    const auto astern = shares(b, {Zone::Body, false}, HitFrom::Behind, d);
    CHECK(std::abs(at(astern, Part::Engine) - 20.0f) < 1.5f);
    CHECK(std::abs(at(astern, Part::Cockpit) - 10.0f) < 1.5f);
    CHECK(std::abs(at(astern, Part::Fuselage) - 45.0f) < 1.5f);
    CHECK(std::abs(at(astern, Part::Tail) - 25.0f) < 1.5f);
    const auto ahead = shares(b, {Zone::Body, false}, HitFrom::Ahead, d);
    CHECK(std::abs(at(ahead, Part::Engine) - 60.0f) < 1.5f);
    CHECK(std::abs(at(ahead, Part::Cockpit) - 20.0f) < 1.5f);
    CHECK(std::abs(at(ahead, Part::Fuselage) - 20.0f) < 1.5f);
    CHECK(at(ahead, Part::Tail) == doctest::Approx(0.0f));
}

TEST_CASE("A round out on a wing may miss it for the fuselage or the engine") {
    const DamageParams d;
    Body b;
    repair(b, d);
    for (const bool right : {false, true}) {
        const auto s = shares(b, {Zone::Wing, right}, HitFrom::Behind, d);
        CHECK(std::abs(at(s, right ? Part::RightWing : Part::LeftWing) - 80.0f) < 1.5f);
        CHECK(at(s, right ? Part::LeftWing : Part::RightWing) == doctest::Approx(0.0f));
        CHECK(std::abs(at(s, Part::Fuselage) - 0.0f) < 1.5f);
        CHECK(std::abs(at(s, Part::Engine) - 20.0f) < 1.5f);
    }
}

TEST_CASE("From a side a round hits where it crosses the body") {
    const DamageParams d;
    Body b;
    repair(b, d);
    CHECK(at(shares(b, {Zone::Nose, false}, HitFrom::Left, d), Part::Engine) > 99.0f);
    CHECK(at(shares(b, {Zone::Middle, false}, HitFrom::Left, d), Part::Fuselage) > 99.0f);
    CHECK(at(shares(b, {Zone::Rear, false}, HitFrom::Right, d), Part::Tail) > 99.0f);
    const auto cockpit = shares(b, {Zone::Cockpit, false}, HitFrom::Right, d);
    CHECK(std::abs(at(cockpit, Part::Cockpit) - 60.0f) < 1.5f);
    CHECK(std::abs(at(cockpit, Part::Fuselage) - 40.0f) < 1.5f);
}

TEST_CASE("A blast's pieces land by their own odds") {
    const DamageParams d;
    Body b;
    repair(b, d);
    Rng rng(42);
    constexpr int kDraws = 20000;
    std::array<float, kParts> s{};
    for (int i = 0; i < kDraws; ++i) {
        s[static_cast<std::size_t>(burst_part(b, d, rng))] += 100.0f / kDraws;
    }
    CHECK(std::abs(at(s, Part::Engine) - 15.0f) < 1.5f);
    CHECK(std::abs(at(s, Part::Cockpit) - 10.0f) < 1.5f);
    CHECK(std::abs(at(s, Part::LeftWing) + at(s, Part::RightWing) - 45.0f) < 1.5f);
    CHECK(std::abs(at(s, Part::Fuselage) - 30.0f) < 1.5f);
}

TEST_CASE("Another plane's rounds do their calibre's damage to the parts they hit") {
    Rules r; // the P-26A with its .50 upgrade
    r.planes[0].guns[1] = {Calibre::Heavy, 600.0f, 200, 1.0f, Mount::Fixed};
    World w = with_plane(r, 100.0f);
    Body target = w.bodies[0];
    target.y += 150.0f;
    target.speed_u_s = 150.0f;
    w.bodies.push_back(target);
    const float before = everything(w.bodies[1]);
    InputCommand fire;
    fire.guns = true;
    float dealt = 0.0f;
    for (int i = 0; i < 40; ++i) {
        step(w, std::vector<InputCommand>{fire, InputCommand{}}, r);
        for (const Event& e : w.events) {
            if (e.kind == EventKind::RoundHitPlane) {
                // A .30 does 1, a .50 2.5 (design/planes.md).
                CHECK((e.damage == doctest::Approx(1.0f) || e.damage == doctest::Approx(2.5f)));
                dealt += e.damage;
            }
        }
    }
    const float lost = before - everything(w.bodies[1]);
    CHECK(lost > 0.0f);
    CHECK(lost == doctest::Approx(dealt));
    CHECK(everything(w.bodies[0]) == doctest::Approx(before)); // the shooter is untouched
}

TEST_CASE("Your own low bomb takes about 20 from you") {
    const Rules r;
    World w = with_plane(r, 10.0f);
    const float before = everything(w.bodies[0]);
    InputCommand drop;
    drop.heavy = true;
    step(w, std::vector<InputCommand>{drop}, r);
    for (int i = 0; i < 60; ++i) {
        step(w, std::vector<InputCommand>{InputCommand{}}, r);
    }
    CHECK(before - everything(w.bodies[0]) == doctest::Approx(20.0f).epsilon(0.15));
}

TEST_CASE("Collisions: the weaker plane is destroyed, the other takes what it had left") {
    const Rules r;
    World w = with_plane(r, 100.0f);
    Body other = w.bodies[0];
    other.x += 5.0f;
    other.z += 2.0f;
    other.damage.engine = 0.0f;
    other.damage.left_wing = 10.0f;
    other.damage.right_wing = 10.0f;
    other.damage.fuselage = 20.0f;
    other.damage.tail = 20.0f; // 60 in all
    w.bodies.push_back(other);
    collide(w, r);
    CHECK(w.bodies[1].outcome == Outcome::ShotDown);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    CHECK(total_hp(w.bodies[0]) == doctest::Approx(210.0f - 60.0f));
    CHECK(w.bodies[0].damage.engine == doctest::Approx(28.0f)); // 12 on each part
    REQUIRE(w.events.size() == 1u);
    CHECK(w.events[0].kind == EventKind::Collision);
    CHECK(w.events[0].who == 1);
}

TEST_CASE("Equal planes destroy each other; planes apart in height or across don't touch") {
    const Rules r;
    World same = with_plane(r, 100.0f);
    same.bodies.push_back(same.bodies[0]);
    same.bodies[1].x += 3.0f;
    collide(same, r);
    CHECK(same.bodies[0].outcome == Outcome::ShotDown);
    CHECK(same.bodies[1].outcome == Outcome::ShotDown);

    World high = with_plane(r, 100.0f);
    high.bodies.push_back(high.bodies[0]);
    high.bodies[1].z += 7.0f;
    collide(high, r);
    CHECK(high.bodies[1].outcome == Outcome::Flying);

    World wide = with_plane(r, 100.0f);
    wide.bodies.push_back(wide.bodies[0]);
    wide.bodies[1].x += 15.0f;
    collide(wide, r);
    CHECK(wide.bodies[1].outcome == Outcome::Flying);
}

TEST_CASE("With your collisions off, nothing collides with you, but enemies still do") {
    Rules r;
    r.player_collisions = false;
    World w = with_plane(r, 100.0f);
    // Two enemies on top of each other and of you.
    for (int i = 1; i <= 2; ++i) {
        w.bodies.push_back(w.bodies[0]);
        w.pilots.push_back(new_pilot(i, Style::Turn, Skill{}, w.rng));
    }
    collide(w, r);
    CHECK(w.bodies[0].outcome == Outcome::Flying);
    CHECK(total_hp(w.bodies[0]) == doctest::Approx(210.0f));
    CHECK(w.bodies[1].outcome == Outcome::ShotDown);
    CHECK(w.bodies[2].outcome == Outcome::ShotDown);
    REQUIRE(w.events.size() == 1u);
    // Switched back on, an enemy on you hits again.
    r.player_collisions = true;
    w.bodies[1] = w.bodies[0];
    collide(w, r);
    CHECK(w.bodies[0].outcome == Outcome::ShotDown);
}

TEST_CASE("Repair mends everything and restarts the engine if there's fuel") {
    const DamageParams d;
    Body b;
    repair(b, d);
    apply_hit(b, Part::Engine, 40.0f, d);
    apply_hit(b, Part::RightWing, 40.0f, d);
    b.fuel = 0.5f;
    repair(b, d);
    CHECK(b.engine_on);
    CHECK_FALSE(b.damage.going_down);
    CHECK(total_hp(b) == doctest::Approx(210.0f));
    CHECK(missing_parts(b) == 0u);
}

TEST_CASE("The same commands and seed give exactly the same damage") {
    const Rules r;
    const auto make = [&] {
        World w = with_plane(r, 100.0f);
        Body target = w.bodies[0];
        target.y += 120.0f;
        w.bodies.push_back(target);
        w.rng = Rng(7);
        return w;
    };
    World a = make();
    World b = make();
    InputCommand fire;
    fire.guns = true;
    for (int i = 0; i < 300; ++i) {
        step(a, std::vector<InputCommand>{fire, InputCommand{}}, r);
        step(b, std::vector<InputCommand>{fire, InputCommand{}}, r);
    }
    CHECK(a.bodies == b.bodies);
    CHECK(a.bodies[1].damage != Damage{});
}

TEST_CASE("The message strip can say what brought a plane down") {
    const DamageParams d;
    const auto after = [&d](Part part, float damage) {
        Body b;
        repair(b, d);
        apply_hit(b, part, damage, d);
        start_engine_fall(b);
        return std::string(downed_by(b));
    };
    CHECK(after(Part::Engine, 40.0f) == "ENGINE DESTROYED");
    CHECK(after(Part::LeftWing, 40.0f) == "LEFT WING CUT OFF");
    CHECK(after(Part::RightWing, 40.0f) == "RIGHT WING CUT OFF");
    CHECK(after(Part::Tail, 30.0f) == "TAIL CUT LOOSE");
    CHECK(after(Part::Cockpit, 15.0f) == "PILOT KILLED");
    Body b;
    repair(b, d);
    b.outcome = Outcome::ShotDown; // destroyed without falling: rammed
    CHECK(std::string(downed_by(b)) == "COLLISION");
    b.outcome = Outcome::Crashed;
    CHECK(std::string(downed_by(b)) == "CRASHED");
}

TEST_CASE("Two enemies running into each other are both your kills, equal or not") {
    for (const bool equal : {true, false}) {
        CAPTURE(equal);
        const Rules r;
        World w = with_plane(r, 300.0f);
        Body enemy = new_plane(r, PlaneId::He51B, 2400.0f, 3000.0f, 90.0f);
        enemy.z = 300.0f;
        enemy.speed_u_s = 120.0f;
        for (int i = 1; i <= 2; ++i) {
            w.pilots.push_back(new_pilot(i, Style::Turn, Skill{0.0f, 0.1f}, w.rng));
            w.bodies.push_back(enemy);
        }
        if (!equal) {
            w.bodies[2].damage.fuselage = 10.0f; // the weaker one is destroyed outright
            w.bodies[1].damage.engine = 0.5f;    // and what it had left finishes off the other
            w.bodies[1].damage.left_wing = 1.0f;
        }
        run(w, InputCommand{}, 1, r);
        CHECK(w.waves.kills == 2); // you never touched either
        CHECK(std::count_if(w.events.begin(), w.events.end(),
                            [](const Event& e) { return e.kind == EventKind::EnemyDown; }) == 2);
        run(w, InputCommand{}, kTicksPerSecond, r);
        CHECK(w.waves.kills == 2); // counted once each
    }
}

TEST_CASE("A part's health runs from whole to gone; the pilot's until the killing wound") {
    const DamageParams d;
    Body b;
    repair(b, d);
    CHECK(part_health(b, Part::LeftWing, d) == doctest::Approx(1.0f));
    apply_hit(b, Part::LeftWing, 10.0f, d);
    CHECK(part_health(b, Part::LeftWing, d) == doctest::Approx(0.75f));
    CHECK(part_health(b, Part::Engine2, d) == doctest::Approx(1.0f)); // no second engine
    apply_hit(b, Part::Cockpit, 6.0f, d);
    CHECK(part_health(b, Part::Cockpit, d) == doctest::Approx(1.0f - 6.0f / 15.0f));
    apply_hit(b, Part::Cockpit, 9.0f, d);
    CHECK(part_health(b, Part::Cockpit, d) == 0.0f);
}

TEST_CASE("An engine smokes from a third gone, thicker as it worsens; a holed fuselage leaks") {
    const Rules r;
    Body b = new_plane(r, PlaneId::P26A, 0.0f, 0.0f, 0.0f);
    const DamageParams& d = plane_of(r, b).damage;
    CHECK(smoke_strength(b, Part::Engine, d) == 0.0f);
    b.damage.engine = d.engine_hp * 0.7f;
    CHECK(smoke_strength(b, Part::Engine, d) == 0.0f);
    b.damage.engine = d.engine_hp * 0.6f;
    const float light = smoke_strength(b, Part::Engine, d);
    CHECK(light > 0.0f);
    b.damage.engine = d.engine_hp * 0.2f;
    CHECK(smoke_strength(b, Part::Engine, d) > light);
    b.damage.engine = 0.0f;
    CHECK(smoke_strength(b, Part::Engine, d) == doctest::Approx(1.0f));

    CHECK(leak_strength(b, d) == 0.0f); // whole: nothing
    b.damage.fuselage = d.fuselage_hp - 1.0f;
    const float first = leak_strength(b, d);
    CHECK(first > 0.0f);
    b.damage.fuselage = d.fuselage_hp * 0.2f;
    CHECK(leak_strength(b, d) > first + 0.4f);
    b.fuel = 0.0f;
    CHECK(leak_strength(b, d) == 0.0f); // tank empty
    b.fuel = 0.5f;
    b.damage.fuselage = 0.0f;
    CHECK(leak_strength(b, d) == 0.0f); // fuselage gone
}

TEST_CASE("A ruptured tank is told apart from a dry one, and the crash keeps the reason") {
    const Rules r;
    World w = with_plane(r, 40.0f);
    Body& b = w.bodies[0];
    run(w, turning(), 1, r);
    CHECK(std::string(stop_reason(b)).empty()); // running
    apply_hit(b, Part::Fuselage, 60.0f, r.damage);
    run(w, turning(), 1, r);
    CHECK(std::string(stop_reason(w.bodies[0])) == "FUEL TANK RUPTURED");
    run(w, InputCommand{}, 30 * kTicksPerSecond, r);
    CHECK(w.bodies[0].outcome == Outcome::Crashed);
    CHECK(loss_report(w.bodies[0]) == "CRASHED: FUEL TANK RUPTURED");

    World dry = with_plane(r);
    dry.bodies[0].fuel = 0.0f;
    run(dry, turning(), 1, r);
    CHECK(std::string(stop_reason(dry.bodies[0])) == "OUT OF FUEL");
}

TEST_CASE("The first thing that stopped the engine is the reason, until it runs again") {
    const Rules r;
    World w = with_plane(r);
    apply_hit(w.bodies[0], Part::Engine, 40.0f, r.damage);
    run(w, turning(), 1, r);
    CHECK(std::string(stop_reason(w.bodies[0])) == "ENGINE DESTROYED");
    apply_hit(w.bodies[0], Part::Fuselage, 60.0f, r.damage); // the tank goes afterwards
    run(w, turning(), 1, r);
    CHECK(std::string(stop_reason(w.bodies[0])) == "ENGINE DESTROYED");
    repair(w.bodies[0], r.damage);
    w.bodies[0].fuel = 1.0f;
    w.bodies[0].engine_on = true;
    run(w, turning(), 1, r);
    CHECK(std::string(stop_reason(w.bodies[0])).empty());

    Body burnt;
    repair(burnt, r.damage);
    burnt.damage.burned = true; // the fire took it
    apply_hit(burnt, Part::Engine, 40.0f, r.damage);
    note_engine_stop(burnt);
    CHECK(std::string(stop_reason(burnt)) == "ENGINE BURNED OUT");
}

TEST_CASE("A loss with nothing stopping the engine is reported as before") {
    const Rules r;
    Body b;
    repair(b, r.damage);
    b.outcome = Outcome::Crashed;
    CHECK(loss_report(b) == "CRASHED");
    apply_hit(b, Part::Tail, 30.0f, r.damage);
    note_engine_stop(b); // going down: the fall says why
    CHECK(std::string(stop_reason(b)).empty());
    b.outcome = Outcome::ShotDown;
    CHECK(loss_report(b) == "TAIL CUT LOOSE");
}

TEST_CASE("A collision you survive, which then takes your tail off, reads COLLISION") {
    const Rules r;
    World w = with_plane(r, 100.0f);
    Body other = w.bodies[0];
    other.x += 5.0f;
    other.damage.engine = 25.0f; // an enemy's weaker engine: 195 to your 210
    w.bodies.push_back(other);
    collide(w, r);
    const Body& you = w.bodies[0];
    const Body& them = w.bodies[1];
    CHECK(them.outcome == Outcome::ShotDown);
    CHECK(std::string(loss_report(them)) == "COLLISION");
    REQUIRE(you.damage.going_down);
    CHECK(you.damage.fall == Fall::Tail); // it still tumbles as a lost tail does
    CHECK(std::string(downed_by(you)) == "COLLISION");
    Body ended = you;
    ended.outcome = Outcome::ShotDown;
    CHECK(loss_report(ended) == "COLLISION");
}

TEST_CASE("A collision that only stops the engine reads COLLISION if you then crash") {
    const Rules r;
    World w = with_plane(r, 100.0f);
    w.bodies[0].damage.engine = 5.0f;
    Body other = w.bodies[0];
    other.x += 5.0f;
    other.damage.engine = 0.0f;
    other.damage.left_wing = 10.0f;
    other.damage.right_wing = 10.0f;
    other.damage.fuselage = 20.0f;
    other.damage.tail = 20.0f; // 60 in all: 12 on each of your parts
    w.bodies.push_back(other);
    collide(w, r);
    Body you = w.bodies[0];
    REQUIRE(you.outcome == Outcome::Flying);
    REQUIRE_FALSE(you.damage.going_down);
    REQUIRE_FALSE(you.engine_on);
    note_engine_stop(you);
    CHECK(std::string(stop_reason(you)) == "ENGINE DESTROYED"); // gliding, as before
    Body crashed = you;
    crashed.outcome = Outcome::Crashed;
    CHECK(loss_report(crashed) == "COLLISION");
    Body shot = you; // a later blow is its own cause
    apply_hit(shot, Part::Tail, 100.0f, plane_of(r, shot).damage);
    shot.outcome = Outcome::ShotDown;
    CHECK(loss_report(shot) == "TAIL CUT LOOSE");
}

TEST_CASE("A plane already falling keeps its first cause when it hits another") {
    const Rules r;
    World w = with_plane(r, 100.0f);
    Body other = w.bodies[0];
    other.x += 5.0f;
    apply_hit(other, Part::LeftWing, 100.0f, plane_of(r, other).damage);
    REQUIRE(other.damage.going_down);
    w.bodies.push_back(other);
    collide(w, r);
    REQUIRE(w.bodies[1].outcome == Outcome::ShotDown);
    CHECK(loss_report(w.bodies[1]) == "LEFT WING CUT OFF");
}
