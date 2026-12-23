#include "core/engine_fault.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "core/engine_model.hpp"
#include "core/hash.hpp"
#include "core/mixer.hpp"
#include "core/sound_sheet.hpp"
#include "core/sound_space.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using Samples = std::vector<std::int16_t>;

constexpr std::array<EngineEnd, 5> kEnds{EngineEnd::ShotOut, EngineEnd::BurntOut,
                                         EngineEnd::Starved, EngineEnd::JetShotOut,
                                         EngineEnd::JetStarved};

std::uint64_t hash_samples(const Samples& samples) {
    Fnv1a h;
    for (const std::int16_t s : samples) {
        const auto u = static_cast<std::uint16_t>(s);
        h.add_byte(static_cast<std::uint8_t>(u & 0xffu));
        h.add_byte(static_cast<std::uint8_t>(u >> 8u));
    }
    return h.value();
}

EngineFaults dying(EngineEnd end, int ms) {
    EngineFaults f;
    f.end = end;
    f.end_ms = ms;
    return f;
}

// What a fault adds of its own, on a crank at 3,000 rpm.
Samples alone(const EngineFaults& f, int count, std::uint32_t seed = 3) {
    constexpr std::int64_t kInc = std::int64_t{3000} * kUnity * kUnity / 5'760'000;
    EngineFault fault;
    fault.start(seed);
    fault.set(f, f.end == EngineEnd::None);
    Samples s;
    for (int i = 0; i < count; ++i) {
        if (i % kFaultBlock == 0) {
            fault.control();
        }
        s.push_back(saturate16(fault.next((kInc * fault.turns()) >> 16)));
    }
    return s;
}

// A V12 with nothing fancy in it, and it running flat out at 3,000 rpm.
EngineBuild twelve() {
    EngineSpec spec;
    spec.events = 12;
    for (std::size_t e = 0; e < 12; ++e) {
        spec.event_angle[e] = static_cast<std::int32_t>(e) * 60'000;
        spec.event_cylinders[e][0] = static_cast<std::int8_t>(e);
    }
    return build_engine(spec, EngineRow{3000, 3, 4770, 3280});
}
EngineInputs flat_out(const EngineFaults& f = {}) {
    EngineInputs in{3000 * kUnity, kUnity, 0, 130};
    in.faults = f;
    in.firing = f.end == EngineEnd::None;
    return in;
}

// Whole for the first 0.2 s, then with `f`.
Samples on_model(const EngineFaults& f, int count) {
    return render_engine(twelve(), 5, flat_out(), count, 0, 9'600, flat_out(f));
}

double level_db(const Samples& s, std::size_t from, std::size_t to) {
    double sum = 1e-9;
    for (std::size_t i = from; i < std::min(to, s.size()); ++i) {
        sum += static_cast<double>(s[i]) * s[i];
    }
    return 10.0 * std::log10(sum / static_cast<double>(to - from) / (32768.0 * 32768.0));
}

} // namespace

TEST_CASE(
    "With no fault an engine plays sample for sample as without, on the model and on a recipe") {
    // (its golden hashes, tests/test_engine_model.cpp and test_synth.cpp, hold what that is)
    const EngineBuild b = twelve();
    CHECK(render_engine(b, 5, flat_out(), 48'000) == on_model({}, 48'000));
    EngineFault f;
    f.start(1);
    CHECK_FALSE(f.on());
    f.set({}, true);
    f.control();
    CHECK_FALSE(f.on());
    CHECK(f.turns() == kUnity);
    CHECK(f.fires());
}

TEST_CASE("Rough: about as many firings go missing as the fault says, never two engines alike") {
    for (const int share : {kUnity / 80, kUnity / 10, kUnity / 4}) {
        CAPTURE(share);
        EngineFault f;
        f.start(9);
        EngineFaults hurt;
        hurt.miss = share;
        f.set(hurt, true);
        int missed = 0;
        for (int k = 0; k < 40'000; ++k) {
            if (k % 100 == 0) {
                f.control();
            }
            missed += f.misses() ? 1 : 0;
        }
        CHECK(missed == doctest::Approx(40'000.0 * share / kUnity).epsilon(0.12));
    }
    EngineFaults worst;
    worst.miss = kUnity / 4;
    worst.cough = kUnity;
    worst.knock = kUnity;
    CHECK(alone(worst, 24'000, 1) != alone(worst, 24'000, 2));
    CHECK(alone(worst, 24'000, 1) == alone(worst, 24'000, 1));
}

TEST_CASE("The knock comes once a turn, a dry tock and no note") {
    EngineFaults f;
    f.knock = kUnity;
    const Samples s = alone(f, 96'000);
    // 50 turns a second: count its onsets.
    int knocks = 0;
    double low = 0.0;
    for (std::size_t i = 0; i + 96 <= s.size(); i += 96) {
        const double now = level_db(s, i, i + 96);
        if (now > low + 9.0 && now > -36.0) {
            ++knocks;
        }
        low = std::min(now, low + 3.0);
        low = std::max(low, now - 3.0);
    }
    CHECK(knocks >= 80);
    CHECK(knocks <= 120);
    CHECK(held_note_db(s, 0.0) < 8.0);
    CHECK(band_share_db(s, 6'000.0, 24'000.0) < -12.0);
}

TEST_CASE("Each death: as long as it's told, silent after, and with no click, tick or held note") {
    for (const EngineEnd end : kEnds) {
        for (const int ms : {900, 3'000}) {
            CAPTURE(static_cast<int>(end));
            CAPTURE(ms);
            const Samples s = alone(dying(end, ms), 48 * (ms + 1'500));
            int peak = 0;
            for (const std::int16_t v : s) {
                peak = std::max(peak, std::abs(static_cast<int>(v)));
            }
            CHECK(peak < 32'000);
            if (end != EngineEnd::JetStarved) {
                CHECK(peak > 3'000);
                CHECK(biggest_step(s) < 0.45);
                CHECK(band_share_db(s, 6'000.0, 24'001.0) < -12.0);
                CHECK(held_note_db(s, 0.0) < 9.0);
            }
            // (the model's whole engine too: nothing at all well after its end)
            const Samples whole = on_model(dying(end, ms), 9'600 + 48 * (ms + 1'500));
            CHECK(level_db(whole, whole.size() - 9'600, whole.size()) < -80.0);
            CHECK(level_db(whole, 0, 9'600) > -40.0);
        }
    }
}

TEST_CASE(
    "Shot out, it ends in the loudest blow; starved, it catches again; and a dead engine is over") {
    // The stop: louder than the grinding just before it.
    const Samples shot = alone(dying(EngineEnd::ShotOut, 1'200), 96'000);
    CHECK(level_db(shot, 0, 2'400) > level_db(shot, 24'000, 26'400) + 3.0); // the bang
    CHECK(level_db(shot, 57'600, 59'000) > level_db(shot, 52'000, 56'000) + 3.0);
    // Out of fuel: most of its firings gone, but for the times it catches. Two in the three seconds
    // of a tank, one when there's only time for one.
    for (const int ms : {3'000, 900}) {
        CAPTURE(ms);
        EngineFault f;
        f.start(5);
        f.set(dying(EngineEnd::Starved, ms), false);
        int catches = 0;
        bool sputtering = false;
        for (int block = 0; block * kFaultBlock < 48 * ms; ++block) {
            f.control();
            int missed = 0;
            for (int k = 0; k < 200; ++k) {
                missed += f.misses() ? 1 : 0;
            }
            if (missed > 120) {
                sputtering = true;
            } else if (sputtering && missed < 60) {
                ++catches;
                sputtering = false;
            }
        }
        CHECK(catches == (ms == 900 ? 1 : 2));
        CHECK_FALSE(f.fires()); // and none at all by its end
    }
    for (const EngineEnd end : kEnds) {
        CAPTURE(static_cast<int>(end));
        EngineModel m;
        m.start(twelve(), 5, flat_out());
        Samples block(48'000);
        m.render(block.data(), 4'800);
        m.set(flat_out(dying(end, 1'000)));
        m.render(block.data(), 24'000);
        CHECK_FALSE(m.silent());
        for (int k = 0; k < 4; ++k) {
            m.render(block.data(), 48'000);
        }
        CHECK(m.silent()); // its voice can go
        // Another plane in its place, running: whole again.
        m.set(flat_out());
        for (int k = 0; k < 2; ++k) {
            m.render(block.data(), 48'000);
        }
        CHECK(level_db(block, 0, 48'000) > -40.0);
        CHECK_FALSE(m.silent());
    }
}

TEST_CASE(
    "A recipe engine: dropouts and a wavering pitch, each of a twin's by itself, and one that has "
    "gone silent") {
    Recipe r;
    r.loop = true;
    r.length = 48'000;
    RecipeVoice v;
    v.wave = Wave::Triangle;
    v.pitch = {200'000, 200'000, 0};
    v.gain = kUnity / 4;
    r.voices.push_back(v);
    const auto play = [&r](int engines, const EngineFaults& left, const EngineFaults& right,
                           bool right_runs) {
        Mixer m(4, 1);
        VoiceParams p;
        p.pan = -1.0f;
        p.engine.engines = engines;
        p.engine.detune = kUnity / 50; // (so the two don't add in step)
        const VoiceId id = m.play_continuous(r, p);
        Samples out(2 * 9'600);
        m.mix(out.data(), 9'600);
        p.model[0].rpm = p.model[1].rpm = 3000 * kUnity;
        p.model[0].faults = left;
        p.model[1].faults = right;
        p.model[0].firing = left.end == EngineEnd::None;
        p.model[1].firing = right_runs;
        m.set(id, p);
        Samples more(2 * 144'000);
        m.mix(more.data(), 144'000);
        Samples one;
        for (std::size_t i = 0; i < more.size(); i += 2) {
            one.push_back(more[i]);
        }
        return one;
    };
    const Samples whole = play(1, {}, {}, true);
    EngineFaults hurt;
    hurt.miss = kUnity / 4;
    const Samples rough = play(1, hurt, {}, true);
    CHECK(whole != rough);
    // Dropouts: some 10 ms windows far down, most as they were.
    int down = 0;
    int windows = 0;
    for (std::size_t i = 0; i + 480 <= rough.size(); i += 480) {
        ++windows;
        down += level_db(rough, i, i + 480) < level_db(whole, 0, 48'000) - 5.0 ? 1 : 0;
    }
    CHECK(down > windows / 50);
    CHECK(down < windows / 3);
    // One of a twin's that has gone: silent, the other playing on.
    const Samples both = play(2, {}, {}, true);
    const Samples one = play(2, {}, {}, false);
    CHECK(level_db(one, 48'000, 144'000) ==
          doctest::Approx(level_db(both, 48'000, 144'000) - 3.0).epsilon(0.05));
    // Dead: nothing at all.
    const Samples dead = play(1, dying(EngineEnd::ShotOut, 1'000), {}, true);
    CHECK(level_db(dead, 100'000, 144'000) < -80.0);
}

TEST_CASE(
    "A hurt engine never passes full scale, and under three quarters of it is left as it is") {
    CHECK(under_ceiling(0) == 0);
    CHECK(under_ceiling(24'000) == 24'000);
    CHECK(under_ceiling(-23'999) == -23'999);
    CHECK(under_ceiling(1'000'000'000) < 32'000);
    CHECK(under_ceiling(-1'000'000'000) > -32'000);
    std::int32_t last = 0;
    for (std::int64_t x = 0; x < 200'000; x += 500) {
        CHECK(under_ceiling(x) >= last);
        last = under_ceiling(x);
    }
}

TEST_CASE("Faults are the same samples on every compiler (golden hashes)") {
    constexpr std::array<std::uint64_t, 5> kDeaths{0xbc156e2fc5caecd5ull, 0x1f2648fabd8fb2d6ull,
                                                   0x2c42b8cae4f6f1b1ull, 0xe8fa01f2b9757824ull,
                                                   0x6f9c650f46a3d525ull};
    constexpr std::array<std::uint64_t, 5> kOnModel{0xfd23204bcbc74b88ull, 0x908bd6c0fb67dbb4ull,
                                                    0x33b82117ac1f002eull, 0x8e7b729eb7f6d7dull,
                                                    0xbc12cc54db381ff9ull};
    for (std::size_t e = 0; e < kEnds.size(); ++e) {
        CAPTURE(e);
        CHECK(hash_samples(alone(dying(kEnds[e], 1'000), 72'000)) == kDeaths[e]);
        CHECK(hash_samples(on_model(dying(kEnds[e], 1'000), 72'000)) == kOnModel[e]);
    }
    EngineFaults worst;
    worst.miss = kUnity / 4;
    worst.cough = kUnity;
    worst.knock = kUnity;
    CHECK(hash_samples(on_model(worst, 96'000)) == 0x2f41c9635165b9a9ull);
    EngineFaults last;
    last.starve = kUnity / 2;
    CHECK(hash_samples(on_model(last, 96'000)) == 0xa64a18aae89c193aull);
    // On its recipe, a twin's right engine nearly dead, then shot out.
    Recipe r;
    r.loop = true;
    r.length = 48'000;
    RecipeVoice v;
    v.wave = Wave::Saw;
    v.pitch = {150'000, 150'000, 0};
    v.gain = kUnity / 3;
    r.voices.push_back(v);
    Mixer m(4, 1);
    VoiceParams p;
    p.engine.engines = 2;
    p.engine.detune = kUnity / 50;
    PlayOptions how;
    how.seed = 77;
    const VoiceId id = m.play_continuous(r, p, how);
    p.model[0].rpm = p.model[1].rpm = 3000 * kUnity;
    p.model[1].faults = worst;
    m.set(id, p);
    Samples out(2 * 96'000);
    m.mix(out.data(), 48'000);
    p.model[1].faults = dying(EngineEnd::ShotOut, 700);
    p.model[1].firing = false;
    m.set(id, p);
    m.mix(out.data() + 96'000, 48'000);
    CHECK(hash_samples(out) == 0x9cbfcb463f5cc849ull);
}

TEST_CASE(
    "On the model too, an engine that was rough is whole again once nothing is wrong with it") {
    // (only a recipe asks for its dropouts: they mustn't hold it)
    EngineModel m;
    m.start(twelve(), 5, flat_out());
    Samples block(48'000);
    EngineFaults rough;
    rough.miss = kUnity / 4;
    rough.cough = kUnity;
    rough.knock = kUnity;
    rough.bang = kUnity;
    m.set(flat_out(rough));
    for (int s = 0; s < 6; ++s) {
        m.render(block.data(), 48'000);
    }
    CHECK(m.hurt());
    m.set(flat_out());
    for (int s = 0; s < 3; ++s) {
        m.render(block.data(), 48'000);
    }
    CHECK_FALSE(m.hurt());
}

TEST_CASE("A twin's engine gone without a death to hear falls silent without a click") {
    // On its recipe, as news held up over half a second has it (core/engine_listen.hpp).
    Recipe r;
    r.loop = true;
    r.length = 48'000;
    RecipeVoice v;
    v.wave = Wave::Triangle;
    v.pitch = {80'000, 80'000, 0};
    v.gain = kUnity / 2;
    r.voices.push_back(v);
    Mixer m(4, 1);
    VoiceParams p;
    p.engine.engines = 2;
    p.engine.detune = kUnity / 50;
    const VoiceId id = m.play_continuous(r, p);
    Samples out(2 * 48'000);
    m.mix(out.data(), 24'000);
    p.model[0].rpm = p.model[1].rpm = 3000 * kUnity;
    p.model[1].firing = false;
    m.set(id, p);
    m.mix(out.data() + 48'000, 24'000);
    int before = 0;
    int after = 0;
    for (std::size_t i = 12'000; i < 47'998; ++i) {
        const int step = std::abs(out[2 * i + 2] - out[2 * i]);
        (i < 23'990 ? before : after) = std::max(i < 23'990 ? before : after, step);
    }
    CHECK(before > 0);
    CHECK(after < 2 * before);
}

// ---- Its backfires ----

namespace {

// Two engines alike but for their backfires: what those add. `then` from `at` s on.
struct Backfires {
    std::vector<double> samples;
    std::vector<double> at; // when each comes, s
    std::vector<double> db; // and its loudest 5 ms, dBFS
};
Backfires backfires(EngineFaults f, double seconds, std::uint32_t seed) {
    constexpr std::int64_t kInc = std::int64_t{3000} * kUnity * kUnity / 5'760'000;
    EngineFault with;
    EngineFault without;
    with.start(seed);
    without.start(seed);
    with.set(f, f.end == EngineEnd::None);
    f.bang = 0;
    without.set(f, f.end == EngineEnd::None);
    Backfires b;
    const auto count = static_cast<int>(seconds * 48'000);
    for (int i = 0; i < count; ++i) {
        if (i % kFaultBlock == 0) {
            with.control();
            without.control();
        }
        const std::int64_t turn = (kInc * with.turns()) >> 16;
        b.samples.push_back(static_cast<double>(with.next(turn)) - without.next(turn));
    }
    std::vector<double> level;
    for (std::size_t i = 0; i + 240 <= b.samples.size(); i += 240) {
        double sum = 1e-6;
        for (std::size_t k = i; k < i + 240; ++k) {
            sum += b.samples[k] * b.samples[k];
        }
        level.push_back(10.0 * std::log10(sum / 240.0 / (32768.0 * 32768.0)));
    }
    for (std::size_t i = 1; i < level.size(); ++i) {
        if (level[i] > -45.0 && level[i] > level[i - 1] + 8.0) {
            const std::size_t end = std::min(level.size(), i + 5);
            b.at.push_back(static_cast<double>(i) * 0.005);
            b.db.push_back(*std::max_element(level.begin() + static_cast<std::ptrdiff_t>(i),
                                             level.begin() + static_cast<std::ptrdiff_t>(end)));
            i = end;
        }
    }
    return b;
}
// As the owner chose it: sound.backfire's own default.
constexpr double kChosen = SoundParams{}.backfire;
EngineFaults starving(double much) {
    EngineFaults f = dying(EngineEnd::Starved, 3'000);
    f.bang = static_cast<std::int32_t>(much * kUnity);
    return f;
}
EngineFaults coughing(double cough, double much) {
    EngineFaults f;
    f.miss = kUnity / 5;
    f.cough = static_cast<std::int32_t>(cough * kUnity);
    f.bang = static_cast<std::int32_t>(much * kUnity);
    return f;
}
// The mean of how many, over forty engines.
double how_many(const EngineFaults& f, double seconds) {
    double all = 0.0;
    for (std::uint32_t s = 1; s <= 40; ++s) {
        all += static_cast<double>(backfires(f, seconds, s).at.size()) / 40.0;
    }
    return all;
}

} // namespace

TEST_CASE(
    "A sputtering engine backfires all through it, at uneven times and none alike, and not once it "
    "has stopped") {
    CHECK(how_many(starving(kChosen), 4.0) > 9.0);
    CHECK(how_many(starving(kChosen), 4.0) < 15.0);
    CHECK(how_many(starving(kChosen / 2.0), 4.0) < how_many(starving(kChosen), 4.0) - 2.0);
    CHECK(how_many(starving(0.0), 4.0) == 0.0);
    std::vector<double> gaps;
    int hard = 0;
    for (std::uint32_t s = 1; s <= 40; ++s) {
        const Backfires b = backfires(starving(kChosen), 5.0, s);
        std::vector<double> loud = b.db;
        for (std::size_t i = 0; i < b.at.size(); ++i) {
            CHECK(b.at[i] < 2.9); // (its last tenth, and after: only the wind turns it)
            for (std::size_t k = i + 1; k < b.at.size(); ++k) {
                CHECK(b.db[i] != b.db[k]);
            }
            if (i > 0) {
                gaps.push_back(b.at[i] - b.at[i - 1]);
            }
        }
        std::sort(loud.begin(), loud.end());
        hard += loud.size() > 2 && loud.back() > loud[loud.size() / 2] + 3.0 ? 1 : 0;
    }
    CHECK(hard > 26); // one far harder than the rest, most times
    // Never a beat: the gaps spread at least half as wide as they are long.
    double mean = 0.0;
    for (const double g : gaps) {
        mean += g / static_cast<double>(gaps.size());
    }
    double spread = 0.0;
    for (const double g : gaps) {
        spread += (g - mean) * (g - mean) / static_cast<double>(gaps.size());
    }
    CHECK(std::sqrt(spread) > 0.5 * mean);
}

TEST_CASE(
    "A badly hurt engine's coughs backfire now and then, more the nearer it is to dead, fewer and "
    "softer than its last fuel's") {
    const double some = how_many(coughing(0.2, kChosen), 20.0);
    const double most = how_many(coughing(1.0, kChosen), 20.0);
    CHECK(some > 0.2);
    CHECK(most > 3.0 * some);
    CHECK(most / 20.0 < 0.4 * how_many(starving(kChosen), 4.0) / 3.0); // a second
    CHECK(how_many(coughing(0.0, kChosen), 20.0) == 0.0);              // no cough, none
    const auto middle = [](const EngineFaults& f, double seconds) {
        std::vector<double> all;
        for (std::uint32_t s = 1; s <= 40; ++s) {
            const Backfires b = backfires(f, seconds, s);
            all.insert(all.end(), b.db.begin(), b.db.end());
        }
        std::sort(all.begin(), all.end());
        return all[all.size() / 2];
    };
    CHECK(middle(coughing(1.0, kChosen), 20.0) < middle(starving(kChosen), 4.0) - 3.0);
}

TEST_CASE("The other deaths never backfire, and the rest of a sputter is as it was without") {
    for (const EngineEnd end :
         {EngineEnd::ShotOut, EngineEnd::BurntOut, EngineEnd::JetShotOut, EngineEnd::JetStarved}) {
        CAPTURE(static_cast<int>(end));
        EngineFaults f = dying(end, 1'000);
        const Samples quiet = on_model(f, 72'000);
        f.bang = 2 * kUnity;
        CHECK(on_model(f, 72'000) == quiet);
    }
    // They only add: under the ceiling, a sputter's samples but for theirs are the same.
    for (std::uint32_t s = 1; s <= 10; ++s) {
        const Backfires b = backfires(starving(kChosen), 4.0, s);
        REQUIRE_FALSE(b.at.empty());
        const auto before = static_cast<std::size_t>(b.at.front() * 48'000.0) - 480;
        CHECK(std::all_of(b.samples.begin(),
                          b.samples.begin() + static_cast<std::ptrdiff_t>(before),
                          [](double x) { return x == 0.0; }));
    }
}

TEST_CASE("A backfire is a dry report: no click, no ring, a thump under a crack") {
    for (std::uint32_t s = 1; s <= 12; ++s) {
        CAPTURE(s);
        const Backfires b = backfires(starving(kChosen), 4.0, s);
        Samples led(4'096, 0);
        for (const double x : b.samples) {
            // (eased under full scale, as the game plays them)
            led.push_back(saturate16(under_ceiling(static_cast<std::int64_t>(x))));
        }
        CHECK(biggest_step(led) < 0.90);
        CHECK(band_share_db(led, 6'000.0, 24'001.0) < -12.0);
        CHECK(band_share_db(led, 40.0, 250.0) > -12.0);
        CHECK(band_share_db(led, 1'000.0, 4'000.0) > -12.0);
        CHECK(held_note_db(led, 0.0) < 9.0);
    }
}

TEST_CASE("Backfires are the same samples on every compiler (golden hashes)") {
    CHECK(hash_samples(on_model(starving(1.0), 9'600 + 160'000)) == 0x7a9cd6caf75838b0ull);
    CHECK(hash_samples(on_model(starving(2.0), 9'600 + 160'000)) == 0xb523acb5d853554bull);
    CHECK(hash_samples(on_model(coughing(1.0, 1.0), 9'600 + 240'000)) == 0x16ef8b377af467acull);
    EngineFaults last;
    last.starve = kUnity * 3 / 4;
    last.bang = kUnity;
    CHECK(hash_samples(alone(last, 144'000)) == 0xc80d633e3612a868ull);
    // (and a cough's and the last fuel's at the owner's strength)
    CHECK(hash_samples(on_model(coughing(1.0, 2.0), 9'600 + 240'000)) == 0x5348689773cabe09ull);
    last.bang = 2 * kUnity;
    CHECK(hash_samples(alone(last, 144'000)) == 0x2a849dc29fff800full);
}

TEST_CASE(
    "An engine's level is taken off inside it, gliding, before its samples are cut; at 1 it does "
    "nothing") {
    // Twice as loud as it can be told apart from: a racing engine's own loudness goes over full
    // scale, and a gain after it only turns the flat tops down.
    EngineInputs in = flat_out();
    EngineModel whole;
    EngineModel half;
    whole.start(twelve(), 5, in);
    in.level = kUnity / 2;
    half.start(twelve(), 5, in);
    Samples a(24'000);
    Samples b(24'000);
    whole.render(a.data(), 24'000);
    half.render(b.data(), 24'000);
    for (std::size_t i = 0; i < a.size(); ++i) {
        CHECK(std::abs(2 * b[i] - a[i]) <= 2);
    }
    CHECK(whole.cut() == 0);
    // From one to the other over a block, with no step.
    in.level = kUnity;
    half.set(in);
    half.render(b.data(), 24'000);
    whole.render(a.data(), 24'000);
    for (std::size_t i = 2 * kEngineBlock; i < a.size(); ++i) {
        CHECK(a[i] == b[i]);
    }
    CHECK(biggest_step(b) < 1.2 * biggest_step(a));
}
