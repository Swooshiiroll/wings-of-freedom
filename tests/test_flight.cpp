#include "core/flight.hpp"
#include "core/planes.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <tuple>
#include <utility>

#include "core/waves.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {
InputCommand cmd(int turn, int pitch, int throttle = 0) {
    InputCommand c;
    c.turn = static_cast<std::int8_t>(turn);
    c.pitch = static_cast<std::int8_t>(pitch);
    c.throttle = static_cast<std::int8_t>(throttle);
    return c;
}

// High up, so a test can dive without meeting the ground (fly() doesn't apply it anyway).
Body airborne(float speed, float throttle) {
    Body b = start_body(FlightParams{}, 0.0f, 0.0f, 0.0f);
    b.z = 200.0f;
    b.speed_u_s = speed;
    b.throttle = throttle;
    return b;
}

void fly_for(Body& b, const InputCommand& c, float seconds, const FlightParams& p) {
    const Aero a = aero_of(p);
    const int ticks = static_cast<int>(std::lround(seconds * kTicksPerSecond));
    for (int i = 0; i < ticks; ++i) {
        fly(b, c, p, a, kTickSeconds);
    }
}
} // namespace

TEST_CASE("Full throttle levels off at the max level speed") {
    const FlightParams p;
    Body slow = airborne(80.0f, 1.0f);
    fly_for(slow, cmd(0, 0), 120.0f, p);
    CHECK(slow.speed_u_s == doctest::Approx(150.0f).epsilon(0.015));
    Body fast = airborne(220.0f, 1.0f);
    fly_for(fast, cmd(0, 0), 120.0f, p);
    CHECK(fast.speed_u_s == doctest::Approx(150.0f).epsilon(0.015));
    CHECK(fast.z == doctest::Approx(200.0f)); // level: no height change
}

TEST_CASE("Climbing costs speed and diving gains it, up to the dive limit") {
    const FlightParams p;
    Body climb = airborne(110.0f, 1.0f);
    fly_for(climb, cmd(0, 127), 1.0f, p);
    CHECK(climb.speed_u_s < 100.0f);
    CHECK(climb.z > 200.0f);
    Body dive = airborne(110.0f, 1.0f);
    fly_for(dive, cmd(0, -127), 1.0f, p);
    CHECK(dive.speed_u_s > 130.0f);
    CHECK(dive.z < 200.0f);
    fly_for(dive, cmd(0, -127), 10.0f, p);
    CHECK(dive.speed_u_s == doctest::Approx(p.dive_limit_u_s));
}

TEST_CASE("The best sustained climb is about 18 u/s at full throttle") {
    const FlightParams p;
    const Aero a = aero_of(p);
    float best = 0.0f;
    for (float v = 60.0f; v <= 150.0f; v += 1.0f) {
        const float excess = thrust(a, v, 1.0f) - drag(a, p, v);
        best = std::fmax(best, v * excess / p.gravity); // v x sin(the steady climb angle)
    }
    CHECK(best > 16.0f);
    CHECK(best < 22.0f);
}

TEST_CASE("With the engine off the plane glides about 6:1 at its best glide speed") {
    const FlightParams p;
    const Aero a = aero_of(p);
    const float sin_glide = drag(a, p, p.best_glide_u_s) / p.gravity;
    const float ratio = std::sqrt(1.0f - sin_glide * sin_glide) / sin_glide;
    CHECK(ratio == doctest::Approx(6.0f).epsilon(0.01));
    // And it's the best: a little faster or slower glides worse.
    CHECK(drag(a, p, 75.0f) > drag(a, p, 90.0f));
    CHECK(drag(a, p, 110.0f) > drag(a, p, 90.0f));
}

TEST_CASE("W and S move the pitch at its rate to its limit, and it eases back to level") {
    const FlightParams p; // 60 deg/s, 40 deg
    Body b = airborne(150.0f, 1.0f);
    b.z = 60.0f; // well below the ceiling, which would push the nose down
    fly_for(b, cmd(0, 127), 0.5f, p);
    CHECK(b.pitch_deg == doctest::Approx(30.0f).epsilon(0.01));
    fly_for(b, cmd(0, 127), 0.5f, p);
    CHECK(b.pitch_deg == doctest::Approx(40.0f));
    fly_for(b, cmd(0, 0), 0.5f, p);
    CHECK(b.pitch_deg == doctest::Approx(10.0f).epsilon(0.02));
    fly_for(b, cmd(0, 0), 0.5f, p);
    CHECK(b.pitch_deg == doctest::Approx(0.0f));
    fly_for(b, cmd(0, -127), 2.0f, p);
    CHECK(b.pitch_deg == doctest::Approx(-40.0f));
}

TEST_CASE("The pad's stick holds the nose at the stick's angle; letting go levels it") {
    const FlightParams p; // 60 deg/s, 40 deg
    Body b = airborne(150.0f, 1.0f);
    b.z = 60.0f;
    InputCommand half = cmd(0, -64); // about half forward
    half.pitch_follows = true;
    fly_for(b, half, 0.25f, p);
    CHECK(b.pitch_deg == doctest::Approx(-15.0f).epsilon(0.02)); // on its way, at the pitch rate
    fly_for(b, half, 2.0f, p);
    const float held = -64.0f / 127.0f * 40.0f;
    CHECK(b.pitch_deg == doctest::Approx(held)); // and it stays there, where keys would go on
    InputCommand back = cmd(0, kAxisFull);
    back.pitch_follows = true;
    fly_for(b, back, 0.5f, p);
    CHECK(b.pitch_deg == doctest::Approx(held + 30.0f).epsilon(0.02));
    fly_for(b, back, 1.0f, p);
    CHECK(b.pitch_deg == doctest::Approx(40.0f)); // full stick: the pitch limit
    fly_for(b, cmd(0, 0), 1.0f, p);
    CHECK(b.pitch_deg == doctest::Approx(0.0f)); // let go: auto-leveling, as with the keys
}

TEST_CASE("Turning is best at the best turn speed and slower either side") {
    const FlightParams p;
    CHECK(turn_rate(p, 110.0f) == doctest::Approx(100.0f));
    CHECK(turn_rate(p, 55.0f) == doctest::Approx(50.0f));
    CHECK(turn_rate(p, 220.0f) == doctest::Approx(50.0f));
    CHECK(turn_rate(p, 150.0f) == doctest::Approx(73.33f).epsilon(0.01));
}

TEST_CASE("The throttle moves at its rate and stays between idle and full") {
    const FlightParams p;
    Body b = airborne(110.0f, 0.8f);
    fly_for(b, cmd(0, 0, 127), 1.0f, p);
    CHECK(b.throttle == doctest::Approx(1.0f));
    fly_for(b, cmd(0, 0, -127), 1.0f, p);
    CHECK(b.throttle == doctest::Approx(0.5f).epsilon(0.01));
    fly_for(b, cmd(0, 0, -127), 2.0f, p);
    CHECK(b.throttle == doctest::Approx(0.0f));
}

TEST_CASE("Below the stall speed the nose drops on its own and the controls go soft") {
    const FlightParams p;
    Body b = airborne(50.0f, 0.0f);
    const Aero a = aero_of(p);
    fly(b, cmd(0, 127), p, a, kTickSeconds);
    CHECK(b.stalled);
    // Even with S held, the nose goes down: the drop, easing in to 60 deg/s, beats 30% of
    // 60 deg/s.
    fly_for(b, cmd(0, 127), 0.5f, p);
    CHECK(b.pitch_deg < -5.0f);
    // Turning works at 30% (of what the bank gives).
    const float before = b.heading_deg;
    fly(b, cmd(127, 0), p, a, kTickSeconds);
    const float turned = b.heading_deg - before;
    CHECK(turned == doctest::Approx(p.stall_control * turn_lean(b.bank_deg, p) *
                                    turn_rate(p, b.speed_u_s) * kTickSeconds)
                        .epsilon(0.05));
    // Diving builds speed back up, and the stall ends above the recovery speed.
    fly_for(b, cmd(0, -127), 3.0f, p);
    CHECK_FALSE(b.stalled);
    CHECK(b.speed_u_s > p.stall_u_s + p.stall_margin_u_s);
}

TEST_CASE("A tank lasts 240 s at full throttle and 800 s at idle, then the engine stops") {
    const FlightParams p;
    Body full = airborne(150.0f, 1.0f);
    fly_for(full, cmd(0, 0), 239.0f, p);
    CHECK(full.engine_on);
    CHECK(full.fuel == doctest::Approx(1.0f / 240.0f).epsilon(0.05));
    fly_for(full, cmd(0, 0), 2.0f, p);
    CHECK_FALSE(full.engine_on);
    CHECK(full.fuel == doctest::Approx(0.0f));

    Body idle = airborne(150.0f, 0.0f);
    fly_for(idle, cmd(0, 0), 790.0f, p);
    CHECK(idle.engine_on);
    fly_for(idle, cmd(0, 0), 20.0f, p);
    CHECK_FALSE(idle.engine_on);
}

TEST_CASE("With the engine stopped the plane has no thrust and comes down") {
    const FlightParams p;
    Body b = airborne(110.0f, 1.0f);
    b.engine_on = false;
    b.fuel = 0.0f;
    fly_for(b, cmd(0, 0), 20.0f, p);
    CHECK(b.z < 180.0f); // level while the speed bleeds off, then down gently: it glides
    CHECK(b.speed_u_s < p.dive_limit_u_s);
    CHECK(thrust(aero_of(p), 100.0f, 0.0f) == doctest::Approx(0.0f));
}

TEST_CASE("A plane placed at its ceiling can't climb, and the nose is pushed back to level") {
    const FlightParams p;
    Body b = airborne(150.0f, 1.0f);
    b.z = p.ceiling_u;
    b.pitch_deg = 20.0f;
    fly_for(b, cmd(0, 1), 2.0f, p); // the smallest hold: the nose would stay put below it
    CHECK(b.z <= p.ceiling_u);
    CHECK(b.pitch_deg < 20.0f);
}

TEST_CASE("The game's ceiling is 65,000 ft, and a climb fades out from 80% of a plane's ceiling") {
    const FlightParams p;
    CHECK(p.ceiling_u == doctest::Approx(1300.0f)); // 65,000 ft at 50 ft a u (#259)
    CHECK(p.climb_fade_from == doctest::Approx(0.8f));
    CHECK(ceiling_fade(0.0f, p) == doctest::Approx(1.0f));
    CHECK(ceiling_fade(0.8f * 1300.0f, p) == doctest::Approx(1.0f));
    CHECK(ceiling_fade(0.9f * 1300.0f, p) == doctest::Approx(0.5f));
    CHECK(ceiling_fade(1300.0f, p) == doctest::Approx(0.0f));
    CHECK(ceiling_fade(1400.0f, p) == doctest::Approx(0.0f));
    // A plane's own, lower ceiling fades its climb the same way.
    FlightParams low = p;
    low.ceiling_u = 500.0f;
    CHECK(ceiling_fade(400.0f, low) == doctest::Approx(1.0f));
    CHECK(ceiling_fade(475.0f, low) == doctest::Approx(0.25f));
}

TEST_CASE("Near its ceiling a climb gains less height for the same speed; dives don't fade") {
    FlightParams p;
    p.ceiling_u = 500.0f;
    const auto climb_from = [&](float z, float pitch_deg) {
        Body b = airborne(150.0f, 1.0f);
        b.z = z;
        b.pitch_deg = pitch_deg;
        fly_for(b, cmd(0, 1), 0.5f, p); // the smallest hold, so the nose stays put
        return std::pair{b.z - z, b.speed_u_s};
    };
    const auto [low_gain, low_speed] = climb_from(100.0f, 15.0f);
    const auto [high_gain, high_speed] = climb_from(450.0f, 15.0f); // the fade's middle
    CHECK(low_gain > 0.0f);
    CHECK(high_gain == doctest::Approx(low_gain * 0.5f).epsilon(0.1));
    CHECK(high_speed == doctest::Approx(low_speed).epsilon(0.001));
    // Diving from near the ceiling loses height as fast as anywhere.
    const auto [low_drop, low_dive] = climb_from(200.0f, -15.0f);
    const auto [high_drop, high_dive] = climb_from(490.0f, -15.0f);
    CHECK(high_drop == doctest::Approx(low_drop).epsilon(0.001));
    // And a plane holding a climb into the fade never passes its ceiling.
    Body b = airborne(150.0f, 1.0f);
    b.z = 390.0f;
    b.pitch_deg = 10.0f;
    const Aero a = aero_of(p);
    float top = b.z;
    for (int i = 0; i < 60 * kTicksPerSecond; ++i) {
        fly(b, cmd(0, 1), p, a, kTickSeconds);
        top = std::max(top, b.z);
    }
    CHECK(top > 400.0f);
    CHECK(top < p.ceiling_u);
}

TEST_CASE("The plane banks into turns and levels its wings after") {
    const FlightParams p;
    Body b = airborne(110.0f, 1.0f);
    fly_for(b, cmd(127, 0), 0.5f, p);
    CHECK(b.bank_deg == doctest::Approx(30.0f));
    fly_for(b, cmd(-127, 0), 1.0f, p);
    CHECK(b.bank_deg == doctest::Approx(-30.0f));
    fly_for(b, cmd(0, 0), 0.5f, p);
    CHECK(b.bank_deg == doctest::Approx(0.0f));
}

TEST_CASE("A new run starts in the air with the start values") {
    const FlightParams p;
    const Body b = start_body(p, 1440.0f, 480.0f, 370.0f);
    CHECK(b.z == doctest::Approx(160.0f)); // 8,000 ft
    CHECK(b.speed_u_s == doctest::Approx(110.0f));
    CHECK(b.throttle == doctest::Approx(0.8f));
    CHECK(b.heading_deg == doctest::Approx(10.0f));
    CHECK(b.fuel == doctest::Approx(1.0f));
    CHECK(b.outcome == Outcome::Flying);
}

TEST_CASE(
    "The height share slows only the up and down: same speed and ground, a third the height") {
    const FlightParams third; // the default
    FlightParams whole = third;
    whole.height_share = 1.0f;
    CHECK(third.height_share == doctest::Approx(1.0f / 3.0f));
    Body slow = airborne(150.0f, 1.0f);
    Body quick = slow;
    fly_for(slow, cmd(0, 127), 1.0f, third);
    fly_for(quick, cmd(0, 127), 1.0f, whole);
    CHECK(slow.speed_u_s == doctest::Approx(quick.speed_u_s));
    CHECK(slow.x == doctest::Approx(quick.x));
    CHECK(slow.y == doctest::Approx(quick.y));
    CHECK(slow.z - 200.0f == doctest::Approx((quick.z - 200.0f) / 3.0f).epsilon(0.001));
    Body down = airborne(150.0f, 1.0f);
    fly_for(down, cmd(0, -127), 1.0f, third);
    Body fall = airborne(150.0f, 1.0f);
    fly_for(fall, cmd(0, -127), 1.0f, whole);
    CHECK(200.0f - down.z == doctest::Approx((200.0f - fall.z) / 3.0f).epsilon(0.001));
}

namespace {
// A level plane pitched to `pitch`, then flown hands off for a second with this auto-leveling.
float pitch_after_letting_go(float pitch, AutoLevel level) {
    const FlightParams p;
    Body b = airborne(150.0f, 1.0f);
    b.pitch_deg = pitch;
    InputCommand hands_off;
    hands_off.level = level;
    fly_for(b, hands_off, 1.0f, p);
    return b.pitch_deg;
}
} // namespace

TEST_CASE("Auto-leveling: On levels, Off holds, Assisted levels only near level") {
    CHECK(pitch_after_letting_go(12.0f, AutoLevel::On) == doctest::Approx(0.0f));
    CHECK(pitch_after_letting_go(12.0f, AutoLevel::Off) == doctest::Approx(12.0f));
    CHECK(pitch_after_letting_go(-30.0f, AutoLevel::Off) == doctest::Approx(-30.0f));
    CHECK(pitch_after_letting_go(12.0f, AutoLevel::Assisted) == doctest::Approx(12.0f));
    CHECK(pitch_after_letting_go(4.0f, AutoLevel::Assisted) == doctest::Approx(0.0f));
    CHECK(pitch_after_letting_go(-5.0f, AutoLevel::Assisted) == doctest::Approx(0.0f));
    CHECK(pitch_after_letting_go(-6.0f, AutoLevel::Assisted) == doctest::Approx(-6.0f));
}

TEST_CASE("Assisted lets a held key pass straight through level") {
    const FlightParams p;
    Body b = airborne(150.0f, 1.0f);
    b.pitch_deg = 20.0f;
    InputCommand down = cmd(0, -127);
    down.level = AutoLevel::Assisted;
    fly_for(b, down, 0.5f, p); // 30 degrees of movement
    CHECK(b.pitch_deg == doctest::Approx(-10.0f).epsilon(0.02));
}

TEST_CASE("With auto-leveling off, a stall still drops the nose") {
    const FlightParams p;
    Body b = airborne(40.0f, 0.0f);
    b.pitch_deg = 30.0f;
    InputCommand hands_off;
    hands_off.level = AutoLevel::Off;
    fly_for(b, hands_off, 0.5f, p);
    CHECK(b.stalled);
    CHECK(b.pitch_deg < 20.0f);
}

TEST_CASE("Held tight, a turn is half as fast again, banks harder and bleeds speed") {
    const Rules r;
    for (const Nation nation : {Nation::US, Nation::Germany, Nation::Japan}) {
        for (const PlaneId id : fighter_line(nation)) {
            const PlaneRules& plane = r.planes[static_cast<std::size_t>(id)];
            InputCommand plain;
            plain.turn = kAxisFull;
            plain.throttle = kAxisFull;
            InputCommand tight = plain;
            tight.tight = true;
            // From level flight at full throttle, a full circle of heading each way.
            const auto circle = [&](const InputCommand& in, float& seconds, float& lost) {
                Body b = start_body(plane.flight, 1000.0f, 1000.0f, 0.0f);
                b.speed_u_s = plane.flight.max_level_u_s;
                b.throttle = 1.0f;
                float turned = 0.0f;
                int ticks = 0;
                while (turned < 360.0f && ticks < 60 * kTicksPerSecond) {
                    const float before = b.heading_deg;
                    fly(b, in, plane.flight, plane.aero, kTickSeconds);
                    turned += std::fmod(b.heading_deg - before + 360.0f, 360.0f);
                    ++ticks;
                }
                seconds = static_cast<float>(ticks) / kTicksPerSecond;
                lost = 1.0f - b.speed_u_s / plane.flight.max_level_u_s;
                return b;
            };
            float slow_s = 0.0f;
            float slow_lost = 0.0f;
            float quick_s = 0.0f;
            float quick_lost = 0.0f;
            const Body gentle = circle(plain, slow_s, slow_lost);
            const Body hard = circle(tight, quick_s, quick_lost);
            const std::string name(plane_type(id).name);
            MESSAGE(name, ": circle ", slow_s, " s plain, ", quick_s, " s tight; speed lost ",
                    quick_lost);
            CHECK(quick_s < slow_s * 0.82f);
            CHECK(std::abs(gentle.bank_deg - 30.0f) < 0.5f);
            CHECK(std::abs(hard.bank_deg - 60.0f) < 0.5f);
            CHECK(quick_lost > 0.15f);
            CHECK(quick_lost < 0.40f);
            CHECK(slow_lost < 0.05f);
        }
    }
}

TEST_CASE("A tight turn needs a turn and a wing that's flying; held slow it stalls") {
    const Rules r;
    const PlaneRules& plane = r.planes[static_cast<std::size_t>(PlaneId::P26A)];
    const auto one = [&](const InputCommand& in, bool stalled) {
        Body b = start_body(plane.flight, 1000.0f, 1000.0f, 0.0f);
        b.speed_u_s = stalled ? plane.flight.stall_u_s * 0.8f : 130.0f;
        b.stalled = stalled;
        fly(b, in, plane.flight, plane.aero, kTickSeconds);
        return b;
    };
    InputCommand held;
    held.tight = true;
    CHECK(one(held, false) == one(InputCommand{}, false)); // no turn: nothing
    InputCommand turning;
    turning.turn = kAxisFull;
    InputCommand both = turning;
    both.tight = true;
    CHECK(one(both, true) == one(turning, true)); // stalled: no tighter

    // Going tight when slow: the bank raises the stall speed past yours.
    Body b = start_body(plane.flight, 1000.0f, 1000.0f, 0.0f);
    b.throttle = 0.1f;
    b.speed_u_s = plane.flight.stall_u_s * 1.25f;
    bool stalled = false;
    for (int i = 0; i < 20 * kTicksPerSecond && !stalled; ++i) {
        fly(b, both, plane.flight, plane.aero, kTickSeconds);
        stalled = b.stalled;
    }
    CHECK(stalled);
}

TEST_CASE("A stall loses height as soon as the climb rate passes zero, nose up or not") {
    const Rules r;
    const PlaneRules& plane = r.planes[static_cast<std::size_t>(PlaneId::P26A)];
    Body b = new_plane(r, PlaneId::P26A, 1000.0f, 1000.0f, 0.0f);
    b.z = 500.0f;
    b.pitch_deg = 40.0f;
    b.speed_u_s = plane.flight.stall_u_s - 0.5f;
    b.throttle = 0.0f;
    InputCommand climb;
    climb.pitch = kAxisFull; // holding climb can't stop it
    float before = b.z;
    int ticks = 0;
    while (ticks < 2 * kTicksPerSecond) {
        before = b.z;
        fly(b, climb, plane.flight, plane.aero, kTickSeconds);
        ++ticks;
        if (b.z < before) {
            break;
        }
    }
    CHECK(b.stalled);
    CHECK(b.z < before);
    CHECK(b.pitch_deg > 0.0f);              // the nose is still up
    CHECK(ticks < kTicksPerSecond * 2 / 3); // about half a second, not nearly two
    CHECK(b.sinking);
    // Never faster than the stalled nose's rate while the nose is higher than that.
    const float floor = -plane.flight.stall_u_s * 0.5f;
    CHECK(b.climb_u_s >= floor - 0.01f);
    // Dive it out: flying again, it goes back to where the nose points.
    InputCommand dive;
    dive.pitch = -kAxisFull;
    for (int i = 0; i < 4 * kTicksPerSecond; ++i) {
        fly(b, dive, plane.flight, plane.aero, kTickSeconds);
    }
    CHECK_FALSE(b.stalled);
    CHECK_FALSE(b.sinking);
}

TEST_CASE("Engine stopped and hands off, every fighter glides without stalling") {
    const Rules r;
    for (const PlaneId id :
         {PlaneId::P12E,         PlaneId::P26A,        PlaneId::P36A,       PlaneId::Ar65E,
          PlaneId::He51B,        PlaneId::Bf109B,      PlaneId::Fury1,      PlaneId::Gauntlet2,
          PlaneId::Gladiator1,   PlaneId::Hurricane1,  PlaneId::Spitfire1,  PlaneId::Bf109E3,
          PlaneId::Bf109F4,      PlaneId::Fw190A3,     PlaneId::Bf110C,     PlaneId::Ju87D,
          PlaneId::P40B,         PlaneId::P40E,        PlaneId::F4F4,       PlaneId::P38F,
          PlaneId::Beaufighter1, PlaneId::Hurricane2c, PlaneId::Spitfire5b, PlaneId::A2N3,
          PlaneId::Ki10,         PlaneId::A5M4,        PlaneId::Ki27b,      PlaneId::A6M2,
          PlaneId::Ki43,         PlaneId::Ki44,        PlaneId::Ki45,       PlaneId::Ki61,
          PlaneId::A6M5,         PlaneId::Ki84,        PlaneId::N1K2}) {
        CAPTURE(static_cast<int>(id));
        const Body flown = new_plane(r, id, 0.0f, 0.0f, 0.0f);
        const PlaneRules& plane = plane_of(r, flown);
        const FlightParams& p = plane.flight;
        const float hold = p.stall_u_s + p.stall_margin_u_s;
        // From fast cruise, and from just above the speed it holds.
        for (const float speed : {p.max_level_u_s * 0.8f, hold + 1.0f}) {
            CAPTURE(speed);
            Body b = start_body(p, 1000.0f, 1000.0f, 0.0f);
            b.z = 300.0f; // 15,000 ft
            b.speed_u_s = speed;
            b.engine_on = false;
            b.fuel = 0.0f;
            InputCommand hands_off;
            hands_off.level = AutoLevel::On;
            bool stalled = false;
            float worst_nose = 0.0f;
            for (int i = 0; i < 40 * kTicksPerSecond && b.z > 0.0f; ++i) {
                fly(b, hands_off, p, plane.aero, kTickSeconds, Handling{});
                stalled = stalled || b.stalled;
                worst_nose = std::min(worst_nose, b.pitch_deg);
            }
            CHECK_FALSE(stalled);
            CHECK(worst_nose >= -p.sink_max_deg - 0.01f);
            // Settled just above the stall, nose a little down: about 7 forward for 1 down.
            CHECK(b.speed_u_s == doctest::Approx(hold).epsilon(0.03));
            const float forward_per_down = 1.0f / std::tan(-b.pitch_deg * 3.14159265f / 180.0f);
            MESSAGE(std::string(plane_type(id).name), ": glides ", forward_per_down, " to 1");
            CHECK(forward_per_down > 6.9f);
            CHECK(forward_per_down < 9.0f);
        }
    }
}

TEST_CASE("A stopped engine's plane loses speed half as fast as the drag alone would take it") {
    const FlightParams p;
    const Aero a = aero_of(p);
    Body b = airborne(140.0f, 0.0f);
    b.engine_on = false;
    b.fuel = 0.0f;
    InputCommand level;
    level.level = AutoLevel::Off; // the nose stays level: only drag slows it
    fly(b, level, p, a, kTickSeconds, Handling{});
    CHECK(140.0f - b.speed_u_s ==
          doctest::Approx(0.5f * drag(a, p, 140.0f) * kTickSeconds).epsilon(0.02));
    CHECK(b.pitch_deg == doctest::Approx(0.0f));
}

TEST_CASE("Gliding, the pitch keys still work, and Assisted catches the nose near the glide") {
    const FlightParams p;
    const Aero a = aero_of(p);
    Body b = airborne(120.0f, 0.0f);
    b.engine_on = false;
    b.fuel = 0.0f;
    b.z = 200.0f;
    InputCommand down;
    down.pitch = -127;
    for (int i = 0; i < kTicksPerSecond / 2; ++i) {
        fly(b, down, p, a, kTickSeconds, Handling{});
    }
    CHECK(b.pitch_deg < -25.0f); // held: as far as you like
    InputCommand assisted;
    assisted.level = AutoLevel::Assisted;
    fly(b, assisted, p, a, kTickSeconds, Handling{});
    CHECK(b.pitch_deg < -25.0f); // let go far from the glide: it stays
    b.pitch_deg = sink_pitch_deg(a, p, b) - 3.0f;
    const float off = std::abs(b.pitch_deg - sink_pitch_deg(a, p, b));
    fly(b, assisted, p, a, kTickSeconds, Handling{});
    CHECK(std::abs(b.pitch_deg - sink_pitch_deg(a, p, b)) < off);
}

TEST_CASE("A stall's drop eases in, and still wins over held climb") {
    const Rules r;
    const PlaneRules& plane = r.planes[static_cast<std::size_t>(PlaneId::P26A)];
    Body b = new_plane(r, PlaneId::P26A, 1000.0f, 1000.0f, 0.0f);
    b.z = 500.0f;
    b.pitch_deg = 40.0f;
    b.speed_u_s = plane.flight.stall_u_s - 0.5f;
    b.throttle = 0.0f;
    InputCommand climb;
    climb.pitch = kAxisFull;
    const auto fly_ticks = [&](int ticks) {
        for (int i = 0; i < ticks; ++i) {
            fly(b, climb, plane.flight, plane.aero, kTickSeconds);
        }
    };
    fly_ticks(kTicksPerSecond * 3 / 10);
    CHECK(b.stalled);
    CHECK(b.pitch_deg > 30.0f); // gently at first
    fly_ticks(kTicksPerSecond * 12 / 10);
    CHECK(b.pitch_deg < 5.0f); // level within a second and a half
}

TEST_CASE("Holding Maneuver rolls twice as fast, so swapping sides takes half as long") {
    const FlightParams p;
    InputCommand left = cmd(-127, 0);
    left.tight = true;
    Body b = airborne(150.0f, 1.0f);
    b.bank_deg = p.tight_bank_deg; // hard right
    const Aero a = aero_of(p);
    for (int i = 0; i < kTicksPerSecond / 2; ++i) {
        fly(b, left, p, a, kTickSeconds);
    }
    CHECK(b.bank_deg == doctest::Approx(-p.tight_bank_deg)); // hard left in half a second
    // Without it, a normal turn's swap takes as long as before.
    Body plain = airborne(150.0f, 1.0f);
    plain.bank_deg = p.bank_deg;
    fly_for(plain, cmd(-127, 0), 0.25f, p);
    CHECK(plain.bank_deg == doctest::Approx(0.0f).epsilon(0.01));
}

TEST_CASE("A turn raises the stall speed by the square root of its load") {
    const FlightParams p;
    const float level = stall_speed_at(p, 0.0f);
    CHECK(level == doctest::Approx(p.stall_u_s));
    CHECK(stall_speed_at(p, 30.0f) == doctest::Approx(level * 1.0746f).epsilon(0.001));
    CHECK(stall_speed_at(p, -60.0f) == doctest::Approx(level * 1.4142f).epsilon(0.001));
    CHECK(stall_speed_at(p, 90.0f) == stall_speed_at(p, 60.0f));
    // Banked tight and slower than that, a plane that was flying stalls.
    const Aero a = aero_of(p);
    Body b = airborne(level * 1.2f, 0.5f);
    b.bank_deg = 60.0f;
    InputCommand turning;
    turning.turn = kAxisFull;
    turning.tight = true;
    fly(b, turning, p, a, kTickSeconds);
    CHECK(b.stalled);
}

TEST_CASE("The warning comes within its margin of the stall, and only before it") {
    const FlightParams p;
    Body b = airborne(p.stall_u_s + p.stall_warn_u_s + 0.5f, 0.5f);
    CHECK_FALSE(stall_warning(b, p));
    b.speed_u_s = p.stall_u_s + p.stall_warn_u_s - 0.5f;
    CHECK(stall_warning(b, p));
    b.stalled = true; // then it's the stall itself
    CHECK_FALSE(stall_warning(b, p));
    b.stalled = false;
    b.damage.going_down = true;
    CHECK_FALSE(stall_warning(b, p));
}

TEST_CASE("Hands off at low or no power, every fighter sinks gently instead of stalling") {
    const Rules r;
    for (const PlaneId id :
         {PlaneId::P12E,         PlaneId::P26A,        PlaneId::P36A,       PlaneId::Ar65E,
          PlaneId::He51B,        PlaneId::Bf109B,      PlaneId::Fury1,      PlaneId::Gauntlet2,
          PlaneId::Gladiator1,   PlaneId::Hurricane1,  PlaneId::Spitfire1,  PlaneId::Bf109E3,
          PlaneId::Bf109F4,      PlaneId::Fw190A3,     PlaneId::Bf110C,     PlaneId::Ju87D,
          PlaneId::P40B,         PlaneId::P40E,        PlaneId::F4F4,       PlaneId::P38F,
          PlaneId::Beaufighter1, PlaneId::Hurricane2c, PlaneId::Spitfire5b, PlaneId::A2N3,
          PlaneId::Ki10,         PlaneId::A5M4,        PlaneId::Ki27b,      PlaneId::A6M2,
          PlaneId::Ki43,         PlaneId::Ki44,        PlaneId::Ki45,       PlaneId::Ki61,
          PlaneId::A6M5,         PlaneId::Ki84,        PlaneId::N1K2}) {
        const PlaneRules& plane = r.planes[static_cast<std::size_t>(id)];
        const FlightParams& p = plane.flight;
        for (const float throttle : {0.0f, 0.2f}) {
            for (const AutoLevel level : {AutoLevel::On, AutoLevel::Assisted}) {
                CAPTURE(static_cast<int>(id));
                CAPTURE(throttle);
                CAPTURE(static_cast<int>(level));
                Body b = start_body(p, 1000.0f, 1000.0f, 0.0f);
                b.z = 400.0f;
                b.throttle = throttle;
                InputCommand hands_off;
                hands_off.level = level;
                bool stalled = false;
                bool warned = false;
                for (int i = 0; i < 40 * kTicksPerSecond; ++i) {
                    fly(b, hands_off, p, plane.aero, kTickSeconds);
                    stalled = stalled || b.stalled;
                    warned = warned || stall_warning(b, p);
                }
                CHECK_FALSE(stalled);
                CHECK_FALSE(warned); // it holds above the warning, too
                CHECK(b.speed_u_s ==
                      doctest::Approx(p.stall_u_s + p.stall_margin_u_s).epsilon(0.03));
                CHECK(b.z < 400.0f);
                CHECK(b.pitch_deg < -2.0f);
            }
        }
        // With power to spare it stays level.
        Body b = start_body(p, 1000.0f, 1000.0f, 0.0f);
        b.z = 400.0f;
        b.throttle = 0.6f;
        for (int i = 0; i < 40 * kTicksPerSecond; ++i) {
            fly(b, InputCommand{}, p, plane.aero, kTickSeconds);
        }
        CHECK(b.z == doctest::Approx(400.0f).epsilon(0.001));
    }
}

TEST_CASE("Assisted takes hold of a nose left high once slow; Off leaves it") {
    const Rules r;
    const PlaneRules& plane = r.planes[static_cast<std::size_t>(PlaneId::P26A)];
    const FlightParams& p = plane.flight;
    for (const AutoLevel level : {AutoLevel::Assisted, AutoLevel::Off}) {
        CAPTURE(static_cast<int>(level));
        Body b = start_body(p, 1000.0f, 1000.0f, 0.0f);
        b.z = 400.0f;
        b.pitch_deg = 20.0f;
        b.throttle = 0.5f;
        InputCommand hands_off;
        hands_off.level = level;
        bool stalled = false;
        for (int i = 0; i < 10 * kTicksPerSecond; ++i) {
            fly(b, hands_off, p, plane.aero, kTickSeconds);
            stalled = stalled || b.stalled;
        }
        CHECK(stalled == (level == AutoLevel::Off));
    }
}

TEST_CASE("Assist + Glide takes the nose from a left dive when slow or the engine's out") {
    const Rules r;
    const PlaneRules& plane = r.planes[static_cast<std::size_t>(PlaneId::P26A)];
    const FlightParams& p = plane.flight;
    const auto let_go = [&](AutoLevel level, float speed, bool engine, float seconds) {
        Body b = start_body(p, 1000.0f, 1000.0f, 0.0f);
        b.z = 500.0f;
        b.pitch_deg = -30.0f;
        b.speed_u_s = speed;
        b.throttle = 0.5f;
        b.engine_on = engine;
        b.fuel = engine ? 1.0f : 0.0f;
        InputCommand hands_off;
        hands_off.level = level;
        for (int i = 0; i < static_cast<int>(seconds * kTicksPerSecond); ++i) {
            fly(b, hands_off, p, plane.aero, kTickSeconds);
        }
        return b;
    };
    const float slow = p.stall_u_s + 4.0f;
    CHECK(let_go(AutoLevel::AssistGlide, slow, true, 1.0f).pitch_deg > -6.0f);
    CHECK(let_go(AutoLevel::Assisted, slow, true, 1.0f).pitch_deg == doctest::Approx(-30.0f));
    // Fast and powered, a dive is left alone.
    CHECK(let_go(AutoLevel::AssistGlide, 150.0f, true, 1.0f).pitch_deg == doctest::Approx(-30.0f));
    // Engine out, it levels from a fast dive, then glides gently without stalling.
    CHECK(let_go(AutoLevel::AssistGlide, 150.0f, false, 1.0f).pitch_deg > -1.0f);
    const Body glided = let_go(AutoLevel::AssistGlide, 150.0f, false, 30.0f);
    CHECK_FALSE(glided.stalled);
    CHECK(glided.speed_u_s == doctest::Approx(p.stall_u_s + p.stall_margin_u_s).epsilon(0.05));
    // The pitch keys still rule.
    Body b = let_go(AutoLevel::AssistGlide, 150.0f, false, 1.0f);
    InputCommand dive;
    dive.level = AutoLevel::AssistGlide;
    dive.pitch = -kAxisFull;
    for (int i = 0; i < kTicksPerSecond / 3; ++i) {
        fly(b, dive, p, plane.aero, kTickSeconds);
    }
    CHECK(b.pitch_deg < -15.0f);
}

TEST_CASE("Joystick Relative flies as On: a centred stick levels, or flies the glide (#325)") {
    const Rules r;
    const PlaneRules& plane = r.planes[static_cast<std::size_t>(PlaneId::P26A)];
    const FlightParams& p = plane.flight;
    const auto let_go = [&](AutoLevel level, float pitch, float speed, bool engine) {
        Body b = start_body(p, 1000.0f, 1000.0f, 0.0f);
        b.z = 500.0f;
        b.pitch_deg = pitch;
        b.speed_u_s = speed;
        b.throttle = 0.5f;
        b.engine_on = engine;
        b.fuel = engine ? 1.0f : 0.0f;
        InputCommand hands_off;
        hands_off.level = level;
        for (int i = 0; i < 3 * kTicksPerSecond; ++i) {
            fly(b, hands_off, p, plane.aero, kTickSeconds);
        }
        return b;
    };
    // Level from a climb or a dive, and to the glide when slow or with the engine out: in every
    // case exactly where On puts it.
    for (const auto& [pitch, speed, engine] :
         {std::tuple{20.0f, 150.0f, true}, std::tuple{-30.0f, 150.0f, true},
          std::tuple{-30.0f, p.stall_u_s + 4.0f, true}, std::tuple{-30.0f, 150.0f, false}}) {
        CAPTURE(pitch);
        CAPTURE(engine);
        const Body joystick = let_go(AutoLevel::Joystick, pitch, speed, engine);
        const Body on = let_go(AutoLevel::On, pitch, speed, engine);
        CHECK(joystick.pitch_deg == on.pitch_deg);
        CHECK(joystick.speed_u_s == on.speed_u_s);
        CHECK(joystick.z == on.z);
    }
    CHECK(let_go(AutoLevel::Joystick, 20.0f, 150.0f, true).pitch_deg ==
          doctest::Approx(0.0f).epsilon(0.01));
}

TEST_CASE("The pad's stick sets the nose's angle whatever the auto-leveling (#325)") {
    const FlightParams p;
    for (const AutoLevel level : {AutoLevel::On, AutoLevel::Assisted, AutoLevel::AssistGlide,
                                  AutoLevel::Off, AutoLevel::Joystick}) {
        CAPTURE(static_cast<int>(level));
        Body b = airborne(150.0f, 1.0f);
        b.z = 60.0f;
        InputCommand half = cmd(0, -64);
        half.pitch_follows = true;
        half.level = level;
        fly_for(b, half, 2.0f, p);
        CHECK(b.pitch_deg == doctest::Approx(-64.0f / 127.0f * 40.0f)); // held at the stick's angle
    }
}

TEST_CASE("A forced stall recovers on its own once you let go, and doesn't come back") {
    const Rules r;
    for (const PlaneId id :
         {PlaneId::P12E,         PlaneId::P26A,        PlaneId::P36A,       PlaneId::Ar65E,
          PlaneId::He51B,        PlaneId::Bf109B,      PlaneId::Fury1,      PlaneId::Gauntlet2,
          PlaneId::Gladiator1,   PlaneId::Hurricane1,  PlaneId::Spitfire1,  PlaneId::Bf109E3,
          PlaneId::Bf109F4,      PlaneId::Fw190A3,     PlaneId::Bf110C,     PlaneId::Ju87D,
          PlaneId::P40B,         PlaneId::P40E,        PlaneId::F4F4,       PlaneId::P38F,
          PlaneId::Beaufighter1, PlaneId::Hurricane2c, PlaneId::Spitfire5b, PlaneId::A2N3,
          PlaneId::Ki10,         PlaneId::A5M4,        PlaneId::Ki27b,      PlaneId::A6M2,
          PlaneId::Ki43,         PlaneId::Ki44,        PlaneId::Ki45,       PlaneId::Ki61,
          PlaneId::A6M5,         PlaneId::Ki84,        PlaneId::N1K2}) {
        CAPTURE(static_cast<int>(id));
        const PlaneRules& plane = r.planes[static_cast<std::size_t>(id)];
        const FlightParams& p = plane.flight;
        Body b = start_body(p, 1000.0f, 1000.0f, 0.0f);
        b.z = 400.0f;
        b.throttle = 0.2f;
        InputCommand climb;
        climb.pitch = kAxisFull;
        for (int i = 0; i < 20 * kTicksPerSecond && !b.stalled; ++i) {
            fly(b, climb, p, plane.aero, kTickSeconds);
        }
        REQUIRE(b.stalled);
        int stalls = 1;
        for (int i = 0; i < 30 * kTicksPerSecond; ++i) {
            const bool was = b.stalled;
            fly(b, InputCommand{}, p, plane.aero, kTickSeconds);
            stalls += !was && b.stalled ? 1 : 0;
        }
        CHECK_FALSE(b.stalled);
        CHECK(stalls == 1);
    }
}

TEST_CASE("The plane turns as far as it's banked, so reversing passes through level") {
    const FlightParams p;
    const Aero a = aero_of(p);
    Body b = airborne(p.best_turn_u_s, 1.0f);
    fly_for(b, cmd(127, 0), 1.0f, p);
    REQUIRE(b.bank_deg == doctest::Approx(p.bank_deg));
    // Reverse: it keeps turning right while still banked right, less and less.
    float last = 360.0f;
    while (b.bank_deg > 0.0f) {
        const float before = b.heading_deg;
        fly(b, cmd(-127, 0), p, a, kTickSeconds);
        const float turned = std::fmod(b.heading_deg - before + 540.0f, 360.0f) - 180.0f;
        if (b.bank_deg > 0.0f) {
            CHECK(turned > 0.0f);
            CHECK(turned < last);
            last = turned;
        }
    }
    // Past level it turns left.
    const float level = b.heading_deg;
    fly_for(b, cmd(-127, 0), 0.1f, p);
    CHECK(std::fmod(b.heading_deg - level + 540.0f, 360.0f) - 180.0f < 0.0f);
}

TEST_CASE("Rolling into a turn takes a quarter second; the full rate is as before") {
    const FlightParams p;
    const Aero a = aero_of(p);
    Body b = airborne(p.best_turn_u_s, 1.0f);
    fly(b, cmd(127, 0), p, a, kTickSeconds);
    CHECK(b.heading_deg < 0.1f * p.turn_rate_deg_s * kTickSeconds * 1.5f);
    fly_for(b, cmd(127, 0), 0.5f, p);
    const float before = b.heading_deg;
    const float rate = turn_rate(p, b.speed_u_s);
    fly(b, cmd(127, 0), p, a, kTickSeconds);
    CHECK(b.heading_deg - before == doctest::Approx(rate * kTickSeconds).epsilon(0.01));
    CHECK(turn_lean(p.tight_bank_deg, p) == doctest::Approx(p.tight_turn));
    CHECK(turn_lean(-p.bank_deg, p) == doctest::Approx(-1.0f));
    CHECK(turn_lean(0.0f, p) == doctest::Approx(0.0f));
}

TEST_CASE("Letting go, the plane turns on a little as it rolls level") {
    const FlightParams p;
    Body b = airborne(p.best_turn_u_s, 1.0f);
    fly_for(b, cmd(127, 0), 1.0f, p);
    const float from = b.heading_deg;
    const float rate = turn_rate(p, b.speed_u_s); // at the speed it's let go
    fly_for(b, cmd(0, 0), 1.0f, p);
    CHECK(b.bank_deg == doctest::Approx(0.0f));
    // About half the full rate over the quarter second it takes to roll level.
    const float on = std::fmod(b.heading_deg - from + 540.0f, 360.0f) - 180.0f;
    CHECK(on == doctest::Approx(0.5f * rate * p.bank_deg / p.bank_rate_deg_s).epsilon(0.1));
}

namespace {
// A plane with dive brakes (design/flight.md, Dive brakes): the P-26A's flight with brakes that
// hold 140 u/s, and a body diving at `pitch` degrees.
FlightParams braked() {
    const Rules r;
    FlightParams p = r.planes[static_cast<std::size_t>(PlaneId::P26A)].flight;
    p.dive_brake_u_s = 140.0f;
    return p;
}
Body diving(const FlightParams& p, float pitch, float speed) {
    Body b = start_body(p, 1000.0f, 1000.0f, 0.0f);
    b.z = 400.0f;
    b.pitch_deg = pitch;
    b.speed_u_s = speed;
    b.throttle = 1.0f;
    return b;
}
} // namespace

TEST_CASE("Dive brakes: Space with the nose 20 degrees down locks the dive and holds its speed") {
    const FlightParams p = braked();
    const Aero a = aero_of(p);
    InputCommand brakes = cmd(0, kAxisFull); // pulling up: the brakes hold the nose anyway
    brakes.tight = true;
    Body b = diving(p, -30.0f, 120.0f);
    for (int i = 0; i < 10 * kTicksPerSecond; ++i) {
        fly(b, brakes, p, a, kTickSeconds);
        REQUIRE(b.speed_u_s <= p.dive_brake_u_s + 0.001f);
    }
    CHECK(b.pitch_deg == doctest::Approx(-30.0f));
    CHECK(b.speed_u_s == doctest::Approx(p.dive_brake_u_s)); // full throttle downhill: held there

    // Faster than the brakes hold: they shed the extra at dive_brake_decel, then hold.
    Body fast = diving(p, -35.0f, 200.0f);
    fly(fast, brakes, p, a, kTickSeconds);
    CHECK(fast.speed_u_s == doctest::Approx(200.0f - p.dive_brake_decel * kTickSeconds));
    fly_for(fast, brakes, 3.0f, p);
    CHECK(fast.speed_u_s == doctest::Approx(p.dive_brake_u_s));

    // The pad's stick can't move a locked dive either.
    InputCommand stick = brakes;
    stick.pitch_follows = true;
    fly_for(b, stick, 0.5f, p);
    CHECK(b.pitch_deg == doctest::Approx(-30.0f));

    // Letting go gives the nose back.
    fly_for(b, cmd(0, kAxisFull), 0.25f, p);
    CHECK(b.pitch_deg > -30.0f + 5.0f);
}

TEST_CASE("Dive brakes: it still banks and turns, as a plain turn, not Maneuver's") {
    const FlightParams p = braked();
    InputCommand brakes = cmd(kAxisFull, 0);
    brakes.tight = true;
    Body b = diving(p, -25.0f, 130.0f);
    const float from = b.heading_deg;
    fly_for(b, brakes, 1.0f, p);
    CHECK(b.bank_deg == doctest::Approx(p.bank_deg)); // the plain bank, not the tight one
    CHECK(std::fmod(b.heading_deg - from + 360.0f, 360.0f) > 5.0f);
    CHECK(b.pitch_deg == doctest::Approx(-25.0f));
}

TEST_CASE("Dive brakes: above 20 degrees down, or on a plane without them, Space is Maneuver") {
    InputCommand pull = cmd(0, kAxisFull);
    pull.tight = true;
    // Above the angle: the stick moves the nose.
    const FlightParams p = braked();
    Body shallow = diving(p, -10.0f, 130.0f);
    fly_for(shallow, pull, 0.1f, p);
    CHECK(shallow.pitch_deg > -10.0f);
    // No brakes: the same steep dive answers the stick.
    FlightParams none = p;
    none.dive_brake_u_s = 0.0f;
    Body steep = diving(none, -30.0f, 130.0f);
    fly_for(steep, pull, 0.1f, none);
    CHECK(steep.pitch_deg > -30.0f);
}

TEST_CASE("Dive brakes hold the plane's own dive speed, from its real figure") {
    const Rules r;
    PlaneType t = plane_type(PlaneId::P26A);
    CHECK(derive_flight(t, r.flight, r.scale).dive_brake_u_s == 0.0f); // it had none
    t.dive_brake_mph = 335.0f;
    CHECK(derive_flight(t, r.flight, r.scale).dive_brake_u_s ==
          doctest::Approx(335.0f * r.scale.u_per_mph));
}

TEST_CASE("Of the roster, only the Ju 87D and the F4U-1D have dive brakes, holding their real "
          "335 and 325 mph (#246, #247)") {
    const Rules r;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        CAPTURE(std::string(plane_type(id).id));
        const float want = id == PlaneId::Ju87D   ? 335.0f * r.scale.u_per_mph
                           : id == PlaneId::F4U1D ? 325.0f * r.scale.u_per_mph // its lowered wheels
                                                  : 0.0f;
        CHECK(r.planes[static_cast<std::size_t>(i)].flight.dive_brake_u_s == doctest::Approx(want));
        // Its brakes hold below the dive limit the game gives it, as the real ones did.
        CHECK(r.planes[static_cast<std::size_t>(i)].flight.dive_brake_u_s <=
              r.planes[static_cast<std::size_t>(i)].flight.dive_limit_u_s);
    }
}
