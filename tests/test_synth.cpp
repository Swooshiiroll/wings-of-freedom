#include "core/synth.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <numbers>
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
