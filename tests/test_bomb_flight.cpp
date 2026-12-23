#include "core/bomb_flight.hpp"

#include <cmath>
#include <cstddef>

#include "core/blast_listen.hpp"
#include "core/engine_listen.hpp"
#include "core/sound_space.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

// Where you are, and how fast you're heard to move.
SoundPoint you(const BombFlight& f, const SoundParams& p) {
    return body_point(f.world().bodies[0], p);
}

} // namespace

TEST_CASE("On the bombs' test flight what you hear by moves as the plane really does") {
    const Rules rules;
    const SoundParams p;
    BombFlight f(20.0f, BombFlight::kCruise);
    const SoundPoint before = you(f, p);
    for (int t = 0; t < kTicksPerSecond; ++t) {
        f.tick(rules);
    }
    const SoundPoint after = you(f, p);
    // A second's flight: its places a second apart, and the velocity Doppler is worked out from.
    CHECK(after.vx == doctest::Approx(after.x - before.x).epsilon(0.001));
    CHECK(std::abs(after.vy - (after.y - before.y)) < 0.001f);
    CHECK(std::abs(after.vz - (after.z - before.z)) < 0.001f);
    CHECK(after.vx == doctest::Approx(BombFlight::kCruise));
    CHECK(f.world().bodies[0].z == 20.0f);
}

TEST_CASE("A bomb level with you on your own course has no Doppler, whichever side it's on") {
    const Rules rules;
    const SoundParams p;
    for (const float along : {-60.0f, 0.0f, 60.0f}) {
        for (const float across : {-60.0f, 60.0f}) {
            CAPTURE(along);
            CAPTURE(across);
            BombFlight f(20.0f, BombFlight::kCruise);
            f.tick(rules);
            f.drop(rules, 500.0f, along, across, 1);
            Bomb m = f.world().bombs.back();
            m.z = 20.0f; // level with you, not yet falling
            const SoundPoint at{m.x, m.y, m.z, m.vx, m.vy, 0.0f};
            CHECK(doppler_ratio(you(f, p), at, p) == doctest::Approx(1.0f).epsilon(1e-5));
            // And so its rush is at its own airspeed's pitch.
            const Listener l = f.listener(HearMode::Arcade);
            const Ear ear = ear_of(f.world().bodies, l, p);
            const float gravity = rules.flight.gravity;
            const float u_per_mph = rules.scale.u_per_mph;
            const VoiceParams heard = rush_heard(m, 500.0f, gravity, u_per_mph, ear, l, p);
            CHECK(heard.pitch ==
                  doctest::Approx(rush_pitch(bomb_air(m, gravity, u_per_mph).speed, 500.0f))
                      .epsilon(1e-5));
        }
    }
}

TEST_CASE("The test flight's bombs fall by the game's rule, and each bursts once where it lands") {
    const Rules rules;
    BombFlight f(20.0f, BombFlight::kCruise);
    f.drop(rules, 250.0f);
    f.drop_past(rules, 500.0f, 4000.0f);
    CHECK(f.world().bombs[0].owner == 0);
    CHECK(f.world().bombs[1].owner == 1);
    CHECK(f.world().bombs[1].z == doctest::Approx(100.0f)); // 5,000 ft
    f.burst(rules, 100.0f);
    int blasts = 0;
    for (int t = 0; t < 3 * kTicksPerSecond; ++t) {
        f.tick(rules);
        for (const Event& e : f.world().events) {
            CHECK(e.kind == EventKind::Blast);
            CHECK(e.damage > 0.0f);
            ++blasts;
        }
        CHECK(f.world().events.size() <= 1);
    }
    CHECK(blasts == 3);
    CHECK(f.world().bombs.empty());
}
