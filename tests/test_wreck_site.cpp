#include "core/wreck_site.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

#include <doctest/doctest.h>

#include "core/crash_sheet.hpp"
#include "core/damage.hpp"
#include "core/fire.hpp"
#include "core/flight.hpp"
#include "core/rng.hpp"
#include "core/tuning.hpp"
#include "core/world.hpp"

using namespace wof;

namespace {

constexpr float kRadToDeg = 180.0f / std::numbers::pi_v<float>;

CrashSite site_at(float x, PlaneId id = PlaneId::P26A) {
    CrashSite s;
    s.plane = id;
    s.x = x;
    return s;
}

int staying(const WreckField& f) {
    int n = 0;
    for (const CrashSite& s : f.sites()) {
        n += s.fading_s < 0.0f ? 1 : 0;
    }
    return n;
}

// The angle of a tick's motion in the flight code's own units: the height share taken back out of
// the height it lost.
float motion_angle(const Body& before, const Body& after, float height_share) {
    const float across = std::hypot(after.x - before.x, after.y - before.y);
    const float drop = (before.z - after.z) / height_share;
    return std::atan2(drop, across) * kRadToDeg;
}

Body flying(float pitch_deg, float speed) {
    Body b = start_body(FlightParams{}, 1000.0f, 1000.0f, 30.0f);
    b.z = 300.0f;
    b.pitch_deg = pitch_deg;
    b.speed_u_s = speed;
    return b;
}

Colour pixel(const Picture& p, int x, int y) {
    return p.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(p.w) +
                    static_cast<std::size_t>(x)];
}

// The picture cut down to its drawn pixels and `margin` clear ones round them, as the crash
// sheet's wreck_picture crops.
Picture crop(const Picture& p, int margin) {
    int x0 = p.w;
    int y0 = p.h;
    int x1 = -1;
    int y1 = -1;
    for (int y = 0; y < p.h; ++y) {
        for (int x = 0; x < p.w; ++x) {
            if ((pixel(p, x, y) >> 24u) != 0u) {
                x0 = std::min(x0, x);
                y0 = std::min(y0, y);
                x1 = std::max(x1, x);
                y1 = std::max(y1, y);
            }
        }
    }
    Picture out = clear_picture(x1 - x0 + 1 + 2 * margin, y1 - y0 + 1 + 2 * margin);
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            out.pixels[static_cast<std::size_t>(y - y0 + margin) * static_cast<std::size_t>(out.w) +
                       static_cast<std::size_t>(x - x0 + margin)] = pixel(p, x, y);
        }
    }
    return out;
}

} // namespace

TEST_CASE("A sortie's crash sites stay, up to the limit, and then the oldest fade away") {
    WreckField f;
    for (int i = 0; i < kWreckMax; ++i) {
        f.add(site_at(static_cast<float>(i)));
        f.tick(1.0f / 60.0f);
    }
    REQUIRE(f.sites().size() == 30);
    for (const CrashSite& s : f.sites()) {
        CHECK(WreckField::alpha(s) == doctest::Approx(1.0f));
    }
    // The thirty-first starts the oldest fading; it is gone two seconds on.
    f.add(site_at(31.0f));
    REQUIRE(f.sites().size() == 31);
    CHECK(f.sites().front().x == doctest::Approx(0.0f));
    CHECK(WreckField::alpha(f.sites().front()) == doctest::Approx(1.0f));
    CHECK(WreckField::alpha(f.sites().back()) == doctest::Approx(1.0f));
    f.tick(kWreckFadeS * 0.5f);
    CHECK(WreckField::alpha(f.sites().front()) == doctest::Approx(0.5f));
    CHECK(WreckField::alpha(f.sites()[1]) == doctest::Approx(1.0f));
    f.tick(kWreckFadeS * 0.25f);
    CHECK(WreckField::alpha(f.sites().front()) == doctest::Approx(0.25f));
    f.tick(kWreckFadeS * 0.25f);
    REQUIRE(f.sites().size() == 30);
    CHECK(f.sites().front().x == doctest::Approx(1.0f)); // the oldest is gone
    CHECK(f.sites().back().x == doctest::Approx(31.0f));
    CHECK(kWreckFadeS == doctest::Approx(2.0f));
}

TEST_CASE("The newest site never fades, the limit holds, and clear empties the field") {
    WreckField f(3);
    std::uint32_t last_id = 0;
    for (int i = 0; i < 40; ++i) {
        const std::uint32_t id = f.add(site_at(static_cast<float>(i)));
        CHECK(id > last_id); // every site its own id
        last_id = id;
        CHECK(f.holds(id));
        CHECK(f.sites().back().id == id);
        CHECK(staying(f) <= 3);
        CHECK(WreckField::alpha(f.sites().back()) == doctest::Approx(1.0f));
        f.tick(0.5f);
    }
    // Each one fades for two seconds and one lands every half second: a handful are in the list.
    CHECK(f.sites().size() <= 3 + 5);
    CHECK_FALSE(f.holds(1)); // long gone
    // set_most changes the limit for the next one.
    f.set_most(1);
    f.add(site_at(99.0f));
    CHECK(staying(f) == 1);
    f.clear();
    CHECK(f.sites().empty());
    CHECK_FALSE(f.holds(last_id));
}

TEST_CASE("A site ages with the ticks, from the age it was given") {
    WreckField f;
    CrashSite old = site_at(5.0f);
    old.age_s = 30.0f;   // --wrecks 30
    old.fading_s = 1.0f; // add() starts every site staying
    f.add(site_at(0.0f));
    f.add(old);
    f.tick(0.5f);
    CHECK(f.sites()[0].age_s == doctest::Approx(0.5f));
    CHECK(f.sites()[1].age_s == doctest::Approx(30.5f));
    CHECK(WreckField::alpha(f.sites()[1]) == doctest::Approx(1.0f));
}

TEST_CASE("The crash angle: straight down is 90, a shallow glide a few degrees, level 0") {
    // Going down: the fall's path, whatever the nose is doing.
    Body fall = flying(0.0f, 150.0f);
    fall.damage.going_down = true;
    fall.damage.dive_deg = -90.0f;
    fall.pitch_deg = 170.0f; // a tail-less plane tumbling
    CHECK(crash_angle_deg(fall) == doctest::Approx(90.0f));
    fall.damage.dive_deg = -85.0f; // the steepest a fall goes
    CHECK(crash_angle_deg(fall) == doctest::Approx(85.0f));
    fall.damage.dive_deg = -35.0f;
    CHECK(crash_angle_deg(fall) == doctest::Approx(35.0f));
    // Flying: where the nose points, as the path follows it.
    CHECK(crash_angle_deg(flying(-90.0f, 150.0f)) == doctest::Approx(90.0f).epsilon(0.001));
    CHECK(crash_angle_deg(flying(-40.0f, 150.0f)) == doctest::Approx(40.0f));
    CHECK(crash_angle_deg(flying(-3.0f, 80.0f)) == doctest::Approx(3.0f));
    CHECK(crash_angle_deg(flying(0.0f, 120.0f)) == doctest::Approx(0.0f));
    CHECK(crash_angle_deg(flying(5.0f, 120.0f)) == doctest::Approx(0.0f)); // never below 0
    // Sinking in a stall: the path it really falls along, not its nose.
    Body sink = flying(0.0f, 40.0f);
    sink.sinking = true;
    sink.climb_u_s = -10.0f;
    CHECK(crash_angle_deg(sink) ==
          doctest::Approx(std::atan2(10.0f, 40.0f) * kRadToDeg).epsilon(0.001));
    // All but stopped: where the nose points, folded below level.
    Body still = flying(-60.0f, 0.2f);
    CHECK(crash_angle_deg(still) == doctest::Approx(60.0f));
    still.pitch_deg = -120.0f; // past the vertical
    CHECK(crash_angle_deg(still) == doctest::Approx(60.0f));
    // Stopped across the ground but still dropping (a zoom climb stalled near the ground, nose
    // up): it fell almost straight down, whatever its nose says.
    Body dropped = flying(30.0f, 0.2f);
    dropped.sinking = true;
    dropped.climb_u_s = -12.0f;
    CHECK(crash_angle_deg(dropped) > 85.0f);
    // A tumbling fall that has all but stopped still goes by its dive, not its tumbling nose.
    Body tumble = flying(170.0f, 0.2f);
    tumble.damage.going_down = true;
    tumble.damage.dive_deg = -70.0f;
    CHECK(crash_angle_deg(tumble) == doctest::Approx(70.0f));
}

TEST_CASE("A crash site is for a plane lost on the ground, not in the air or on the way out") {
    const Body before = flying(-30.0f, 140.0f);
    Body after = before;
    after.z = 0.0f;
    for (const Outcome lost : {Outcome::Crashed, Outcome::ShotDown, Outcome::PilotKilled}) {
        after.outcome = lost;
        CHECK(lost_plane(lost));
        CHECK(crashed_on_ground(after));
        CHECK(hit_the_ground(before, after));
    }
    // Left the battle area or got home: not lost, so no site, even down at z = 0.
    for (const Outcome out : {Outcome::LeftArea, Outcome::ReturnedHome, Outcome::Flying}) {
        after.outcome = out;
        CHECK(!lost_plane(out));
        CHECK(!crashed_on_ground(after));
        CHECK(!hit_the_ground(before, after));
    }
    // Lost in the air (no collision does it since #239, but the rule holds): above the ground, so
    // the fireball and no site.
    after.outcome = Outcome::ShotDown;
    after.z = 80.0f;
    CHECK(lost_plane(after.outcome));
    CHECK(!crashed_on_ground(after));
    CHECK(!hit_the_ground(before, after));
    // The height that counts as the ground.
    after.z = kOnGroundU;
    CHECK(crashed_on_ground(after));
    after.z = kOnGroundU + 0.01f;
    CHECK(!crashed_on_ground(after));
    // One site per crash: a plane already lost last tick doesn't start another.
    Body down = before;
    down.z = 0.0f;
    down.outcome = Outcome::Crashed;
    CHECK(!hit_the_ground(down, down));
    // Still falling (going down but still flying): not on the ground, so not hidden.
    Body falling = before;
    falling.damage.going_down = true;
    falling.z = 0.5f;
    CHECK(!crashed_on_ground(falling));
    CHECK(!hit_the_ground(before, falling));
}

TEST_CASE("The sounds fade under the death screen after a crash or leaving the battle area") {
    Body b = flying(-30.0f, 140.0f);
    CHECK(!sounds_fade_out(b)); // still flying
    b.outcome = Outcome::LeftArea;
    CHECK(sounds_fade_out(b)); // wherever it was
    b.outcome = Outcome::ReturnedHome;
    CHECK(!sounds_fade_out(b)); // the base's panel holds them at once
    for (const Outcome lost : {Outcome::Crashed, Outcome::ShotDown, Outcome::PilotKilled}) {
        b.outcome = lost;
        b.z = 80.0f;
        CHECK(!sounds_fade_out(b)); // not down yet
        b.z = 0.0f;
        CHECK(sounds_fade_out(b));
    }
}

TEST_CASE("The crash angle is the motion's, in the flight code's units (height share out)") {
    const FlightParams p;
    REQUIRE(p.height_share < 1.0f); // only a share of a dive becomes height
    const Aero a = aero_of(p);
    const auto check_tick = [&](Body b) {
        const Body before = b;
        fly(b, InputCommand{}, p, a, kTickSeconds);
        REQUIRE(b.z < before.z);
        CHECK(crash_angle_deg(b) ==
              doctest::Approx(motion_angle(before, b, p.height_share)).epsilon(0.005));
        // Without the height share taken out it would be far shallower.
        CHECK(std::atan2(before.z - b.z, std::hypot(b.x - before.x, b.y - before.y)) * kRadToDeg <
              crash_angle_deg(b) - 5.0f);
    };
    check_tick(flying(-30.0f, 140.0f)); // a powered dive
    Body fall = flying(-20.0f, 130.0f);
    fall.damage.going_down = true;
    fall.damage.fall = Fall::Engine;
    fall.damage.dive_deg = -60.0f;
    fall.damage.course_deg = 30.0f;
    check_tick(fall); // a fall
    Body tail = fall;
    tail.damage.fall = Fall::Tail; // flipping end over end, still on its path
    check_tick(tail);
}

TEST_CASE("The heading it came in on is its way across the ground") {
    Body before = flying(0.0f, 100.0f);
    Body after = before;
    after.x += 3.0f;            // east
    after.heading_deg = 200.0f; // tumbling, facing anywhere
    CHECK(crash_heading_deg(before, after) == doctest::Approx(90.0f));
    after = before;
    after.x -= 2.0f;
    after.y -= 2.0f; // south-west
    CHECK(crash_heading_deg(before, after) == doctest::Approx(225.0f));
    // Barely moved: the fall's course, or a flying plane's heading.
    after = before;
    after.heading_deg = 123.0f;
    CHECK(crash_heading_deg(before, after) == doctest::Approx(123.0f));
    after.damage.going_down = true;
    after.damage.course_deg = 77.0f;
    CHECK(crash_heading_deg(before, after) == doctest::Approx(77.0f));
}

TEST_CASE("Parts lost in the air are the wings and tail with nothing left, as drawn in flight") {
    Body b = flying(0.0f, 100.0f);
    CHECK(lost_parts_mask(b.damage) == 0u);
    b.damage.left_wing = 0.0f;
    CHECK(lost_parts_mask(b.damage) == part_bit(Part::LeftWing));
    b.damage.tail = -1.0f;
    CHECK(lost_parts_mask(b.damage) == (part_bit(Part::LeftWing) | part_bit(Part::Tail)));
    b.damage.right_wing = 0.0f;
    CHECK(lost_parts_mask(b.damage) ==
          (part_bit(Part::LeftWing) | part_bit(Part::RightWing) | part_bit(Part::Tail)));
    CHECK(lost_parts_mask(b.damage) == missing_parts(b)); // what a flying plane is drawn without
    // A destroyed engine, fuselage or a dead pilot stay on the wreck.
    Body other = flying(0.0f, 100.0f);
    other.damage.engine = 0.0f;
    other.damage.engine2 = 0.0f;
    other.damage.fuselage = 0.0f;
    other.damage.wounds = 3;
    CHECK(lost_parts_mask(other.damage) == 0u);
    CHECK(lost_parts_mask(other.damage) == missing_parts(other));
}

TEST_CASE("The look is split at the tuned angles: 50 and 20 by default, both ends Middle") {
    const LookParams look;
    const auto look_of = [&look](float angle) {
        return wreck_look(angle, look.wreck_steep_deg, look.wreck_shallow_deg);
    };
    CHECK(look_of(90.0f) == WreckLook::Steep);
    CHECK(look_of(50.01f) == WreckLook::Steep);
    CHECK(look_of(50.0f) == WreckLook::Middle);
    CHECK(look_of(35.0f) == WreckLook::Middle);
    CHECK(look_of(20.0f) == WreckLook::Middle);
    CHECK(look_of(19.99f) == WreckLook::Shallow);
    CHECK(look_of(0.0f) == WreckLook::Shallow);
    for (const float a : {0.0f, 19.0f, 20.0f, 21.0f, 49.0f, 50.0f, 51.0f, 89.0f}) {
        CHECK(look_of(a) == wreck_look(a)); // the defaults are the wrecks' own
    }
    // Tuned: 60 and 30.
    CHECK(wreck_look(55.0f, 60.0f, 30.0f) == WreckLook::Middle);
    CHECK(wreck_look(61.0f, 60.0f, 30.0f) == WreckLook::Steep);
    CHECK(wreck_look(25.0f, 60.0f, 30.0f) == WreckLook::Shallow);
}

TEST_CASE("A crash's seed comes from where and when it landed") {
    CHECK(crash_seed(100.2f, 200.4f, 600) == crash_seed(99.8f, 199.6f, 600)); // the nearest u
    CHECK(crash_seed(100.0f, 200.0f, 600) != crash_seed(101.0f, 200.0f, 600));
    CHECK(crash_seed(100.0f, 200.0f, 600) != crash_seed(100.0f, 201.0f, 600));
    CHECK(crash_seed(100.0f, 200.0f, 600) != crash_seed(100.0f, 200.0f, 601));
}

TEST_CASE("A plane flown into the ground leaves a site where it hit, with how it came in") {
    const Rules r;
    const auto crash = [&r](Body b, InputCommand c) {
        World w;
        w.bodies.push_back(b);
        Body before = b;
        for (int i = 0; i < 600 && w.bodies[0].outcome == Outcome::Flying; ++i) {
            before = w.bodies[0];
            step(w, std::vector<InputCommand>{c}, r);
        }
        REQUIRE(hit_the_ground(before, w.bodies[0]));
        return crash_site(before, w.bodies[0], w.tick, kWreckSteepDeg, kWreckShallowDeg);
    };
    // A powered dive at the steepest a pilot can hold (40 degrees): torn up.
    Body dive = start_body(FlightParams{}, 1440.0f, 2000.0f, 90.0f);
    dive.type = static_cast<std::uint8_t>(PlaneId::P26A);
    dive.z = 20.0f;
    dive.pitch_deg = -40.0f;
    InputCommand push;
    push.pitch = -127;
    const CrashSite s = crash(dive, push);
    CHECK(s.plane == PlaneId::P26A);
    CHECK(s.angle_deg == doctest::Approx(40.0f).epsilon(0.02));
    CHECK(s.look == WreckLook::Middle);
    CHECK(s.heading_deg == doctest::Approx(90.0f).epsilon(0.01));
    CHECK(s.parts == kAllParts);
    CHECK(s.x > 1440.0f); // where it hit, east of where it started
    CHECK(s.y == doctest::Approx(2000.0f).epsilon(0.001));
    CHECK(s.fading_s < 0.0f);
    CHECK(s.age_s == doctest::Approx(0.0f));
    // A wing shot off: falling steeply, it leaves a scrap pile without that wing.
    Body fall = start_body(FlightParams{}, 1440.0f, 2000.0f, 0.0f);
    fall.type = static_cast<std::uint8_t>(PlaneId::P26A);
    fall.z = 10.0f;
    fall.speed_u_s = 140.0f;
    fall.damage.left_wing = 0.0f;
    fall.damage.going_down = true;
    fall.damage.fall = Fall::Wing;
    fall.damage.dive_deg = -75.0f;
    const CrashSite f = crash(fall, InputCommand{});
    CHECK(f.angle_deg > 70.0f);
    CHECK(f.look == WreckLook::Steep);
    CHECK((f.parts & part_bit(Part::LeftWing)) == 0u);
    CHECK((f.parts & part_bit(Part::RightWing)) != 0u);
    // Gliding in at a few degrees: scratched up.
    Body glide = start_body(FlightParams{}, 1440.0f, 2000.0f, 0.0f);
    glide.type = static_cast<std::uint8_t>(PlaneId::P26A);
    glide.z = 2.0f;
    glide.pitch_deg = -4.0f;
    glide.throttle = 0.0f;
    glide.speed_u_s = 90.0f;
    InputCommand hold;
    hold.level = AutoLevel::Off;
    const CrashSite g = crash(glide, hold);
    CHECK(g.angle_deg < 10.0f);
    CHECK(g.look == WreckLook::Shallow);
    // The same crash, the same site.
    CHECK(crash(dive, push).seed == s.seed);
    CHECK(s.fire_head_start_s == 0.0f); // it wasn't burning
    // Burning for 4 s before the dive: its wreck fire starts at the stage the flames had reached.
    Body burning = dive;
    burning.damage.burning[0] = true;
    burning.damage.burn_s[0] = 4.0f;
    const CrashSite b = crash(burning, push);
    CHECK(b.fire_head_start_s > 4.0f);
    CHECK(b.fire_head_start_s < 6.0f); // and the second or so it took to come down
}

TEST_CASE("A burning plane's wreck fire starts where its flames had got to: alight engines only") {
    Damage d;
    CHECK(crash_fire_head_start_s(d) == 0.0f); // never lit
    // One engine burning 8 s.
    d.burning[0] = true;
    d.burn_s[0] = 8.0f;
    CHECK(crash_fire_head_start_s(d) == doctest::Approx(8.0f));
    // Both of a twin's: the one that has burned longest.
    d.engines = 2;
    d.burning[1] = true;
    d.burn_s[1] = 12.5f;
    CHECK(crash_fire_head_start_s(d) == doctest::Approx(12.5f));
    // Put out: the engine keeps its burn time, but it isn't burning, so it doesn't count.
    d.burning[1] = false;
    d.put_out[1] = true;
    CHECK(crash_fire_head_start_s(d) == doctest::Approx(8.0f));
    d.burning[0] = false;
    d.put_out[0] = true;
    CHECK(crash_fire_head_start_s(d) == 0.0f);
    // Scorched from an old fire but never relit: nothing.
    Damage scorched;
    scorched.charred_s[0] = 15.0f;
    CHECK(crash_fire_head_start_s(scorched) == 0.0f);

    // Through the fire's own rules: lit, burned 8 s, then put out with the extinguisher.
    const DamageParams p;
    Body plane;
    plane.fuel = 1.0f;
    plane.speed_u_s = 120.0f;
    repair(plane, p);
    start_fire(plane, p);
    Rng rng(5);
    for (int i = 0; i < 8 * kTicksPerSecond; ++i) {
        (void)update_fire(plane, p, false, 300.0f, rng, kTickSeconds);
    }
    CHECK(crash_fire_head_start_s(plane.damage) == doctest::Approx(8.0f).epsilon(0.01));
    plane.damage.bottles = 1;
    (void)update_fire(plane, p, true, 300.0f, rng, kTickSeconds);
    CHECK_FALSE(on_fire(plane));
    CHECK(crash_fire_head_start_s(plane.damage) == 0.0f);
    // A site of it: the head start comes from the body as it hit.
    Body before = start_body(FlightParams{}, 100.0f, 100.0f, 0.0f);
    before.z = 0.5f;
    Body after = before;
    after.z = 0.0f;
    after.outcome = Outcome::Crashed;
    after.damage.burning[0] = true;
    after.damage.burn_s[0] = 7.0f;
    REQUIRE(hit_the_ground(before, after));
    CHECK(crash_site(before, after, 10, kWreckSteepDeg, kWreckShallowDeg).fire_head_start_s ==
          doctest::Approx(7.0f));
}

TEST_CASE("A site's pictures: the approved wreck, its patch and furrow, lined up on its origin") {
    struct Case {
        PlaneId id;
        float angle;
        WreckLook look;
    };
    constexpr std::array<Case, 4> kCases{{{PlaneId::P26A, 70.0f, WreckLook::Steep},
                                          {PlaneId::P26A, 35.0f, WreckLook::Middle},
                                          {PlaneId::He51B, 5.0f, WreckLook::Shallow},
                                          {PlaneId::B10B, 10.0f, WreckLook::Shallow}}};
    for (const Case& c : kCases) {
        CAPTURE(static_cast<int>(c.id));
        CAPTURE(c.angle);
        CrashSite s = site_at(500.0f, c.id);
        s.angle_deg = c.angle;
        s.look = c.look;
        s.heading_deg = 120.0f;
        s.seed = 4242u;
        const SitePictures pics = site_pictures(s);
        // Two layers the same size, the origin inside, every pixel whole or clear.
        REQUIRE(pics.ground.w == pics.wreck.w);
        REQUIRE(pics.ground.h == pics.wreck.h);
        CHECK(pics.origin_x > 0);
        CHECK(pics.origin_y > 0);
        CHECK(pics.origin_x < pics.ground.w);
        CHECK(pics.origin_y < pics.ground.h);
        for (const Picture* p : {&pics.ground, &pics.wreck}) {
            for (const Colour px : p->pixels) {
                CHECK(((px >> 24u) == 0u || (px >> 24u) == 0xffu));
            }
        }
        // Repeatable.
        const SitePictures again = site_pictures(s);
        CHECK(again.ground.pixels == pics.ground.pixels);
        CHECK(again.wreck.pixels == pics.wreck.pixels);
        CHECK(again.origin_x == pics.origin_x);
        // The standing layer is the sheet's wreck and bits, pixel for pixel.
        const CrashWreck cw =
            crash_wreck(s.plane, s.look, s.angle_deg, s.heading_deg, s.parts, s.seed);
        const Picture sheet = wreck_picture(cw.wreck.blocks, cw.bits, s.heading_deg, &cw.path);
        const Picture mine = crop(pics.wreck, 3);
        CHECK(mine.w == sheet.w);
        CHECK(mine.h == sheet.h);
        CHECK(mine.pixels == sheet.pixels);
        // The flat layer: the patch centred on the body's middle, the furrow over it at the origin.
        const Picture patch = wreck_patch_picture(pics.patch.radius_u, s.seed);
        const FurrowPicture furrow = drag_path_picture(cw.path, s.seed);
        CHECK(furrow.empty() == (c.look == WreckLook::Steep));
        const int px0 =
            pics.origin_x +
            static_cast<int>(std::lround(std::numbers::sqrt2_v<float> * pics.patch.dx)) -
            patch.w / 2;
        const int py0 =
            pics.origin_y +
            static_cast<int>(std::lround(-0.5f * std::numbers::sqrt2_v<float> * pics.patch.dy)) -
            patch.h / 2;
        int mismatched = 0;
        int checked = 0;
        for (int y = 0; y < pics.ground.h; ++y) {
            for (int x = 0; x < pics.ground.w; ++x) {
                Colour want = 0;
                const int fx = x - pics.origin_x + furrow.origin_x;
                const int fy = y - pics.origin_y + furrow.origin_y;
                const int qx = x - px0;
                const int qy = y - py0;
                if (!furrow.empty() && fx >= 0 && fy >= 0 && fx < furrow.pic.w &&
                    fy < furrow.pic.h && (pixel(furrow.pic, fx, fy) >> 24u) != 0u) {
                    want = pixel(furrow.pic, fx, fy);
                } else if (qx >= 0 && qy >= 0 && qx < patch.w && qy < patch.h) {
                    want = pixel(patch, qx, qy);
                }
                mismatched += pixel(pics.ground, x, y) != want ? 1 : 0;
                checked += (want >> 24u) != 0u ? 1 : 0;
            }
        }
        CHECK(mismatched == 0);
        CHECK(checked > 100);
    }
}

TEST_CASE("A site's wreck layer chars: baked again from its bits and blocks, the bits unchanged") {
    struct Case {
        PlaneId id;
        float angle;
        WreckLook look;
    };
    constexpr std::array<Case, 4> kCases{{{PlaneId::P26A, 70.0f, WreckLook::Steep},
                                          {PlaneId::B10B, 35.0f, WreckLook::Middle},
                                          {PlaneId::He51B, 5.0f, WreckLook::Shallow},
                                          {PlaneId::He111B2, 10.0f, WreckLook::Shallow}}};
    for (const Case& c : kCases) {
        CAPTURE(static_cast<int>(c.id));
        CrashSite s = site_at(500.0f, c.id);
        s.angle_deg = c.angle;
        s.look = c.look;
        s.heading_deg = 120.0f;
        s.seed = 77u;
        const SitePictures pics = site_pictures(s);
        REQUIRE(pics.burn.can_char());
        // What it burns from: its flames, as the sheet's, and its top.
        const CrashWreck cw =
            crash_wreck(s.plane, s.look, s.angle_deg, s.heading_deg, s.parts, s.seed);
        CHECK(pics.burn.flames.size() ==
              wreck_flame_sites(cw.wreck, plane_length_u(s.plane), s.seed).size());
        CHECK(pics.burn.top_u == doctest::Approx(wreck_extent(cw.wreck).top_u));
        CHECK(pics.burn.heading_deg == doctest::Approx(120.0f));
        // Unburnt, it's the layer site_pictures made, pixel for pixel.
        const Picture fresh = site_wreck_layer(pics, 0.0f);
        REQUIRE(fresh.w == pics.wreck.w);
        REQUIRE(fresh.h == pics.wreck.h);
        CHECK(fresh.pixels == pics.wreck.pixels);
        // Charred, only the wreck's pixels change, and they only darken; the bits keep their paint.
        const Picture half = site_wreck_layer(pics, 0.5f);
        const Picture shell = site_wreck_layer(pics, 1.0f);
        REQUIRE(shell.w == fresh.w);
        int darker = 0;
        int lighter = 0;
        int bits_changed = 0;
        const auto lum = [](Colour px) {
            return static_cast<int>(((px >> 16u) & 0xffu) + ((px >> 8u) & 0xffu) + (px & 0xffu));
        };
        for (std::size_t i = 0; i < fresh.pixels.size(); ++i) {
            const Colour a = fresh.pixels[i];
            const Colour b = shell.pixels[i];
            CHECK(((a >> 24u) != 0u) == ((b >> 24u) != 0u)); // the same outline
            if (a == b) {
                continue;
            }
            darker += lum(b) < lum(a) ? 1 : 0;
            lighter += lum(b) > lum(a) ? 1 : 0;
            bits_changed += pics.burn.bits.pixels[i] == a ? 1 : 0;
        }
        CHECK(darker > 50);
        CHECK(lighter <= darker / 50); // the odd shading pixel at most
        CHECK(bits_changed == 0);
        // Halfway is between: some of it charred, less than the shell.
        int half_changed = 0;
        int shell_changed = 0;
        for (std::size_t i = 0; i < fresh.pixels.size(); ++i) {
            half_changed += half.pixels[i] != fresh.pixels[i] ? 1 : 0;
            shell_changed += shell.pixels[i] != fresh.pixels[i] ? 1 : 0;
        }
        CHECK(half_changed > 0);
        CHECK(half_changed <= shell_changed);
        // Once its bits are let go, it can't char any more.
        SitePictures gone = pics;
        gone.burn.bits = Picture{};
        CHECK_FALSE(gone.burn.can_char());
        CHECK(site_wreck_layer(gone, 0.5f).pixels.empty());
    }
}
