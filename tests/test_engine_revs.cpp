#include "core/engine_revs.hpp"

#include <cmath>
#include <cstdint>
#include <initializer_list>

#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr auto kSecond = static_cast<std::uint32_t>(kTicksPerSecond);

// A plane levelling off at 100 u/s, its dive limit 160.
RevsInput flying(PropKind prop, float throttle, float speed_u_s) {
    RevsInput in;
    in.prop = prop;
    in.throttle = throttle;
    in.speed_u_s = speed_u_s;
    in.level_u_s = 100.0f;
    in.dive_u_s = 160.0f;
    return in;
}

} // namespace

TEST_CASE("Revs: fixed props on the planes the owner named, constant-speed on the rest") {
    for (const PlaneId fixed :
         {PlaneId::P12E, PlaneId::P26A, PlaneId::He51B, PlaneId::Ar65E, PlaneId::Bf109B,
          PlaneId::Fury1, PlaneId::Gladiator1, PlaneId::Gauntlet2, PlaneId::Heyford, PlaneId::Do23G,
          PlaneId::B6A}) {
        CAPTURE(static_cast<int>(fixed));
        CHECK(prop_kind(fixed) == PropKind::Fixed);
    }
    // The game's Hurricane I and Spitfire I are the 1940 Rotol standard (design/planes).
    for (const PlaneId governed : {PlaneId::Hurricane1, PlaneId::Spitfire1, PlaneId::Spitfire9,
                                   PlaneId::P51D, PlaneId::Bf109E3, PlaneId::B10B}) {
        CAPTURE(static_cast<int>(governed));
        CHECK(prop_kind(governed) == PropKind::ConstantSpeed);
    }
}

TEST_CASE("Revs: a constant-speed prop holds rated once the throttle opens, and overspeeds in a "
          "dive") {
    const RevsParams p;
    const auto aim = [&](float throttle, float speed) {
        return revs_aim(flying(PropKind::ConstantSpeed, throttle, speed), true, p);
    };
    CHECK(revs_aim(flying(PropKind::ConstantSpeed, 1.0f, 100.0f), false, p) == 0.0f); // stopped
    CHECK(aim(0.0f, 80.0f) == doctest::Approx(p.idle_share));
    CHECK(aim(0.5f * p.govern_from, 80.0f) == doctest::Approx(0.5f + 0.5f * p.idle_share));
    // Governed: rated from govern_from up, whatever the throttle and below the level top speed.
    CHECK(aim(p.govern_from, 80.0f) == doctest::Approx(1.0f));
    CHECK(aim(0.6f, 50.0f) == doctest::Approx(1.0f));
    CHECK(aim(1.0f, 100.0f) == doctest::Approx(1.0f));
    // A dive: over rated as the airspeed goes from the level top speed to the dive limit.
    CHECK(aim(1.0f, 130.0f) == doctest::Approx(1.0f + 0.5f * p.overspeed));
    CHECK(aim(1.0f, 160.0f) == doctest::Approx(1.0f + p.overspeed));
    CHECK(aim(1.0f, 400.0f) == doctest::Approx(1.0f + p.overspeed));
    // Closed in a dive: idling, no overspeed.
    CHECK(aim(0.0f, 160.0f) == doctest::Approx(p.idle_share));
}

TEST_CASE("Revs: odd numbers stay sane") {
    // govern_from 0: governed from any opening, but still idling when closed.
    RevsParams at_once;
    at_once.govern_from = 0.0f;
    CHECK(revs_aim(flying(PropKind::ConstantSpeed, 0.0f, 80.0f), true, at_once) ==
          doctest::Approx(at_once.idle_share));
    CHECK(revs_aim(flying(PropKind::ConstantSpeed, 0.01f, 80.0f), true, at_once) ==
          doctest::Approx(1.0f));
    const RevsParams p;
    // A dive limit at or below the level top speed: no overspeed below it, and no division by 0.
    RevsInput flat = flying(PropKind::ConstantSpeed, 1.0f, 100.0f);
    flat.dive_u_s = 90.0f;
    CHECK(revs_aim(flat, true, p) == doctest::Approx(1.0f));
    flat.speed_u_s = 100.5f;
    CHECK(revs_aim(flat, true, p) == doctest::Approx(1.0f + 0.5f * p.overspeed));
    // No top speed (a plane with no flight numbers): taken as 1 u/s, finite either way.
    RevsInput none = flying(PropKind::Fixed, 1.0f, 0.0f);
    none.level_u_s = 0.0f;
    CHECK(revs_aim(none, true, p) == doctest::Approx(1.0f - p.fixed_wind));
    none.prop = PropKind::ConstantSpeed;
    CHECK(revs_aim(none, true, p) == doctest::Approx(1.0f));
    // Flying backwards (never in flight; a sheet's posed plane might): a fixed prop idles.
    RevsInput back = flying(PropKind::Fixed, 0.0f, -50.0f);
    CHECK(revs_aim(back, true, p) == doctest::Approx(p.idle_share));
}

TEST_CASE("Revs: a fixed prop follows the throttle and the airspeed, revving in a dive") {
    const RevsParams p;
    const auto aim = [&](float throttle, float speed) {
        return revs_aim(flying(PropKind::Fixed, throttle, speed), true, p);
    };
    CHECK(revs_aim(flying(PropKind::Fixed, 1.0f, 100.0f), false, p) == 0.0f); // stopped
    CHECK(aim(1.0f, 100.0f) == doctest::Approx(1.0f)); // full and level, at its top speed
    CHECK(aim(0.0f, 100.0f) == doctest::Approx(p.idle_share));
    CHECK(aim(0.5f, 100.0f) == doctest::Approx(p.idle_share + 0.5f * (1.0f - p.idle_share)));
    // A climb at full throttle, slow: below rated.
    CHECK(aim(1.0f, 60.0f) == doctest::Approx(1.0f - 0.4f * p.fixed_wind));
    // A dive: past rated, up to fixed_most.
    CHECK(aim(1.0f, 120.0f) == doctest::Approx(1.0f + 0.2f * p.fixed_wind));
    CHECK(aim(1.0f, 160.0f) == doctest::Approx(p.fixed_most));
    // Never below idle while it runs, even closed and slow.
    CHECK(aim(0.0f, 20.0f) == doctest::Approx(p.idle_share));
    // Closed in a dive: windmilling above idle.
    CHECK(aim(0.0f, 160.0f) > p.idle_share);
}

TEST_CASE("Revs: an engine's load is its throttle while it runs") {
    CHECK(engine_load(0.7f, true) == doctest::Approx(0.7f));
    CHECK(engine_load(0.7f, false) == 0.0f);
    CHECK(engine_load(1.5f, true) == doctest::Approx(1.0f));
}

TEST_CASE("Revs: they settle on a new aim over settle_s, and start on it") {
    const RevsParams p;
    EngineRevs revs;
    RevsInput in = flying(PropKind::ConstantSpeed, 0.0f, 80.0f);
    revs.update(in, 100u, p);
    CHECK(revs.revs(0) == doctest::Approx(p.idle_share)); // the first update: on the aim
    CHECK(revs.revs(1) == 0.0f);                          // no second engine
    in.throttle = 1.0f;
    revs.update(in, 100u, p); // the same tick again: no change
    CHECK(revs.revs(0) == doctest::Approx(p.idle_share));
    const auto third = static_cast<std::uint32_t>(
        std::lround(p.settle_s / 3.0f * static_cast<float>(kTicksPerSecond)));
    revs.update(in, 100u + third, p); // one time constant: about 63% of the way
    const float gone = (revs.revs(0) - p.idle_share) / (1.0f - p.idle_share);
    CHECK(gone == doctest::Approx(0.632f).epsilon(0.03));
    revs.update(in, 100u + kSecond, p); // settle_s (1 s): 95% of the way, not all of it
    const float most = (revs.revs(0) - p.idle_share) / (1.0f - p.idle_share);
    CHECK(most == doctest::Approx(0.95f).epsilon(0.01));
    CHECK(revs.revs(0) < 1.0f);
    // Stopped, it spins down rather than dropping to 0 at once.
    in.running = {false, false};
    revs.update(in, 101u + kSecond, p);
    CHECK(revs.revs(0) > 0.5f);
    for (std::uint32_t t = 102u + kSecond; t < 100u + 4u * kSecond; ++t) {
        revs.update(in, t, p);
    }
    CHECK(revs.revs(0) < 0.01f);
}

TEST_CASE("Revs: a break, or the ticks going back, starts afresh on the aim") {
    const RevsParams p;
    RevsInput in = flying(PropKind::ConstantSpeed, 0.0f, 80.0f);
    EngineRevs gap;
    gap.update(in, 0u, p);
    in.throttle = 1.0f;
    gap.update(in, 2u * kSecond, p); // more than a second later
    CHECK(gap.revs(0) == doctest::Approx(1.0f));
    EngineRevs back;
    in.throttle = 0.0f;
    back.update(in, 500u, p);
    in.throttle = 1.0f;
    back.update(in, 10u, p); // a new run
    CHECK(back.revs(0) == doctest::Approx(1.0f));
}

TEST_CASE("Revs: a twin's engines each follow their own") {
    const RevsParams p;
    RevsInput in = flying(PropKind::ConstantSpeed, 1.0f, 80.0f);
    in.running = {true, true};
    EngineRevs revs;
    revs.update(in, 0u, p);
    CHECK(revs.revs(0) == doctest::Approx(1.0f));
    CHECK(revs.revs(1) == doctest::Approx(1.0f));
    in.running = {true, false}; // the right engine stops
    for (std::uint32_t t = 1u; t <= 3u * kSecond; ++t) {
        revs.update(in, t, p);
    }
    CHECK(revs.revs(0) == doctest::Approx(1.0f));
    CHECK(revs.revs(1) < 0.01f);
    CHECK(revs.all()[1] == revs.revs(1));
}

TEST_CASE("Revs: what a plane's state gives them") {
    const Rules rules;
    Body b;
    b.type = static_cast<std::uint8_t>(PlaneId::P26A);
    b.throttle = 0.6f;
    b.speed_u_s = 90.0f;
    const PlaneRules& pr = plane_of(rules, b);
    RevsInput in = revs_input(b, pr);
    CHECK(in.prop == PropKind::Fixed);
    CHECK(in.throttle == doctest::Approx(0.6f));
    CHECK(in.speed_u_s == doctest::Approx(90.0f));
    CHECK(in.level_u_s == doctest::Approx(pr.flight.max_level_u_s));
    CHECK(in.dive_u_s == doctest::Approx(pr.flight.dive_limit_u_s));
    CHECK(in.running[0]);
    CHECK_FALSE(in.running[1]); // one engine
    b.engine_on = false;
    CHECK_FALSE(revs_input(b, pr).running[0]);
    b.engine_on = true;
    b.damage.engine = 0.0f; // shot out
    CHECK_FALSE(revs_input(b, pr).running[0]);

    Body twin;
    twin.type = static_cast<std::uint8_t>(PlaneId::Bf110C);
    twin.damage.engines = 2;
    twin.damage.engine2 = 40.0f;
    const RevsInput both = revs_input(twin, plane_of(rules, twin));
    CHECK(both.prop == PropKind::ConstantSpeed);
    CHECK(both.running[0]);
    CHECK(both.running[1]);
    twin.damage.engine2 = 0.0f; // the right engine shot out
    const RevsInput one = revs_input(twin, plane_of(rules, twin));
    CHECK(one.running[0]);
    CHECK_FALSE(one.running[1]);
    twin.engine_on = false; // both switched off
    const RevsInput off = revs_input(twin, plane_of(rules, twin));
    CHECK_FALSE(off.running[0]);
    CHECK_FALSE(off.running[1]);
}
