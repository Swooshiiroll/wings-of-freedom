#include "core/engine_revs.hpp"

#include <cmath>
#include <cstdint>

#include "core/planes.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr auto kSecond = static_cast<std::uint32_t>(kTicksPerSecond);

RevsInput at(float throttle) {
    RevsInput in;
    in.throttle = throttle;
    return in;
}

} // namespace

TEST_CASE("Revs: they scale with the throttle, full throttle the highest") {
    const RevsParams p;
    const auto aim = [&](float throttle) { return revs_aim(at(throttle), true, p); };
    CHECK(revs_aim(at(1.0f), false, p) == 0.0f); // stopped
    CHECK(aim(0.0f) == doctest::Approx(p.idle_share));
    CHECK(aim(0.3f) == doctest::Approx(p.idle_share + 0.3f * (1.0f - p.idle_share)));
    CHECK(aim(0.5f) == doctest::Approx(p.idle_share + 0.5f * (1.0f - p.idle_share)));
    CHECK(aim(1.0f) == doctest::Approx(1.0f));
    // Every step up in throttle is a step up in revs: no governor holding them flat.
    for (int t = 1; t <= 10; ++t) {
        CAPTURE(t);
        CHECK(aim(static_cast<float>(t) / 10.0f) > aim(static_cast<float>(t - 1) / 10.0f));
    }
    // Never past full throttle's, whatever comes in.
    CHECK(aim(1.5f) == doctest::Approx(1.0f));
    CHECK(aim(-0.5f) == doctest::Approx(p.idle_share));
    RevsParams odd;
    odd.idle_share = 2.0f; // out of range: held to rated
    CHECK(revs_aim(at(0.0f), true, odd) == doctest::Approx(1.0f));
}

TEST_CASE("Revs: an engine's load is its throttle while it runs") {
    CHECK(engine_load(0.7f, true) == doctest::Approx(0.7f));
    CHECK(engine_load(0.7f, false) == 0.0f);
    CHECK(engine_load(1.5f, true) == doctest::Approx(1.0f));
}

TEST_CASE("Revs: they settle on a new aim over settle_s, and start on it") {
    const RevsParams p;
    EngineRevs revs;
    RevsInput in = at(0.0f);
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
    RevsInput in = at(0.0f);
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
    RevsInput in = at(1.0f);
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
    Body b;
    b.type = static_cast<std::uint8_t>(PlaneId::Spitfire9);
    b.throttle = 0.6f;
    RevsInput in = revs_input(b);
    CHECK(in.throttle == doctest::Approx(0.6f));
    CHECK(in.running[0]);
    CHECK_FALSE(in.running[1]); // one engine
    b.engine_on = false;
    CHECK_FALSE(revs_input(b).running[0]);
    b.engine_on = true;
    b.damage.engine = 0.0f; // shot out
    CHECK_FALSE(revs_input(b).running[0]);

    Body twin;
    twin.type = static_cast<std::uint8_t>(PlaneId::Bf110C);
    twin.damage.engines = 2;
    twin.damage.engine2 = 40.0f;
    const RevsInput both = revs_input(twin);
    CHECK(both.running[0]);
    CHECK(both.running[1]);
    twin.damage.engine2 = 0.0f; // the right engine shot out
    const RevsInput one = revs_input(twin);
    CHECK(one.running[0]);
    CHECK_FALSE(one.running[1]);
    twin.engine_on = false; // both switched off
    const RevsInput off = revs_input(twin);
    CHECK_FALSE(off.running[0]);
    CHECK_FALSE(off.running[1]);
}

TEST_CASE("Revs: running is one rule for the tachometer and the sound: flying and switched on") {
    // design/sound_engine_model.md, step 4, Running: an engine heard only while flying is the
    // needle's rule too, so after a crash, or home, both read stopped.
    Body b;
    b.type = static_cast<std::uint8_t>(PlaneId::Spitfire9);
    CHECK(engine_running(b));
    CHECK(revs_input(b).running[0]);
    for (const Outcome o : {Outcome::Crashed, Outcome::ReturnedHome, Outcome::ShotDown}) {
        b.outcome = o;
        CHECK_FALSE(engine_running(b));
        CHECK_FALSE(revs_input(b).running[0]);
    }
    b.outcome = Outcome::Flying;
    b.engine_on = false;
    CHECK_FALSE(engine_running(b));
}

TEST_CASE("Revs: each engine's own idle, its spec's over its rated rpm, else the tuning's") {
    // design/sound_engine_model.md, step 4, Idle: the needle and the sound idle together.
    const RevsParams p;
    CHECK(idle_share_of(600, 3000, p.idle_share) == doctest::Approx(0.2f));
    CHECK(idle_share_of(550, 2700, p.idle_share) == doctest::Approx(550.0f / 2700.0f));
    CHECK(idle_share_of(0, 3000, p.idle_share) == doctest::Approx(p.idle_share)); // no spec
    CHECK(idle_share_of(600, 0, p.idle_share) == doctest::Approx(p.idle_share));  // the jet
    RevsInput in = at(0.0f);
    in.idle_share = 0.2f;
    CHECK(revs_aim(in, true, p) == doctest::Approx(0.2f));
    in.throttle = 0.5f;
    CHECK(revs_aim(in, true, p) == doctest::Approx(0.6f));
    in.throttle = 1.0f;
    CHECK(revs_aim(in, true, p) == doctest::Approx(1.0f));
    CHECK(revs_aim(in, false, p) == 0.0f);
    // Left below 0, the tuning's.
    in.idle_share = -1.0f;
    in.throttle = 0.0f;
    CHECK(revs_aim(in, true, p) == doctest::Approx(p.idle_share));
}
