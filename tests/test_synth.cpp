#include "core/synth.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <numbers>
#include <set>
#include <string>
#include <vector>

#include "core/hash.hpp"
#include "core/sound_recipe.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

Recipe recipe_of(const char* text) {
    const RecipeParse p = parse_recipe(text);
    for (const RecipeError& e : p.errors) {
        CAPTURE(e.line);
        CAPTURE(e.message);
        CHECK(false);
    }
    return p.recipe;
}

// Every sample, low byte first, so any change to the synth shows.
std::uint64_t hash_samples(const std::vector<std::int16_t>& samples) {
    Fnv1a h;
    for (const std::int16_t s : samples) {
        const auto u = static_cast<std::uint16_t>(s);
        h.add_byte(static_cast<std::uint8_t>(u & 0xffu));
        h.add_byte(static_cast<std::uint8_t>(u >> 8u));
    }
    return h.value();
}

double rms(const std::vector<std::int16_t>& s, std::size_t from, std::size_t to) {
    double sum = 0.0;
    for (std::size_t i = from; i < to; ++i) {
        sum += static_cast<double>(s[i]) * s[i];
    }
    return std::sqrt(sum / static_cast<double>(to - from));
}

// Where the samples cross zero going up.
std::vector<std::size_t> rising(const std::vector<std::int16_t>& s) {
    std::vector<std::size_t> at;
    for (std::size_t i = 1; i < s.size(); ++i) {
        if (s[i - 1] < 0 && s[i] >= 0) {
            at.push_back(i);
        }
    }
    return at;
}

// How many cycles: the rising crossings.
double cycles(const std::vector<std::int16_t>& s) {
    return static_cast<double>(rising(s).size());
}

std::vector<std::int16_t> play(ContinuousVoice& v, int count) {
    std::vector<std::int16_t> out(static_cast<std::size_t>(count));
    v.render(out.data(), count);
    return out;
}

// Every part of the synth at once: each wave, slides, envelopes, both filters with sweeps, duty,
// gains, starts, and enough voices together to reach full scale.
constexpr const char* kGolden = R"(sound 1
length 0.25
voice square
  pitch 440 -> 220 over 0.2
  duty 0.3
  envelope attack 0.01 decay 0.05 sustain 0.5 release 0.05
  filter lowpass 6000 -> 1500
  gain 0.5
voice triangle
  pitch 330
  envelope attack 0.02 release 0.1
  gain 0.4
voice saw
  pitch 110 -> 165 over 0.1
  filter highpass 200 -> 800 over 0.15
  start 0.03
  gain 0.3
voice sine
  pitch 880
  envelope decay 0.2 sustain 0
  gain 0.4
voice noise
  pitch 6000
  filter lowpass 3000
  filter highpass 500
  envelope attack 0 decay 0.08 sustain 0.2 release 0.05
  gain 0.3
voice noise
  start 0.1
  envelope decay 0.1 sustain 0
  gain 0.2
)";

constexpr const char* kEngine = R"(sound 1
loop
length 1
voice square
  pitch 60
  duty 0.4
  filter lowpass 900
  envelope attack 0.02 release 0.03
  gain 0.6
voice noise
  pitch 2000
  filter lowpass 1200
  gain 0.3
)";

// Every engine line at once (#407): a recipe rpm, a barking, rough square and noise, a whine on its
// own curve that swells with the rpm, a prop voice, and a rough saw with no bark.
constexpr const char* kEngineLines = R"(sound 1
loop
length 1
rpm 2700
idle 0.3
voice square
  pitch 135
  duty 0.4
  bark 135 width 0.4 depth 0.8
  rough 0.3
  filter lowpass 1500
  gain 0.4
voice noise
  pitch 8000
  bark 135 width 0.3 depth 0.9
  rough 0.4
  filter lowpass 3000
  gain 0.3
voice sine
  pitch 900
  follow 1.6
  swell 2
  gain 0.2
voice triangle
  pitch 67.5
  prop 1
  gain 0.3
voice saw
  pitch 45
  rough 0.2
  gain 0.2
)";

// The warm engines' lines (owner, 2026-12-20): a soft, rough bark on noise and on a saw, and
// tracked filters, at powers from 0.35 to 2, one on a cutoff that slides and one on a prop voice.
constexpr const char* kWarmLines = R"(sound 1
loop
length 1
rpm 3000
highcut 7500
voice noise
  pitch 5000
  bark 300 width 0.45 depth 0.85 rise 0.1
  rough 0.35
  filter lowpass 1200 track 0.35
  filter highpass 180 track 0.35
  swell 0.25
  gain 0.5
voice square
  pitch 300
  duty 0.2
  filter lowpass 600 -> 900 over 0.05 track 0.5
  gain 0.2
voice triangle
  pitch 71.55
  prop 1
  filter lowpass 180 track
  gain 0.2
voice saw
  pitch 75
  bark 75 width 0.5 depth 0.5 rise 0.5
  rough 0.4
  filter lowpass 300 track 2
  gain 0.3
)";

// How many times it comes back from silence: a bark at full depth is silent between swells.
int onsets(const std::vector<std::int16_t>& s) {
    int count = 0;
    int quiet = 0;
    for (const std::int16_t x : s) {
        if (x == 0) {
            ++quiet;
        } else {
            count += quiet >= 50 ? 1 : 0;
            quiet = 0;
        }
    }
    return count;
}

// A second of a continuous voice after its glide settles.
std::vector<std::int16_t> settled(ContinuousVoice& v, int count = 48000) {
    play(v, kGlideSamples);
    return play(v, count);
}

} // namespace

TEST_CASE("The sine table is a whole cycle of sin, worked out with integers") {
    const auto& t = sine_table();
    CHECK(t[0] == 0);
    CHECK(t[256] == 32767);
    CHECK(t[512] == 0);
    CHECK(t[768] == -32767);
    CHECK(t[1024] == 0);
    for (int i = 0; i <= kSineSize; ++i) {
        const double want = std::round(
            32767.0 * std::sin(2.0 * std::numbers::pi * static_cast<double>(i) / kSineSize));
        CAPTURE(i);
        CHECK(std::abs(t[static_cast<std::size_t>(i)] - want) <= 1.0);
    }
    // Read between the entries too: a quarter of the way past 45 degrees.
    const double q31 = static_cast<double>(sine_q31(0x20000000u + 0x00100000u)) / 2147483648.0;
    CHECK(q31 ==
          doctest::Approx(std::sin(2.0 * std::numbers::pi * (0.125 + 1.0 / 4096.0))).epsilon(1e-4));
}

TEST_CASE("The synth gives the same samples on every compiler (golden hash)") {
    // Pinned on MSVC and GCC. If the synth changes on purpose, update these in the same change and
    // say why.
    // - 2026-12-19 (#210): a square is centred at every duty (owner: a pulse has no offset), and
    //   both recipes have one off 0.5 (0.3 and 0.4), so both hashes moved. (Letting a loop's
    //   preview go at its end changes neither: the one-shot was let go already, and the
    //   continuous voice here is played, not rendered.)
    const std::vector<std::int16_t> one_shot = render(recipe_of(kGolden));
    CHECK(one_shot.size() == 12000);
    CHECK(hash_samples(one_shot) == 0xd404cd2a2e828423ull);

    // A continuous voice block by block, its pitch and gain changing live, then let go.
    ContinuousVoice engine;
    engine.start(recipe_of(kEngine), 7);
    std::vector<std::int16_t> all;
    for (int block = 0; block < 20; ++block) {
        if (block == 5) {
            engine.set_pitch(kUnity * 3 / 2);
        }
        if (block == 9) {
            engine.set_gain(kUnity / 3);
        }
        if (block == 14) {
            engine.release();
        }
        const std::vector<std::int16_t> b = play(engine, 480);
        all.insert(all.end(), b.begin(), b.end());
    }
    CHECK(engine.finished());
    CHECK(hash_samples(all) == 0xe34cc85908b8b82eull);
}

TEST_CASE("The engine lines give the same samples on every compiler (third golden hash)") {
    // The same on every compiler (#407; MSVC and clang checked, GCC in CI): every engine line,
    // played as a twin under a plane's rpm factor and prop, its rpm, pitch and tune changing live,
    // then let go. The two hashes above didn't move: a recipe with no engine lines, played with no
    // tune, plays exactly as before.
    EngineTune tune;
    tune.rpm_factor = kUnity * 28 / 27; // a 2,800 rpm engine on this 2,700 recipe
    tune.prop_mhz = 71'550;             // a Merlin III's 3 blades at 0.477:1
    tune.engines = 2;
    tune.detune = 262; // 0.004
    ContinuousVoice engine;
    engine.start(recipe_of(kEngineLines), 11, kUnity, kUnity, tune, kUnity / 2);
    std::vector<std::int16_t> all;
    for (int block = 0; block < 20; ++block) {
        if (block == 4) {
            engine.set_rpm(kUnity);
        }
        if (block == 8) {
            engine.set_pitch(kUnity * 11 / 10);
        }
        if (block == 11) {
            EngineTune other = tune;
            other.rpm_factor = kUnity * 3000 / 2700;
            other.prop_mhz = 100'000;
            other.engines = 1; // kept at 2: an engine's count is fixed when it starts
            engine.set_tune(other);
        }
        if (block == 15) {
            engine.release();
        }
        const std::vector<std::int16_t> b = play(engine, 480);
        all.insert(all.end(), b.begin(), b.end());
    }
    CHECK(engine.finished());
    CHECK(hash_samples(all) == 0x425f7af73a523eccull);
}

TEST_CASE("The engine high-cut gives the same samples on every compiler (fourth golden hash)") {
    // Owner, 2026-12-19 (design/sound.md, Engine high-cut): the engine lines with a `highcut`,
    // played as a twin, the tuning's scale moving it twice as it plays (a glide each), then let go.
    // The three hashes above didn't move: none of their recipes has a `highcut` line, and a sound
    // without one skips the cut, so it plays exactly as before.
    const std::string text = std::string(kEngineLines) + "highcut 4000\n";
    const Recipe recipe = recipe_of(text.c_str());
    REQUIRE(recipe.highcut == 4'000'000);
    EngineTune tune;
    tune.rpm_factor = kUnity * 28 / 27;
    tune.prop_mhz = 71'550;
    tune.engines = 2;
    tune.detune = 262;
    ContinuousVoice engine;
    engine.start(recipe, 13, kUnity, kUnity, tune, kUnity);
    std::vector<std::int16_t> all;
    for (int block = 0; block < 20; ++block) {
        if (block == 5) {
            EngineTune brighter = tune;
            brighter.highcut = kUnity * 2; // sound.engine_highcut 2: an octave up
            engine.set_tune(brighter);
        }
        if (block == 10) {
            EngineTune duller = tune;
            duller.highcut = kUnity / 2;
            engine.set_tune(duller);
        }
        if (block == 15) {
            engine.release();
        }
        const std::vector<std::int16_t> b = play(engine, 480);
        all.insert(all.end(), b.begin(), b.end());
    }
    CHECK(engine.finished());
    CHECK(hash_samples(all) == 0x228a1bf87a009b4cull);
}

TEST_CASE("The soft bark and tracked filters give the same samples on every compiler (fifth "
          "golden hash)") {
    // Owner, 2026-12-20 (design/sound_engines.md, The warm rework): the warm lines played as a
    // twin from idle, its rpm, pitch and tune changing live, then let go (MSVC and clang checked,
    // GCC in CI). The four hashes above didn't move: none of their recipes has a `rise` or a
    // `track`, and a voice without them plays exactly as before.
    EngineTune tune;
    tune.rpm_factor = kUnity * 28 / 30; // a 2,800 rpm engine on this 3,000 recipe
    tune.prop_mhz = 95'400;             // 4 blades at 0.477:1
    tune.engines = 2;
    tune.detune = 262;
    ContinuousVoice engine;
    engine.start(recipe_of(kWarmLines), 17, kUnity, kUnity, tune, kUnity / 6);
    std::vector<std::int16_t> all;
    for (int block = 0; block < 20; ++block) {
        if (block == 4) {
            engine.set_rpm(kUnity);
        }
        if (block == 8) {
            engine.set_pitch(kUnity * 11 / 10);
        }
        if (block == 11) {
            EngineTune other = tune;
            other.rpm_factor = kUnity;
            other.prop_mhz = 71'550;
            engine.set_tune(other);
        }
        if (block == 15) {
            engine.release();
        }
        const std::vector<std::int16_t> b = play(engine, 480);
        all.insert(all.end(), b.begin(), b.end());
    }
    CHECK(engine.finished());
    CHECK(hash_samples(all) == 0xd5c1474b5473dfc2ull);
}

TEST_CASE("A highcut cuts the whole sound's top, 24 dB an octave and 6 dB down at it, and leaves "
          "what's under it") {
    const auto level = [](const char* wave_hz, const char* highcut) {
        std::string text = std::string("sound 1\nlength 0.2\nvoice sine\npitch ") + wave_hz + "\n";
        if (highcut != nullptr) {
            text += std::string("highcut ") + highcut + "\n";
        }
        const std::vector<std::int16_t> s = render(recipe_of(text.c_str()));
        return rms(s, 4800, 8000); // settled, before the release
    };
    const double open = level("1000", nullptr);
    // Two Butterworth low-passes in a row: half (-6 dB) at the cutoff.
    CHECK(level("1000", "1000") == doctest::Approx(open / 2.0).epsilon(0.03));
    // An octave over it, about -24 dB; two octaves, -48 dB.
    CHECK(level("4000", "2000") < 0.07 * open);
    CHECK(level("4000", "2000") > 0.05 * open);
    CHECK(level("8000", "2000") < 0.005 * open);
    // Well under it, untouched.
    CHECK(level("200", "4000") > 0.99 * open);
    CHECK(level("1000", "20000") > 0.99 * open);
    // On every voice at once, added: a high note and a low one, the high one cut away.
    const std::vector<std::int16_t> both =
        render(recipe_of("sound 1\nlength 0.2\nhighcut 1500\nvoice sine\npitch 200\ngain 0.5\n"
                         "voice sine\npitch 9000\ngain 0.5\n"));
    const std::vector<std::int16_t> low =
        render(recipe_of("sound 1\nlength 0.2\nvoice sine\npitch 200\ngain 0.5\n"));
    CHECK(rms(both, 4800, 8000) == doctest::Approx(rms(low, 4800, 8000)).epsilon(0.02));
}

TEST_CASE("The tune's high-cut scale moves the cut, gliding there; no highcut line, none to move") {
    const Recipe r = recipe_of("sound 1\nloop\nlength 1\nhighcut 2000\nvoice sine\npitch 4000\n");
    ContinuousVoice v;
    v.start(r, 1);
    CHECK(v.highcut() == 2'000'000);
    const double cut = rms(settled(v, 4800), 0, 4800);
    // An octave higher (sound.engine_highcut 2): at the cutoff now, half as loud as open.
    EngineTune up;
    up.highcut = kUnity * 2;
    v.set_tune(up);
    play(v, kGlideSamples / 2);
    CHECK(v.highcut() > 2'000'000); // on its way
    CHECK(v.highcut() < 4'000'000);
    const double raised = rms(settled(v, 4800), 0, 4800);
    CHECK(v.highcut() == 4'000'000);
    CHECK(raised > 6.0 * cut);
    CHECK(raised == doctest::Approx(32767.0 / std::sqrt(2.0) / 2.0).epsilon(0.05));
    // Started with a scale, it starts there; none past 20 kHz.
    EngineTune wide;
    wide.highcut = kMaxHighcutScale * 4; // kept to eight times
    v.start(r, 1, kUnity, kUnity, wide);
    CHECK(v.highcut() == 16'000'000);
    const Recipe bright =
        recipe_of("sound 1\nloop\nlength 1\nhighcut 5500\nvoice sine\npitch 400\n");
    v.start(bright, 1, kUnity, kUnity, wide);
    CHECK(v.highcut() == kMaxCutoffMhz);
    // A sound with no highcut line: nothing to cut, whatever the scale.
    const Recipe plain = recipe_of("sound 1\nloop\nlength 1\nvoice sine\npitch 4000\n");
    EngineTune half;
    half.highcut = kUnity / 2;
    ContinuousVoice a;
    ContinuousVoice b;
    a.start(plain, 3);
    b.start(plain, 3, kUnity, kUnity, half);
    CHECK(a.highcut() == 0);
    CHECK(play(a, 4800) == play(b, 4800));
}

TEST_CASE("A power of an rpm share is worked out with integers, close to the real one") {
    for (const double x : {0.125, 1.0 / 6.0, 0.3, 0.5, 0.9, 1.0, 1.1, 1.5, 2.0, 4.0, 8.0}) {
        for (const double p : {0.0, 0.25, 0.5, 1.0, 1.3, 1.6, 2.0, 3.0, 4.0}) {
            CAPTURE(x);
            CAPTURE(p);
            const auto xq = static_cast<std::int64_t>(std::lround(x * 65536.0));
            const auto pq = static_cast<std::int32_t>(std::lround(p * 65536.0));
            const double want = std::min(64.0, std::pow(static_cast<double>(xq) / 65536.0,
                                                        static_cast<double>(pq) / 65536.0));
            const double got = static_cast<double>(pow_q16(xq, pq)) / 65536.0;
            CHECK(std::abs(got - want) <= 0.001 * want + 2.0 / 65536.0);
        }
    }
    CHECK(pow_q16(kUnity, kUnity * 3) == kUnity);
    CHECK(pow_q16(kUnity / 2, 0) == kUnity);
    CHECK(pow_q16(kUnity * 8, kUnity * 4) == kMaxPowQ16); // 4096 times: held at 64
    CHECK(pow_q16(kUnity / 8, kUnity * 4) >= 1);          // never 0
    CHECK(pow_q16(0, kUnity) == 1);
}

TEST_CASE("A bark swells once a firing stroke, and its rate follows the engine's rpm") {
    // Full depth: silent between swells, so each swell is counted from silence.
    const Recipe r =
        recipe_of("sound 1\nloop\nlength 1\nvoice noise\nbark 100 width 0.5 depth 1\n");
    ContinuousVoice v;
    v.start(r, 3);
    const std::vector<std::int16_t> full = play(v, 48000);
    CHECK(onsets(full) >= 99);
    CHECK(onsets(full) <= 100);
    // Loud at each stroke's start, silent after its width: 100 Hz is 480 samples a stroke.
    CHECK(rms(full, 4800, 4860) > 10000.0);
    CHECK(rms(full, 4800 + 240, 4800 + 480) == 0.0);
    // Half the rpm: half the strokes.
    v.set_rpm(kUnity / 2);
    CHECK(onsets(settled(v)) == doctest::Approx(50).epsilon(0.03));
    // An engine rated higher than its recipe: faster strokes, as its crank turns faster.
    EngineTune quick;
    quick.rpm_factor = kUnity * 2;
    ContinuousVoice q;
    q.start(r, 3, kUnity, kUnity, quick);
    CHECK(onsets(play(q, 48000)) == doctest::Approx(200).epsilon(0.02));
    // Doppler too: the live pitch moves the strokes as it moves everything.
    ContinuousVoice d;
    d.start(r, 3, kUnity * 3 / 2);
    CHECK(onsets(play(d, 48000)) == doctest::Approx(150).epsilon(0.02));

    // Depth 0.5: never silent, half as loud between swells as at their peaks.
    ContinuousVoice half;
    half.start(recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 1\n"
                         "bark 100 width 0.5 depth 0.5\n"));
    const std::vector<std::int16_t> s = play(half, 4800);
    CHECK(s[0] == 32767); // a square at 1 Hz: high, so this is the bark
    CHECK(s[300] == doctest::Approx(16383).epsilon(0.001));             // after its width
    CHECK(s[120] == doctest::Approx(16383 + 16383 / 4).epsilon(0.002)); // halfway: (1/2)^2
}

TEST_CASE("A soft bark rises and falls on S-curves, with no edge, its roughness in each swell's "
          "height only") {
    // Owner, 2026-12-20 (the warm engines): a square at 1 Hz is high for half a second, so these
    // samples are the bark. 100 Hz: 480 samples a stroke; rise 0.25 is 120 of them, width 0.5 240.
    const auto steps = [](const std::vector<std::int16_t>& s) {
        int most = 0;
        for (std::size_t i = 1; i < s.size(); ++i) {
            most = std::max(most, std::abs(s[i] - s[i - 1]));
        }
        return most;
    };
    ContinuousVoice soft;
    soft.start(recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 1\n"
                         "bark 100 width 0.5 depth 1 rise 0.25\n"));
    const std::vector<std::int16_t> s = play(soft, 4800);
    CHECK(s[0] == 0);                                      // it starts from nothing
    CHECK(s[60] == doctest::Approx(16383).epsilon(0.01));  // halfway up
    CHECK(s[120] >= 32700);                                // full at the top of its rise
    CHECK(s[240] == doctest::Approx(16383).epsilon(0.01)); // halfway down its width
    CHECK(s[400] == 0);                                    // past rise and width: silent
    CHECK(s[480 + 120] >= 32700);                          // the next stroke, the same
    CHECK(steps(s) < 450); // the S-curves' steepest: 1.5 times full over its 120 samples, ~410

    // A sharp bark (no rise) leaps to full at each stroke.
    ContinuousVoice sharp;
    sharp.start(recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 1\n"
                          "bark 100 width 0.5 depth 1\n"));
    CHECK(steps(play(sharp, 4800)) > 30000);

    // Rough: each swell's own height, the floor between swells steady, and still no edge.
    ContinuousVoice rough;
    rough.start(recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 1\n"
                          "bark 100 width 0.5 depth 0.5 rise 0.25\nrough 0.8\n"),
                5);
    const std::vector<std::int16_t> r = play(rough, 40 * 480);
    std::set<int> tops;
    for (std::size_t c = 1; c < 40; ++c) {
        CHECK(r[c * 480 + 420] == 16383); // between swells: the floor, depth 0.5 below full
        tops.insert(r[c * 480 + 120]);
        CHECK(r[c * 480 + 120] >= 16383);
        CHECK(r[c * 480 + 120] <= 32767);
    }
    CHECK(tops.size() > 20);
    CHECK(*tops.rbegin() - *tops.begin() > 4000);
    CHECK(steps(r) < 250); // half the depth: half the steepest step
}

TEST_CASE("A whine follows the rpm on its own curve, and a swell grows with it") {
    const auto hz = [](const char* lines, std::int32_t rpm) {
        ContinuousVoice v;
        v.start(recipe_of(
            (std::string("sound 1\nloop\nlength 1\nvoice sine\npitch 1000\n") + lines).c_str()));
        v.set_rpm(rpm);
        return cycles(settled(v)); // a second's
    };
    // A plain voice follows the rpm in step.
    CHECK(hz("", kUnity) == doctest::Approx(1000).epsilon(0.01));
    CHECK(hz("", kUnity / 2) == doctest::Approx(500).epsilon(0.01));
    // Follow 2: the square of the rpm share. Follow 0: it holds its pitch.
    CHECK(hz("follow 2\n", kUnity) == doctest::Approx(1000).epsilon(0.01));
    CHECK(hz("follow 2\n", kUnity / 2) == doctest::Approx(250).epsilon(0.01));
    CHECK(hz("follow 0.5\n", kUnity / 4) == doctest::Approx(500).epsilon(0.01));
    CHECK(hz("follow 0\n", kUnity / 4) == doctest::Approx(1000).epsilon(0.01));
    // Above full (Doppler aside, an rpm share past 1 is a test's): up on the same curve.
    CHECK(hz("follow 2\n", kUnity * 3 / 2) == doctest::Approx(2250).epsilon(0.01));

    const auto peak = [](const char* lines, std::int32_t rpm) {
        ContinuousVoice v;
        v.start(recipe_of(
            (std::string("sound 1\nloop\nlength 1\nvoice square\npitch 100\n") + lines).c_str()));
        v.set_rpm(rpm);
        const std::vector<std::int16_t> s = settled(v, 4800);
        return static_cast<double>(*std::max_element(s.begin(), s.end()));
    };
    CHECK(peak("swell 1\n", kUnity) >= 32760.0);
    CHECK(peak("swell 1\n", kUnity / 2) == doctest::Approx(16383).epsilon(0.002));
    CHECK(peak("swell 2\n", kUnity / 2) == doctest::Approx(8192).epsilon(0.003));
    CHECK(peak("", kUnity / 2) >= 32760.0); // no swell: as loud at any rpm
    // Never louder than written past full.
    CHECK(peak("swell 2\n", kUnity * 2) >= 32760.0);
    CHECK(peak("swell 2\n", kUnity * 2) <= 32767.0);
}

TEST_CASE("Roughness gives each cycle its own level, the same for the same seed") {
    // A square at 100 Hz: each cycle 480 samples, its high part its level.
    const Recipe r = recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 100\nrough 0.5\n");
    const auto levels = [&](std::uint32_t seed) {
        ContinuousVoice v;
        v.start(r, seed);
        const std::vector<std::int16_t> s = play(v, 48000);
        std::vector<int> each;
        for (std::size_t c = 1; c < 100; ++c) {
            each.push_back(s[c * 480 + 100]);            // a cycle's high part
            CHECK(s[c * 480 + 100] == s[c * 480 + 200]); // held through the cycle
        }
        return each;
    };
    const std::vector<int> a = levels(5);
    CHECK(a == levels(5));
    CHECK(a != levels(6));
    // From full down by up to half, and spread over that.
    const int lo = *std::min_element(a.begin(), a.end());
    const int hi = *std::max_element(a.begin(), a.end());
    CHECK(lo >= 16383);
    CHECK(hi <= 32767);
    CHECK(hi - lo > 8000);
    std::set<int> distinct(a.begin(), a.end());
    CHECK(distinct.size() > 80);

    // On a bark, each stroke's strength: a noise's swells vary in loudness, the same per seed.
    const Recipe barked =
        recipe_of("sound 1\nloop\nlength 1\nvoice noise\nbark 100 width 0.5 depth 1\nrough 0.8\n");
    ContinuousVoice x;
    ContinuousVoice y;
    x.start(barked, 9);
    y.start(barked, 9);
    const std::vector<std::int16_t> sx = play(x, 48000);
    CHECK(sx == play(y, 48000));
    double quietest = 1e9;
    double loudest = 0.0;
    for (std::size_t c = 1; c < 100; ++c) {
        const double level = rms(sx, c * 480, c * 480 + 120);
        quietest = std::min(quietest, level);
        loudest = std::max(loudest, level);
    }
    CHECK(quietest < 0.6 * loudest);
    // Rough 0 is no roughness at all: every cycle full.
    ContinuousVoice smooth;
    smooth.start(recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 100\n"));
    const std::vector<std::int16_t> ss = play(smooth, 48000);
    for (std::size_t c = 1; c < 100; ++c) {
        CHECK(ss[c * 480 + 100] == 32767);
    }
}

TEST_CASE("A prop voice plays the plane's blade-pass; the rest the rated rpm") {
    const Recipe r = recipe_of("sound 1\nloop\nlength 1\nrpm 3000\nvoice triangle\npitch 50\n"
                               "prop 1\nvoice sine\npitch 300\ngain 0\n");
    const Recipe plain = recipe_of("sound 1\nloop\nlength 1\nvoice triangle\npitch 50\n");
    const auto hz = [](const Recipe& rec, const EngineTune& t, std::int32_t rpm) {
        ContinuousVoice v;
        v.start(rec, 1, kUnity, kUnity, t, rpm);
        return cycles(play(v, 48000));
    };
    // As written with no tune.
    CHECK(hz(r, {}, kUnity) == doctest::Approx(50).epsilon(0.01));
    // A Merlin III's: 71.55 Hz, whatever the rpm factor; down with the rpm.
    EngineTune merlin;
    merlin.prop_mhz = 71'550;
    merlin.rpm_factor = kUnity * 9 / 10;
    CHECK(hz(r, merlin, kUnity) == doctest::Approx(71.55).epsilon(0.01));
    CHECK(hz(r, merlin, kUnity / 2) == doctest::Approx(35.8).epsilon(0.03));
    // A voice with no prop line takes the rpm factor instead.
    CHECK(hz(plain, merlin, kUnity) == doctest::Approx(45).epsilon(0.01));
    // Twice the blades' multiple: twice the beat.
    const Recipe twice = recipe_of("sound 1\nloop\nlength 1\nvoice triangle\npitch 50\nprop 2\n");
    CHECK(hz(twice, merlin, kUnity) == doctest::Approx(143.1).epsilon(0.01));
}

TEST_CASE("A twin plays two engines a little apart, so they beat, about as loud as one") {
    const Recipe tone = recipe_of("sound 1\nloop\nlength 1\nvoice sine\npitch 1000\ngain 0.5\n");
    EngineTune twin;
    twin.engines = 2;
    ContinuousVoice in_step;
    in_step.start(tone, 1, kUnity, kUnity, twin);
    const std::vector<std::int16_t> together = play(in_step, 4800);
    // Two in step: twice one, times 1 / sqrt 2.
    const double one = 32767.0 * 0.5;
    CHECK(*std::max_element(together.begin(), together.end()) ==
          doctest::Approx(one * 2.0 * 46341.0 / 65536.0).epsilon(0.002));

    // 1% apart at 1000 Hz: they beat 10 times a second, loud and nearly silent by turns (each
    // 10 ms window centred where the beat's loudest and quietest fall, every 50 ms).
    twin.detune = 655;
    ContinuousVoice beating;
    beating.start(tone, 1, kUnity, kUnity, twin);
    const std::vector<std::int16_t> s = play(beating, 48000);
    double quietest = 1e9;
    double loudest = 0.0;
    for (std::size_t w = 0; w < 99; ++w) {
        const double level = rms(s, w * 480 + 240, w * 480 + 720);
        quietest = std::min(quietest, level);
        loudest = std::max(loudest, level);
    }
    CHECK(loudest > 0.9 * one);
    CHECK(quietest < 0.15 * loudest);
    // One engine with a detune: no second engine, so nothing to beat.
    EngineTune single;
    single.detune = 655;
    ContinuousVoice alone;
    alone.start(tone, 1, kUnity, kUnity, single);
    ContinuousVoice untuned;
    untuned.start(tone, 1);
    CHECK(play(alone, 4800) == play(untuned, 4800));
}

TEST_CASE("A one-shot is its length long and the same every time") {
    const Recipe r = recipe_of(kGolden);
    const std::vector<std::int16_t> a = render(r);
    const std::vector<std::int16_t> b = render(r);
    CHECK(a == b);
    CHECK(a.size() == static_cast<std::size_t>(r.length));
    // Its voices are let go in time to end with it.
    CHECK(std::abs(a.back()) < 200);
}

TEST_CASE("An envelope rises, falls to its sustain, holds, and is let go to end with the sound") {
    // A square at 1 Hz is high for its first half second: its samples are the envelope itself.
    const std::vector<std::int16_t> s =
        render(recipe_of("sound 1\nlength 0.2\nvoice square\npitch 1\n"
                         "envelope attack 0.01 decay 0.02 sustain 0.5 release 0.1\n"));
    REQUIRE(s.size() == 9600);
    CHECK(s[0] == 0);        // the attack starts from silence
    CHECK(s[240] == 16383);  // halfway up
    CHECK(s[480] == 32767);  // full at the attack's end
    CHECK(s[960] == 24575);  // halfway down the decay
    CHECK(s[1440] == 16383); // at the sustain
    CHECK(s[4799] == 16383); // and held
    CHECK(s[4800] == 16383); // let go 0.1 s before the end
    CHECK(s[7200] == 8191);  // halfway through the release
    CHECK(s[9599] <= 4);     // silent at the end
    for (std::size_t i = 4801; i < s.size(); ++i) {
        CHECK(s[i] <= s[i - 1]); // falling all the while
    }
}

TEST_CASE("A short or missing release is 2 ms, so nothing ends with a click") {
    const std::vector<std::int16_t> s =
        render(recipe_of("sound 1\nlength 0.1\nvoice square\npitch 1\n"));
    REQUIRE(s.size() == 4800);
    CHECK(s[4800 - kMinReleaseSamples - 1] == 32767);
    CHECK(s[4800 - kMinReleaseSamples / 2] == 16383);
    CHECK(s[4799] < 400);
}

TEST_CASE("A pitch slide starts at its first pitch and ends at its last") {
    const std::vector<std::int16_t> s =
        render(recipe_of("sound 1\nlength 0.3\nvoice sine\npitch 1000 -> 2000 over 0.1\n"));
    const std::vector<std::size_t> up = rising(s);
    REQUIRE(up.size() > 10);
    // A cycle at 1000 Hz is 48 samples, at 2000 Hz 24.
    CHECK(up[1] - up[0] >= 47);
    CHECK(up[1] - up[0] <= 49);
    CHECK(up.back() - up[up.size() - 2] >= 23);
    CHECK(up.back() - up[up.size() - 2] <= 25);
    // After the slide it holds 2000 Hz: 200 cycles in its last 0.1 s.
    const auto late = std::count_if(up.begin(), up.end(), [](std::size_t i) { return i >= 9600; });
    CHECK(late >= 199);
    CHECK(late <= 201);
}

TEST_CASE("A low-pass quietens what's above its cutoff, a high-pass what's below") {
    const auto level = [](const char* wave_hz, const char* filter) {
        std::string text = std::string("sound 1\nlength 0.2\nvoice sine\npitch ") + wave_hz + "\n";
        if (filter != nullptr) {
            text += std::string("filter ") + filter + "\n";
        }
        const std::vector<std::int16_t> s = render(recipe_of(text.c_str()));
        return rms(s, 4800, 8000); // settled, before the release
    };
    const double open = level("1000", nullptr);
    CHECK(open == doctest::Approx(32767.0 / std::sqrt(2.0)).epsilon(0.01));
    // 12 dB an octave: three octaves above the cutoff is down 36 dB.
    CHECK(level("4000", "lowpass 500") < 0.03 * open);
    CHECK(level("100", "lowpass 2000") > 0.98 * open);
    CHECK(level("250", "highpass 2000") < 0.03 * open);
    CHECK(level("8000", "highpass 1000") > 0.97 * open);
    // At the cutoff itself, Butterworth's 3 dB down.
    CHECK(level("1000", "lowpass 1000") == doctest::Approx(open / std::sqrt(2.0)).epsilon(0.03));
    CHECK(level("1000", "highpass 1000") == doctest::Approx(open / std::sqrt(2.0)).epsilon(0.03));
    // A sweep moves the cutoff: high notes pass at its start and are cut by its end.
    const std::vector<std::int16_t> swept = render(recipe_of(
        "sound 1\nlength 0.3\nvoice sine\npitch 4000\nfilter lowpass 16000 -> 200 over 0.2\n"));
    CHECK(rms(swept, 480, 2400) > 0.9 * open);
    CHECK(rms(swept, 10000, 13000) < 0.03 * open);
}

TEST_CASE("A tracked filter's cutoff follows its voice's pitch to its power; an untracked one "
          "stays") {
    // Owner, 2026-12-20 (the warm engines): a sine at 1000 Hz through a high-pass at 1000 is 3 dB
    // down. A quarter of the rpm plays it at 250 Hz: a fully tracked cutoff is at 250 too (still
    // 3 dB down), at power 0.5 at 500 (an octave above it), and an untracked one at 1000 (two).
    const auto level = [](const char* filter, std::int32_t rpm, std::int32_t pitch = kUnity) {
        ContinuousVoice v;
        v.start(recipe_of((std::string("sound 1\nloop\nlength 1\nvoice sine\npitch 1000\nfilter ") +
                           filter + "\n")
                              .c_str()),
                1, pitch);
        v.set_rpm(rpm);
        const std::vector<std::int16_t> s = settled(v, 9600);
        return rms(s, 0, s.size());
    };
    const double open = 32767.0 / std::sqrt(2.0);
    // Butterworth high-pass at f over its cutoff c: (f/c)^2 / sqrt(1 + (f/c)^4).
    const auto passed = [](double over) {
        return over * over / std::sqrt(1.0 + over * over * over * over);
    };
    for (const char* f : {"highpass 1000", "highpass 1000 track", "highpass 1000 track 0.5"}) {
        CAPTURE(f);
        CHECK(level(f, kUnity) == doctest::Approx(open * passed(1.0)).epsilon(0.03));
    }
    CHECK(level("highpass 1000 track", kUnity / 4) ==
          doctest::Approx(open * passed(1.0)).epsilon(0.03));
    CHECK(level("highpass 1000 track 0.5", kUnity / 4) ==
          doctest::Approx(open * passed(0.5)).epsilon(0.05));
    CHECK(level("highpass 1000", kUnity / 4) == doctest::Approx(open * passed(0.25)).epsilon(0.08));
    // The pitch it follows is all of it: Doppler moves a tracked cutoff too.
    CHECK(level("highpass 1000 track", kUnity, kUnity / 2) ==
          doctest::Approx(open * passed(1.0)).epsilon(0.03));
    CHECK(level("highpass 1000", kUnity, kUnity / 2) ==
          doctest::Approx(open * passed(0.5)).epsilon(0.05));
    // A low-pass the same way: a tone keeps its colour as the rpm falls.
    CHECK(level("lowpass 1000 track", kUnity / 4) ==
          doctest::Approx(open / std::sqrt(2.0)).epsilon(0.03));
    CHECK(level("lowpass 1000", kUnity / 4) > 0.99 * open);
}

TEST_CASE("At a pitch ratio of 1 a tracked filter plays bit for bit as the untracked one") {
    // design/sound.md, Recipe format: at ratio 1 (the sheet, the board as written at full
    // throttle) a tracked cutoff is as written, whatever its power, a sweep's too.
    const std::string body = "voice square\npitch 300\nduty 0.2\n"
                             "filter lowpass 600 -> 900 over 0.05{a}\nfilter highpass 120{b}\n"
                             "gain 0.4\n"
                             "voice noise\npitch 5000\nfilter lowpass 1200{c}\n"
                             "filter highpass 180{d}\ngain 0.4\n";
    const auto with = [&body](bool tracked) {
        std::string text = "sound 1\nloop\nlength 0.5\n" + body;
        const char* powers[] = {" track 0.5", " track 2", " track 0.35", " track"};
        const char* marks[] = {"{a}", "{b}", "{c}", "{d}"};
        for (int i = 0; i < 4; ++i) {
            const std::size_t at = text.find(marks[i]);
            text.replace(at, 3, tracked ? powers[i] : "");
        }
        return recipe_of(text.c_str());
    };
    const Recipe tracked = with(true);
    const Recipe fixed = with(false);
    REQUIRE(tracked.voices.size() == 2);
    CHECK(tracked.voices[0].lowpass.track == kUnity / 2);
    CHECK(fixed.voices[0].lowpass.track == 0);
    // The one-shot render (the sheet's preview) and a loop at full rpm: the same samples.
    CHECK(render(tracked) == render(fixed));
    const auto loop = [](const Recipe& r, std::int32_t rpm) {
        ContinuousVoice v;
        v.start(r, 1);
        v.set_rpm(rpm);
        return play(v, 24000);
    };
    CHECK(loop(tracked, kUnity) == loop(fixed, kUnity));
    // Below full rpm the tracked one moves, so they part.
    CHECK(loop(tracked, kUnity / 2) != loop(fixed, kUnity / 2));
}

TEST_CASE("A tracked filter on a whine follows the whine's own pitch, not the crank's") {
    // A turbo's sine (follow 2) at 1000 Hz through a high-pass at 1000: 3 dB down at full rpm. At
    // half the rpm the whine plays at a quarter, 250 Hz; fully tracked, its cutoff goes with it to
    // 250 (still 3 dB down). Had it followed the crank it would be at 500, and untracked at 1000.
    const auto heard = [](const char* filter, std::int32_t rpm) {
        ContinuousVoice v;
        v.start(recipe_of((std::string("sound 1\nloop\nlength 1\nvoice sine\npitch 1000\nfollow 2\n"
                                       "filter ") +
                           filter + "\n")
                              .c_str()));
        v.set_rpm(rpm);
        return settled(v, 9600);
    };
    const double open = 32767.0 / std::sqrt(2.0);
    const auto passed = [](double over) {
        return over * over / std::sqrt(1.0 + over * over * over * over);
    };
    const std::vector<std::int16_t> full = heard("highpass 1000 track", kUnity);
    CHECK(rms(full, 0, full.size()) == doctest::Approx(open * passed(1.0)).epsilon(0.03));
    const std::vector<std::int16_t> half = heard("highpass 1000 track", kUnity / 2);
    CHECK(cycles(half) == doctest::Approx(50.0).epsilon(0.04)); // 250 Hz for 0.2 s: the whine's
    CHECK(rms(half, 0, half.size()) == doctest::Approx(open * passed(1.0)).epsilon(0.03));
    // At power 0.5 the cutoff falls half as far (in octaves) as the whine: to 500.
    const std::vector<std::int16_t> some = heard("highpass 1000 track 0.5", kUnity / 2);
    CHECK(rms(some, 0, some.size()) == doctest::Approx(open * passed(0.5)).epsilon(0.05));
    // Untracked, it stays at 1000, two octaves above the whine.
    const std::vector<std::int16_t> stays = heard("highpass 1000", kUnity / 2);
    CHECK(rms(stays, 0, stays.size()) == doctest::Approx(open * passed(0.25)).epsilon(0.08));
}

TEST_CASE("Noise is the same every time, changes at its pitch, and has no lean") {
    const Recipe hiss = recipe_of("sound 1\nlength 0.5\nvoice noise\n");
    const std::vector<std::int16_t> a = render(hiss);
    CHECK(a == render(hiss));
    double mean = 0.0;
    int changes = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        mean += a[i];
        changes += i > 0 && a[i] != a[i - 1] ? 1 : 0;
    }
    mean /= static_cast<double>(a.size());
    CHECK(std::abs(mean) < 600.0);
    CHECK(changes > 23900); // a new value nearly every sample
    CHECK(rms(a, 0, a.size()) > 15000.0);

    // At 1000 Hz it holds each value for 48 samples: 1000 changes a second (played as a loop, so
    // no release changes its last samples).
    ContinuousVoice steady;
    steady.start(recipe_of("sound 1\nloop\nlength 1\nvoice noise\npitch 1000\n"));
    const std::vector<std::int16_t> slow = play(steady, 48000);
    int slow_changes = 0;
    for (std::size_t i = 1; i < slow.size(); ++i) {
        slow_changes += slow[i] != slow[i - 1] ? 1 : 0;
    }
    CHECK(slow_changes >= 990);
    CHECK(slow_changes <= 1000);

    // Another seed, another noise.
    ContinuousVoice x;
    ContinuousVoice y;
    x.start(hiss, 1);
    y.start(hiss, 2);
    CHECK(play(x, 1000) != play(y, 1000));
}

TEST_CASE("A voice is silent until its start") {
    const std::vector<std::int16_t> s =
        render(recipe_of("sound 1\nlength 0.2\nvoice square\npitch 500\nstart 0.1\n"));
    CHECK(std::all_of(s.begin(), s.begin() + 4800, [](std::int16_t v) { return v == 0; }));
    CHECK(s[4800] == 32767);
}

TEST_CASE("Past full scale the samples are held there, never wrapped round") {
    // Three squares in step: their sum is three times full scale.
    const std::vector<std::int16_t> s =
        render(recipe_of("sound 1\nlength 0.1\nvoice square\npitch 100\nvoice square\npitch 100\n"
                         "voice square\npitch 100\n"));
    CHECK(s[0] == 32767);
    CHECK(s[200] == 32767); // the first half cycle (240 samples): all high
    CHECK(s[300] == -32768);
    CHECK(s[479] == -32768);
    CHECK(std::all_of(s.begin(), s.begin() + 240, [](std::int16_t v) { return v == 32767; }));
    CHECK(saturate16(100000) == 32767);
    CHECK(saturate16(-100000) == -32768);
    CHECK(saturate16(-5) == -5);
}

TEST_CASE("A continuous voice's blocks join with no seam, however they're cut") {
    const Recipe r = recipe_of(kEngine);
    ContinuousVoice whole;
    whole.start(r, 3);
    std::vector<std::int16_t> one = play(whole, 6000);
    whole.set_pitch(kUnity * 2);
    const std::vector<std::int16_t> rest = play(whole, 4000);
    one.insert(one.end(), rest.begin(), rest.end());

    ContinuousVoice cut;
    cut.start(r, 3);
    std::vector<std::int16_t> pieces;
    int done = 0;
    int size = 1;
    while (done < 10000) {
        if (done == 6000) {
            cut.set_pitch(kUnity * 2);
        }
        const int n = std::min({size, 10000 - done, done < 6000 ? 6000 - done : 10000});
        const std::vector<std::int16_t> b = play(cut, n);
        pieces.insert(pieces.end(), b.begin(), b.end());
        done += n;
        size = size * 3 + 1; // 1, 4, 13, 40, 121, ...
    }
    CHECK(pieces == one);
    CHECK(cut.position() == 10000);
}

TEST_CASE("A continuous voice follows its live pitch and gain, gliding to them") {
    const Recipe tone = recipe_of("sound 1\nloop\nlength 1\nvoice sine\npitch 1000\n");
    ContinuousVoice v;
    v.start(tone);
    const std::vector<std::int16_t> before = play(v, 4800);
    v.set_gain(kUnity / 2);
    const std::vector<std::int16_t> gliding = play(v, kGlideSamples);
    const std::vector<std::int16_t> after = play(v, 4800);
    const auto peak = [](const std::vector<std::int16_t>& s) {
        return *std::max_element(s.begin(), s.end());
    };
    CHECK(peak(before) >= 32760);
    CHECK(peak(after) == doctest::Approx(16383).epsilon(0.002));
    // No jump while it glides: no step bigger than the tone's own steepest.
    const auto steepest = [](const std::vector<std::int16_t>& s) {
        int most = 0;
        for (std::size_t i = 1; i < s.size(); ++i) {
            most = std::max(most, std::abs(s[i] - s[i - 1]));
        }
        return most;
    };
    CHECK(steepest(gliding) <= steepest(before) + 64);
    CHECK(std::abs(gliding.front() - before.back()) <= steepest(before));

    // Twice the pitch: twice the cycles.
    v.set_pitch(kUnity * 2);
    play(v, kGlideSamples);
    const std::vector<std::int16_t> high = play(v, 4800);
    CHECK(cycles(after) == doctest::Approx(100).epsilon(0.02));
    CHECK(cycles(high) == doctest::Approx(200).epsilon(0.02));
    // Kept within an eighth to 8 times.
    v.set_pitch(kUnity * 100);
    play(v, kGlideSamples);
    CHECK(cycles(play(v, 4800)) == doctest::Approx(800).epsilon(0.02));
}

TEST_CASE("A continuous voice let go falls silent over its release, then it's finished") {
    ContinuousVoice v;
    v.start(recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 200\nenvelope release 0.05\n"));
    play(v, 1000);
    CHECK_FALSE(v.releasing());
    CHECK_FALSE(v.finished());
    v.release();
    CHECK(v.releasing());
    const std::vector<std::int16_t> tail = play(v, 2401);
    CHECK(std::abs(tail[0]) > 32000);
    CHECK(std::abs(tail[1200]) == doctest::Approx(16383).epsilon(0.01));
    CHECK(tail[2400] == 0);
    CHECK(v.finished());
    const std::vector<std::int16_t> after = play(v, 100);
    CHECK(std::all_of(after.begin(), after.end(), [](std::int16_t s) { return s == 0; }));
}

TEST_CASE("A loop's preview is its first samples, fading out with its release at the end") {
    // A square at 1 Hz: high, so the samples are the envelope. Let go 0.02 s before the end.
    const std::vector<std::int16_t> s = render(
        recipe_of("sound 1\nloop\nlength 0.1\nvoice square\npitch 1\nenvelope release 0.02\n"));
    REQUIRE(s.size() == 4800);
    CHECK(s[3839] == 32767); // as it plays, up to its release
    CHECK(s[3840] == 32767); // let go here
    CHECK(s[4320] == 16383); // halfway down
    CHECK(s.back() <= 70);   // and silent at the end: no click
    for (std::size_t i = 3841; i < s.size(); ++i) {
        CHECK(s[i] < s[i - 1]);
    }
    // No release line: 2 ms, as a one-shot's.
    const std::vector<std::int16_t> bare =
        render(recipe_of("sound 1\nloop\nlength 0.1\nvoice square\npitch 1\n"));
    CHECK(bare[4800 - kMinReleaseSamples - 1] == 32767);
    CHECK(bare.back() < 400);

    // A release longer than the preview fades over the voice's second half instead: it's still
    // heard, and still silent at the end.
    const std::vector<std::int16_t> long_tail = render(recipe_of(
        "sound 1\nloop\nlength 0.1\nvoice square\npitch 1\nstart 0.02\nenvelope release 0.5\n"));
    CHECK(long_tail[959] == 0);      // not begun
    CHECK(long_tail[960] == 32767);  // begun
    CHECK(long_tail[2879] == 32767); // its second half starts at 0.06 s
    CHECK(long_tail[3840] == 16383); // halfway down
    CHECK(long_tail.back() <= 30);   // silent at the end
}

TEST_CASE("A square is centred at any duty: no offset, full scale twice from low to high") {
    for (const char* duty : {"0.1", "0.25", "0.5", "0.75", "0.9"}) {
        CAPTURE(duty);
        // At half gain, so even a narrow pulse's short part stays under full scale; a second at
        // 110 Hz, whose cycles don't fall on whole samples, so their edges average out.
        ContinuousVoice v;
        v.start(recipe_of((std::string("sound 1\nloop\nlength 1\nvoice square\npitch 110\n"
                                       "gain 0.5\nduty ") +
                           duty + "\n")
                              .c_str()));
        const std::vector<std::int16_t> s = play(v, 48000);
        double mean = 0.0;
        for (const std::int16_t x : s) {
            mean += x;
        }
        mean /= static_cast<double>(s.size());
        CHECK(std::abs(mean) < 20.0); // nothing left over but rounding (it was 0.8 x 16384 at 0.9)
        // The high part is (1 - duty) of full scale twice, the low part duty of it.
        const double d = std::atof(duty);
        const int hi = *std::max_element(s.begin(), s.end());
        const int lo = *std::min_element(s.begin(), s.end());
        CHECK(std::abs(hi - 32767.0 * (1.0 - d)) <= 2.0);
        CHECK(std::abs(lo + 32767.0 * d) <= 2.0);
    }
    // Half duty is full scale each way, as before.
    ContinuousVoice half;
    half.start(recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 100\n"));
    const std::vector<std::int16_t> s = play(half, 480);
    CHECK(s[0] == 32767);
    CHECK(s[200] == 32767);
    CHECK(s[300] == -32767);
    // A narrow pulse at full gain: its short part is held at full scale.
    ContinuousVoice narrow;
    narrow.start(recipe_of("sound 1\nloop\nlength 1\nvoice square\npitch 100\nduty 0.25\n"));
    const std::vector<std::int16_t> n = play(narrow, 480);
    CHECK(n[0] == 32767);    // 1.5 times full scale, held
    CHECK(n[300] == -16384); // a quarter of full scale twice, low
}
