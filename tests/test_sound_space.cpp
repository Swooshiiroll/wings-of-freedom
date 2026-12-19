#include "core/sound_space.hpp"

#include <cmath>
#include <string>

#include "core/tuning.hpp"

#include <doctest/doctest.h>

using namespace wof;

TEST_CASE("A sound pans by where it is on screen: pan_edge at an edge, fully further out") {
    const SoundParams p; // pan_edge 0.8
    CHECK(sound_pan(960.0f, 1920.0f, p) == doctest::Approx(0.0f));
    CHECK(sound_pan(1920.0f, 1920.0f, p) == doctest::Approx(0.8f));
    CHECK(sound_pan(0.0f, 1920.0f, p) == doctest::Approx(-0.8f));
    CHECK(sound_pan(480.0f, 1920.0f, p) == doctest::Approx(-0.4f));
    CHECK(sound_pan(2400.0f, 1920.0f, p) == doctest::Approx(1.0f)); // past 1.25 half-widths
    CHECK(sound_pan(-5000.0f, 1920.0f, p) == doctest::Approx(-1.0f));
    CHECK(sound_pan(100.0f, 0.0f, p) == doctest::Approx(0.0f)); // no view: the middle
    SoundParams wide = p;
    wide.pan_edge = 1.0f;
    CHECK(sound_pan(1920.0f, 1920.0f, wide) == doctest::Approx(1.0f));
}

TEST_CASE("A sound is half as loud at falloff_u, fading to nothing by range_u") {
    const SoundParams p; // falloff 400, range 6000
    CHECK(distance_gain(0.0f, p) == doctest::Approx(1.0f));
    CHECK(distance_gain(400.0f, p) == doctest::Approx(0.5f));
    CHECK(distance_gain(1200.0f, p) == doctest::Approx(0.25f));
    CHECK(distance_gain(3600.0f, p) == doctest::Approx(0.1f));
    // The last quarter of the range fades it out: halfway through it, half of 1 / distance.
    CHECK(distance_gain(5250.0f, p) == doctest::Approx(400.0f / 5650.0f * 0.5f));
    CHECK(distance_gain(6000.0f, p) == doctest::Approx(0.0f));
    CHECK(distance_gain(9000.0f, p) == doctest::Approx(0.0f));
    float last = 2.0f;
    for (float d = 0.0f; d <= 6000.0f; d += 50.0f) {
        CAPTURE(d);
        CHECK(distance_gain(d, p) < last); // only ever quieter further out
        last = distance_gain(d, p);
    }
}

TEST_CASE("Height apart counts height_factor times a distance across") {
    const SoundParams p; // height_factor 20
    CHECK(heard_distance(300.0f, 400.0f, 0.0f, p) == doctest::Approx(500.0f));
    CHECK(heard_distance(0.0f, 0.0f, 10.0f, p) == doctest::Approx(200.0f));
    CHECK(heard_distance(0.0f, 0.0f, -10.0f, p) == doctest::Approx(200.0f));
    const SoundPoint you{1000.0f, 2000.0f, 100.0f};
    const SoundPoint below{1000.0f, 2000.0f, 90.0f};
    const SoundPoint across{1200.0f, 2000.0f, 100.0f};
    CHECK(sound_gain(you, below, p) == doctest::Approx(distance_gain(200.0f, p)));
    CHECK(sound_gain(you, below, p) == doctest::Approx(sound_gain(you, across, p)));
    CHECK(sound_gain(you, you, p) == doctest::Approx(1.0f));
    SoundParams flat = p;
    flat.height_factor = 0.0f;
    CHECK(sound_gain(you, below, flat) == doctest::Approx(1.0f));
}

TEST_CASE("Doppler raises the pitch of a closing sound and lowers a parting one's") {
    SoundParams p;
    p.doppler = 1.0f; // as real air
    const float c = p.sound_speed_u_s;
    const SoundPoint you{};
    // A source east of you, coming at a quarter of the speed of sound: c / (c - c/4).
    const SoundPoint coming{1000.0f, 0.0f, 0.0f, -c / 4.0f, 0.0f, 0.0f};
    CHECK(doppler_ratio(you, coming, p) == doctest::Approx(4.0f / 3.0f));
    const SoundPoint going{1000.0f, 0.0f, 0.0f, c / 4.0f, 0.0f, 0.0f};
    CHECK(doppler_ratio(you, going, p) == doctest::Approx(0.8f));
    // Passing abreast: no shift.
    const SoundPoint abreast{1000.0f, 0.0f, 0.0f, 0.0f, 200.0f, 0.0f};
    CHECK(doppler_ratio(you, abreast, p) == doctest::Approx(1.0f));
    // You flying at a still source at a quarter of the speed of sound: (c + c/4) / c.
    const SoundPoint flying{0.0f, 0.0f, 0.0f, c / 4.0f, 0.0f, 0.0f};
    const SoundPoint still{1000.0f, 0.0f, 0.0f};
    CHECK(doppler_ratio(flying, still, p) == doctest::Approx(1.25f));
    // Flying together: no shift.
    const SoundPoint wingman{1000.0f, 0.0f, 0.0f, c / 4.0f, 0.0f, 0.0f};
    CHECK(doppler_ratio(flying, wingman, p) == doctest::Approx(1.0f));
    // Height counts: a source above you climbing away (each u/s of climb height_factor u/s).
    const SoundPoint climbing{0.0f, 0.0f, 10.0f, 0.0f, 0.0f, c / 4.0f / p.height_factor};
    CHECK(doppler_ratio(you, climbing, p) == doctest::Approx(0.8f));
    // Kept within kMinDoppler..kMaxDoppler, and none from where you are.
    const SoundPoint diving{1000.0f, 0.0f, 0.0f, -0.95f * c, 0.0f, 0.0f};
    CHECK(doppler_ratio(you, diving, p) == doctest::Approx(kMaxDoppler));
    const SoundPoint fleeing{1000.0f, 0.0f, 0.0f, 3.0f * c, 0.0f, 0.0f};
    CHECK(doppler_ratio(you, fleeing, p) == doctest::Approx(kMinDoppler));
    CHECK(doppler_ratio(you, SoundPoint{0.0f, 0.0f, 0.0f, 300.0f, 0.0f, 0.0f}, p) ==
          doctest::Approx(1.0f));
}

TEST_CASE("Doppler's strength scales the shift, and the default is half of real") {
    SoundParams p;
    CHECK(p.doppler == doctest::Approx(0.5f));
    const float c = p.sound_speed_u_s;
    const SoundPoint you{};
    const SoundPoint coming{1000.0f, 0.0f, 0.0f, -c / 4.0f, 0.0f, 0.0f};
    CHECK(doppler_ratio(you, coming, p) == doctest::Approx(8.0f / 7.0f)); // c / (c - c/8)
    p.doppler = 0.0f;
    CHECK(doppler_ratio(you, coming, p) == doctest::Approx(1.0f));
}

TEST_CASE("Damage muffles: from muffle_from, down by up to muffle_depth octaves") {
    const SoundParams p; // from 0.3, depth 5
    CHECK(muffle_hz(0.0f, 0.0f, p) == doctest::Approx(kOpenHz));
    CHECK(muffle_hz(0.3f, 0.2f, p) == doctest::Approx(kOpenHz)); // light damage: open
    CHECK(muffle_hz(1.0f, 0.0f, p) == doctest::Approx(625.0f));  // 5 octaves down
    CHECK(muffle_hz(0.0f, 1.0f, p) == doctest::Approx(625.0f));  // a wounded pilot too
    // The worse of the two counts: halfway from muffle_from to 1 is 2.5 octaves down.
    CHECK(muffle_hz(0.65f, 0.2f, p) == doctest::Approx(20000.0f / std::exp2(2.5f)));
    CHECK(muffle_hz(0.2f, 0.65f, p) == doctest::Approx(20000.0f / std::exp2(2.5f)));
    CHECK(muffle_hz(5.0f, 0.0f, p) == doctest::Approx(625.0f)); // kept to 0..1
    float last = kOpenHz + 1.0f;
    for (float d = 0.3f; d <= 1.0f; d += 0.05f) {
        CHECK(muffle_hz(d, 0.0f, p) <= last);
        last = muffle_hz(d, 0.0f, p);
    }
    SoundParams none = p;
    none.muffle_depth = 0.0f;
    CHECK(muffle_hz(1.0f, 1.0f, none) == doctest::Approx(kOpenHz));
}

TEST_CASE("The sound.* tuning keys set SoundParams, kept within their ranges") {
    Tuning t;
    CHECK(t.sound == SoundParams{});
    std::string errors;
    CHECK(from_tuning("sound.falloff_u = 800\nsound.range_u = 9000\nsound.height_factor = 8\n"
                      "sound.doppler = 1\nsound.speed_u_s = 400\nsound.muffle_from = 0.5\n"
                      "sound.muffle_depth = 3\nsound.pan_edge = 0.6\nsound.voice_cap = 48\n",
                      t, errors));
    CHECK(t.sound.falloff_u == doctest::Approx(800.0f));
    CHECK(t.sound.range_u == doctest::Approx(9000.0f));
    CHECK(t.sound.height_factor == doctest::Approx(8.0f));
    CHECK(t.sound.doppler == doctest::Approx(1.0f));
    CHECK(t.sound.sound_speed_u_s == doctest::Approx(400.0f));
    CHECK(t.sound.muffle_from == doctest::Approx(0.5f));
    CHECK(t.sound.muffle_depth == doctest::Approx(3.0f));
    CHECK(t.sound.pan_edge == doctest::Approx(0.6f));
    CHECK(t.sound.voice_cap == 48);
    Tuning back;
    errors.clear();
    CHECK(from_tuning(to_tuning(t), back, errors));
    CHECK(back.sound == t.sound);
    errors.clear();
    CHECK_FALSE(from_tuning("sound.voice_cap = 1000\nsound.doppler = 9\n", t, errors));
    CHECK(t.sound.voice_cap == 256);
    CHECK(t.sound.doppler == doctest::Approx(2.0f));
    CHECK(errors.find("line 1: sound.voice_cap: clamped to 256") != std::string::npos);
}
