#include "core/engine_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "core/hash.hpp"
#include "core/sound_sheet.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr int kRate = 48000;

// A plain vee: no trims, wander, jitter or noise unless a test adds them.
constexpr const char* kPlain = "name PLAIN\n"
                               "layout vee 12 60\n"
                               "order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"
                               "rpm idle 600\n"
                               "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n"
                               "pulse rise 0.4 decay 0.9 dip 0.6\n"
                               "stub 0.17\n"
                               "formant 300 1.4 -2\n";

// Every built line, a whine, a fan, a turbo's muffle, a pipe and a high-cut too, for the golden
// hash.
constexpr const char* kEvery = "name EVERY\n"
                               "layout vee 12 60\n"
                               "order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"
                               "angles 0 55 120 185 240 300 360 415 480 545 600 660\n"
                               "rpm idle 600\n"
                               "supercharger 2 gears 5.79 7.06 vanes 16 15 level -20\n"
                               "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n"
                               "pulse rise 0.3 decay 1.2 dip 0.4\n"
                               "closed 0.2\n"
                               "stub 0.12 q 2 level -6\n"
                               "pipe right 0.25 q 1.8 level -5\n"
                               "formant 220 2 -4\n"
                               "formant 900 1.5 -10\n"
                               "direct -12\n"
                               "flow 0.4\n"
                               "jitter 0.25 timing 0.1 wander 0.03 1.0\n"
                               "trim 0 -1 1 0 -2 1 0 1 -1 0 2 -1\n"
                               "afterfire 0.6 rate 10 for 1\n"
                               "fan 12 1.72 level -20\n"
                               "turbo muffle 2000 level -3\n"
                               "highcut 6000\n";

// A radial of five, its outlets in two groups.
constexpr const char* kRadial = "name RADIAL\n"
                                "layout radial 1 5\n"
                                "order 1 3 5 2 4\n"
                                "rpm idle 600\n"
                                "outlets groups left 1 2 3 right 4 5\n"
                                "pulse rise 0.4 decay 0.9 dip 0.6\n"
                                "stub 0.1\n";

constexpr EngineRow kSpitfireIX{3000, 4, 4770, 3280};

// The engine families on the model, each as the sheet's plane plays it (game/engine_sheet.cpp: its
// row's rated rpm, blades and reduction, its prop's diameter) and its idle.
struct Family {
    const char* id;
    EngineRow row;
    int idle;
};
constexpr Family kFamilies[] = {
    {"merlin", {3000, 3, 4770, 3280}, 600},      {"merlin-2stage", {3000, 4, 4770, 3277}, 600},
    {"db60x", {2800, 3, 5940, 3000}, 600},       {"bmw801", {2700, 3, 5430, 3300}, 550},
    {"double-wasp", {2700, 3, 5000, 3988}, 500}, {"double-wasp-turbo", {2700, 4, 5000, 3708}, 500},
};

EngineSpec spec_of(const std::string& text) {
    const EngineSpecParse p = parse_engine_spec(text);
    for (const RecipeError& e : p.errors) {
        CAPTURE(e.line);
        CAPTURE(e.message);
        CHECK(false);
    }
    return p.spec;
}

std::optional<std::string> shipped(std::string_view variant) {
    const std::filesystem::path path = std::filesystem::path(WOF_ASSETS_DIR) / "sound" / "engines" /
                                       (std::string(variant) + ".txt");
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

EngineSpec shipped_spec(std::string_view variant) {
    const std::optional<std::string> text = shipped(variant);
    REQUIRE(text.has_value());
    const EngineSpecParse p = parse_engine_spec(*text, shipped);
    REQUIRE(p.ok());
    return p.spec;
}

EngineInputs inputs(int rpm, double load, int airspeed = 0) {
    return {rpm * kUnity, static_cast<std::int32_t>(std::lround(load * kUnity)), 0, airspeed};
}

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

std::int16_t peak(const std::vector<std::int16_t>& s, std::size_t from, std::size_t to) {
    int top = 0;
    for (std::size_t i = from; i < to; ++i) {
        top = std::max(top, std::abs(static_cast<int>(s[i])));
    }
    return static_cast<std::int16_t>(top);
}

// The level (dB) of `hz` in `s`, Hann-windowed.
double level_at(const std::vector<std::int16_t>& s, double hz) {
    constexpr double kPi = 3.14159265358979323846;
    double re = 0.0;
    double im = 0.0;
    const auto n = static_cast<double>(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        const double t = static_cast<double>(i);
        const double w = 0.5 - 0.5 * std::cos(2.0 * kPi * t / n);
        re += w * s[i] * std::cos(2.0 * kPi * hz * t / kRate);
        im += w * s[i] * std::sin(2.0 * kPi * hz * t / kRate);
    }
    return 10.0 * std::log10(re * re + im * im + 1.0);
}

} // namespace

TEST_CASE("A dB level is a Q16 gain, worked out with integers") {
    CHECK(gain_of_cdb(0) == kUnity);
    CHECK(std::abs(gain_of_cdb(-600) - 32'845) <= 40);   // -6 dB: 0.501
    CHECK(std::abs(gain_of_cdb(600) - 130'762) <= 160);  // +6 dB: 1.995
    CHECK(std::abs(gain_of_cdb(-2000) - 6'554) <= 10);   // -20 dB: 0.1
    CHECK(std::abs(gain_of_cdb(2000) - 655'360) <= 800); // +20 dB: 10
    CHECK(gain_of_cdb(-9600) >= 0);
    CHECK(gain_of_cdb(-9600) < 2);
}

TEST_CASE("An engine's seed comes from its variant, its engine and its voice") {
    CHECK(engine_seed("merlin-2stage", 0, 0) == engine_seed("merlin-2stage", 0, 0));
    CHECK(engine_seed("merlin-2stage", 0, 0) != engine_seed("merlin-2stage", 1, 0));
    CHECK(engine_seed("merlin-2stage", 0, 0) != engine_seed("merlin-2stage", 0, 1));
    CHECK(engine_seed("merlin-2stage", 0, 0) != engine_seed("merlin", 0, 0));
}

TEST_CASE("The model is plain fixed-size data: it allocates nothing, so the audio thread can run "
          "it") {
    static_assert(std::is_trivially_copyable_v<EngineBuild>);
    static_assert(std::is_trivially_copyable_v<EngineModel>);
    CHECK(sizeof(EngineModel) < 16 * 1024);
}

TEST_CASE("A spec and seed give the same samples every time; another seed, others") {
    const EngineBuild b = build_engine(spec_of(kEvery), kSpitfireIX);
    const std::vector<std::int16_t> one = render_engine(b, 7, inputs(1800, 0.5, 120), kRate / 2);
    const std::vector<std::int16_t> two = render_engine(b, 7, inputs(1800, 0.5, 120), kRate / 2);
    const std::vector<std::int16_t> other = render_engine(b, 8, inputs(1800, 0.5, 120), kRate / 2);
    CHECK(one == two);
    CHECK(one != other);
}

TEST_CASE("However it's cut into blocks, the model plays the same samples") {
    const EngineBuild b = build_engine(spec_of(kEvery), kSpitfireIX);
    const std::vector<std::int16_t> whole = render_engine(b, 3, inputs(3000, 1.0, 150), 6000);
    EngineModel m;
    m.start(b, 3, inputs(3000, 1.0, 150));
    std::vector<std::int16_t> cut(6000);
    int at = 0;
    for (const int n : {1, 7, 255, 256, 257, 1000, 4224}) {
        m.render(cut.data() + at, n);
        at += n;
    }
    REQUIRE(at == 6000);
    CHECK(cut == whole);
    CHECK(m.position() == 6000);
}

TEST_CASE("Stopped, it's silent") {
    const EngineBuild b = build_engine(spec_of(kEvery), kSpitfireIX);
    const std::vector<std::int16_t> s = render_engine(b, 1, inputs(0, 0.0), kRate / 4);
    CHECK(peak(s, 0, s.size()) == 0);
}

TEST_CASE("Stopped, it stays silent: four minutes after a stop, not one firing") {
    // design/sound_engine_model.md, step 4: the phase step's glide over a block, truncated, left
    // a stopped crank still creeping round, a lone firing every 29-219 s. Each block now starts
    // exactly where the last one's glide ended: 0 once stopped.
    for (const char* text : {kEvery, kPlain}) {
        const EngineBuild b = build_engine(spec_of(text), kSpitfireIX);
        EngineModel m;
        m.start(b, 5, inputs(3000, 1.0, 150));
        std::vector<std::int16_t> block(kRate / 10);
        m.render(block.data(), static_cast<int>(block.size()));
        m.set(inputs(0, 1.0, 0));
        int highest = -32768;
        int lowest = 32767;
        for (int i = 0; i < 2400; ++i) {
            m.render(block.data(), static_cast<int>(block.size()));
            // From 2 s on, once its rings have died away: nothing moves (a two-pole filter's
            // last bit may stay put, -2 at most: 84 dB down, and still).
            if (i >= 20) {
                for (const std::int16_t v : block) {
                    highest = std::max<int>(highest, v);
                    lowest = std::min<int>(lowest, v);
                }
            }
        }
        CHECK(highest == lowest);
        CHECK(std::abs(highest) <= 2);
    }
}

TEST_CASE("The load glides to its input and ends exactly on it") {
    const EngineBuild b = build_engine(spec_of(kPlain), kSpitfireIX);
    EngineModel m;
    m.start(b, 2, inputs(2400, 0.0));
    std::vector<std::int16_t> block(kEngineBlock);
    for (const std::int32_t to : {kUnity - 1, 3, kUnity / 3 + 5, 0, kUnity}) {
        CAPTURE(to);
        m.set({2400 * kUnity, to, 0, 0});
        m.render(block.data(), kEngineBlock);
        // A glide, not a jump...
        CHECK(m.load() != to);
        for (int i = 0; i < 200; ++i) {
            m.render(block.data(), kEngineBlock);
        }
        // ... ending on it, not a few units short (a step of an eighth of what's left rounds to
        // nothing below 8).
        CHECK(m.load() == to);
    }
}

TEST_CASE("No firing is dropped at the most the parser allows; past it each is counted") {
    // kMaxActivePulses: 24 events, a pulse at the 42.6 ms limit (2 x rise + 7 x decay at a dip of
    // 1: 42.5 ms), the longest pipe on one bank and the shortest stub on the other, the size,
    // timing and wander spreads at their limits, at 4,000 rpm (the game's highest rated) through
    // a chop and a dive's pops.
    std::string most = "name MOST\nlayout vee 24 60\norder";
    for (int c = 1; c <= 12; ++c) {
        most += " " + std::to_string(c) + "A " + std::to_string(c) + "B";
    }
    most += "\nrpm idle 600\n"
            "outlets stubs 12 side spacing 0.15 from 0.6 height 0.3\n"
            "pulse rise 2 decay 5.5 dip 1\n"
            "stub 0.03\n"
            "pipe left 1\n"
            "jitter 1 timing 0.4 wander 0.1 5\n"
            "afterfire 1 rate 20 for 5\n";
    const EngineBuild b = build_engine(spec_of(most), EngineRow{4000, 4, 4770, 3000});
    REQUIRE(b.events == 24);
    CHECK(b.delay[0] == 78); // (1 m - 0.03) at 600 m/s
    EngineModel m;
    m.start(b, 13, inputs(4000, 1.0, 150));
    std::vector<std::int16_t> s(static_cast<std::size_t>(kRate));
    m.render(s.data(), kRate);
    EngineInputs dive = inputs(4000, 0.0, 200);
    m.set(dive);
    m.render(s.data(), kRate);
    dive.overrun = kUnity;
    m.set(dive);
    for (int i = 0; i < 4; ++i) {
        m.render(s.data(), kRate);
    }
    CHECK(m.dropped() == 0);
    // At three times that (beyond any engine), more than fit: dropped and counted.
    m.set(inputs(12000, 1.0, 150));
    m.render(s.data(), kRate);
    CHECK(m.dropped() > 0);
}

TEST_CASE("A pulse at the parser's limit is never shortened at rated rpm and full load") {
    // The parser takes a pulse whose end at rated rpm and full load is within the table: the model
    // plays it as written there. Longer, stretched at low rpm or load, it's the pulse that fills
    // the table, its rise and decay in the spec's own proportion.
    static EnginePulse pulse;
    struct Limit {
        const char* line;
        std::int64_t rise_us;
        std::int64_t decay_us;
    };
    for (const Limit& l : {Limit{"pulse rise 2 decay 5.5 dip 1", 2000, 5500},
                           Limit{"pulse rise 0.05 decay 3.26 dip 0.5", 50, 3260},
                           Limit{"pulse rise 1 decay 0.8 dip 0.143", 1000, 800}}) {
        CAPTURE(l.line);
        std::string text = kPlain;
        text.replace(text.find("pulse rise 0.4 decay 0.9 dip 0.6"), 32, l.line);
        const EngineSpec spec = spec_of(text);
        const std::int64_t end =
            pulse_end_q8(pulse_q8_of_us(l.rise_us), pulse_q8_of_us(l.decay_us), spec.dip);
        CHECK(end > kMaxPulseEndQ8 - (32 << 8)); // within a few samples of the limit
        for (const int rated : {2400, 3000, 4000}) {
            CAPTURE(rated);
            const EngineBuild b = build_engine(spec, EngineRow{rated, 0, 0, 0});
            engine_pulse(b, std::int64_t{rated} * kUnity, kUnity, pulse);
            CHECK(pulse.rise_q8 == pulse_q8_of_us(l.rise_us));
            CHECK(pulse.tau_q8 == pulse_q8_of_us(l.decay_us));
            CHECK(pulse.length == (end >> 8) + 1);
            // At a quarter of rated, stretched past the table: the same proportion, filling it.
            engine_pulse(b, std::int64_t{rated / 4} * kUnity, 0, pulse);
            CHECK(pulse.length >= kMaxPulseSamples - 2);
            CHECK(static_cast<double>(pulse.rise_q8) / static_cast<double>(pulse.tau_q8) ==
                  doctest::Approx(static_cast<double>(pulse_q8_of_us(l.rise_us)) /
                                  static_cast<double>(pulse_q8_of_us(l.decay_us)))
                      .epsilon(0.01));
        }
    }
}

TEST_CASE("A vee's banks and a radial's outlet groups each sound from their own group") {
    const EngineRow bare{3000, 0, 0, 0};
    // A vee: its banks, in turn.
    const EngineBuild vee = build_engine(spec_of(kPlain), bare);
    CHECK(vee.groups == 2);
    for (int e = 0; e < 12; ++e) {
        CHECK(vee.event_group[static_cast<std::size_t>(e)] == e % 2);
    }
    // A radial: the outlets' groups (order 1 3 5 2 4: left left right left right).
    const EngineBuild radial = build_engine(spec_of(kRadial), bare);
    CHECK(radial.groups == 2);
    const std::uint8_t expected[] = {0, 0, 1, 0, 1};
    for (int e = 0; e < 5; ++e) {
        CHECK(radial.event_group[static_cast<std::size_t>(e)] ==
              expected[static_cast<std::size_t>(e)]);
    }
    // Each group's ring: the stub's (0.1 m: 1,500 Hz) unless a pipe gives its own.
    CHECK(radial.ring[0].mhz == 1'500'000);
    CHECK(radial.ring[1].mhz == 1'500'000);
    CHECK(radial.delay[0] == 0);
    CHECK(radial.delay[1] == 0);
}

TEST_CASE("A group's longer pipe rings lower and its pulses arrive later, by its length at 600 "
          "m/s") {
    const EngineRow bare{3000, 0, 0, 0};
    const EngineBuild plain = build_engine(spec_of(kRadial), bare);
    const EngineBuild piped = build_engine(spec_of(std::string(kRadial) + "pipe left 1\n"), bare);
    // 1 m: a quarter-wave at 150 Hz; 0.9 m longer than the right's stub, 1.5 ms: 72 samples.
    CHECK(piped.ring[0].mhz == 150'000);
    CHECK(piped.ring[1].mhz == 1'500'000);
    CHECK(piped.delay[0] == 72);
    CHECK(piped.delay[1] == 0);
    // The first firing is the left group's (cylinder 1): heard 72 samples later.
    const auto first_sound = [](const EngineBuild& b) {
        const std::vector<std::int16_t> s = render_engine(b, 3, inputs(600, 1.0), kRate / 4);
        const auto it = std::find_if(s.begin(), s.end(), [](std::int16_t v) { return v != 0; });
        return static_cast<int>(it - s.begin());
    };
    const int now = first_sound(plain);
    CHECK(now > 900);
    CHECK(first_sound(piped) == now + 72);
}

TEST_CASE("A cooling fan hums at its blade-pass, softer with the rpm squared, silent stopped") {
    const EngineRow bare{2700, 0, 0, 0};
    const EngineBuild with =
        build_engine(spec_of(std::string(kPlain) + "fan 12 1.72 level 0\n"), bare);
    const EngineBuild none = build_engine(spec_of(kPlain), bare);
    // The BMW 801's: 12 blades at 1.72 x crank, 2,700 / 60 x 12 x 1.72 = 928.8 Hz.
    const std::vector<std::int16_t> rated = render_engine(with, 4, inputs(2700, 1.0), kRate);
    const std::vector<std::int16_t> plain = render_engine(none, 4, inputs(2700, 1.0), kRate);
    CHECK(level_at(rated, 928.8) > level_at(plain, 928.8) + 20.0);
    // At half the rpm, at half the frequency and a quarter the size (12 dB down).
    const std::vector<std::int16_t> half = render_engine(with, 4, inputs(1350, 1.0), kRate);
    CHECK(level_at(rated, 928.8) - level_at(half, 464.4) == doctest::Approx(12.0).epsilon(0.25));
    CHECK(peak(render_engine(with, 4, inputs(0, 1.0), kRate / 4), 0, kRate / 4) == 0);
}

TEST_CASE("A turbo muffles the exhaust, darker and quieter; the prop it leaves alone") {
    const std::string turbo = std::string(kPlain) + "turbo muffle 500 level -6\n";
    const EngineRow bare{3000, 0, 0, 0};
    const std::vector<std::int16_t> muffled =
        render_engine(build_engine(spec_of(turbo), bare), 6, inputs(3000, 1.0), kRate);
    const std::vector<std::int16_t> open =
        render_engine(build_engine(spec_of(kPlain), bare), 6, inputs(3000, 1.0), kRate);
    const EngineMeasures m = engine_measures(muffled, 300.0, 12);
    const EngineMeasures o = engine_measures(open, 300.0, 12);
    CHECK(m.rms_db < o.rms_db - 3.0);
    CHECK(m.above_2k_db < o.above_2k_db - 10.0);
    // The prop's blade-pass (95.4 Hz, well above the exhaust there) is as loud either way.
    const std::vector<std::int16_t> prop_muffled =
        render_engine(build_engine(spec_of(turbo), kSpitfireIX), 6, inputs(3000, 1.0, 150), kRate);
    const std::vector<std::int16_t> prop_open =
        render_engine(build_engine(spec_of(kPlain), kSpitfireIX), 6, inputs(3000, 1.0, 150), kRate);
    CHECK(std::abs(level_at(prop_muffled, 95.4) - level_at(prop_open, 95.4)) < 1.5);
}

TEST_CASE("A closed throttle's firings are `closed` of a full one's, an eighth unless the spec "
          "says (decided 39)") {
    const EngineRow bare{3000, 0, 0, 0};
    const EngineBuild eighth = build_engine(spec_of(kPlain), bare);
    const EngineBuild half = build_engine(spec_of(std::string(kPlain) + "closed 0.5\n"), bare);
    CHECK(eighth.closed == kUnity / 8);
    CHECK(half.closed == kUnity / 2);
    // At no load four times the size...
    const std::vector<std::int16_t> quiet = render_engine(eighth, 3, inputs(1200, 0.0), kRate);
    const std::vector<std::int16_t> loud = render_engine(half, 3, inputs(1200, 0.0), kRate);
    CHECK(rms(loud, 0, loud.size()) / rms(quiet, 0, quiet.size()) ==
          doctest::Approx(4.0).epsilon(0.1));
    // ... and at full load the same.
    CHECK(render_engine(eighth, 3, inputs(3000, 1.0), kRate / 2) ==
          render_engine(half, 3, inputs(3000, 1.0), kRate / 2));
}

TEST_CASE("It fires at the rpm's firing frequency, at idle and at full power") {
    const EngineBuild b = build_engine(spec_of(kPlain), kSpitfireIX);
    for (const int rpm : {1200, 2630, 3000}) {
        CAPTURE(rpm);
        const std::vector<std::int16_t> s = render_engine(b, 5, inputs(rpm, 0.6), 2 * kRate);
        const double firing = rpm * 12 / 120.0;
        const EngineMeasures m = engine_measures(s, firing, 12);
        CHECK(std::abs(m.firing_hz - firing) < firing * 0.01);
        CHECK(m.pulse_db > 6.0);
    }
}

TEST_CASE("The load sets how loud it is; at no load it still runs") {
    const EngineBuild b = build_engine(spec_of(kPlain), kSpitfireIX);
    const std::vector<std::int16_t> none = render_engine(b, 5, inputs(2400, 0.0), kRate / 2);
    const std::vector<std::int16_t> full = render_engine(b, 5, inputs(2400, 1.0), kRate / 2);
    const double quiet = rms(none, 0, none.size());
    const double loud = rms(full, 0, full.size());
    CHECK(quiet > 30.0);
    CHECK(loud > 2.0 * quiet);
}

TEST_CASE("Trims make the cycle uneven; timing jitter and wander make the intervals uneven") {
    const std::string head = kPlain;
    const auto measure = [](const std::string& text) {
        const EngineBuild b = build_engine(spec_of(text), EngineRow{3000, 0, 0, 0});
        return engine_measures(render_engine(b, 11, inputs(2400, 0.8), 2 * kRate), 240.0, 12);
    };
    const EngineMeasures even = measure(head);
    const EngineMeasures trimmed = measure(head + "trim 3 -3 0 0 -3 3 0 0 3 -3 0 0\n");
    const EngineMeasures jittered = measure(head + "jitter 0.3 timing 0.15\n");
    CHECK(even.cv_fixed < 0.05);
    CHECK(trimmed.cv_fixed > even.cv_fixed + 0.1);
    CHECK(even.interval_sd < 0.08);
    CHECK(jittered.interval_sd > 0.15);
    CHECK(jittered.cv_random > even.cv_random + 0.1);
}

TEST_CASE("The prop plays its blade-pass, its blades x its turns") {
    const EngineSpec spec = spec_of(kPlain);
    const std::vector<std::int16_t> with =
        render_engine(build_engine(spec, kSpitfireIX), 2, inputs(3000, 1.0, 150), kRate);
    const std::vector<std::int16_t> without = render_engine(
        build_engine(spec, EngineRow{3000, 0, 0, 0}), 2, inputs(3000, 1.0, 150), kRate);
    const double blade_pass = 3000.0 / 60.0 * 0.477 * 4.0; // 95.4 Hz
    CHECK(level_at(with, blade_pass) > level_at(without, blade_pass) + 10.0);
}

TEST_CASE("Every pulse ends near 0, sums to about 0 and peaks at its spike, over the pulse's "
          "ranges and from 200 rpm to rated") {
    // design/sound_engine_model.md, The model's numbers: a pulse longer than the table (stretched
    // at low rpm) is shortened to fit, never cut off with a step (a click each firing), and its dip
    // is always whole, so the dip's scaling stays about 1.
    static EnginePulse pulse;
    int tried = 0;
    int refused = 0;
    // The review's cases among them: rise 0.5, decay 3, dip 0.6 at 418-480 rpm on a 3,000 rpm
    // row, and at a 600 rpm idle on the Sabre's 3,700.
    for (const char* rise : {"0.05", "0.4", "0.5", "2"}) {
        for (const char* decay : {"0.2", "0.9", "3", "8"}) {
            for (const char* dip : {"0.05", "0.3", "0.6", "1"}) {
                const std::string line =
                    std::string("pulse rise ") + rise + " decay " + decay + " dip " + dip;
                std::string text = kPlain;
                text.replace(text.find("pulse rise 0.4 decay 0.9 dip 0.6"), 32, line);
                const EngineSpecParse p = parse_engine_spec(text);
                if (!p.ok()) {
                    // Too long at rated rpm and full load: the parser's to refuse.
                    CAPTURE(line);
                    CHECK(p.errors[0].message.find("at most 42.6 ms") != std::string::npos);
                    ++refused;
                    continue;
                }
                const double depth = std::stod(dip) * 32767.0;
                for (const int rated : {2400, 3000, 3700}) {
                    const EngineBuild b = build_engine(p.spec, EngineRow{rated, 0, 0, 0});
                    for (const int rpm : {200, 300, 418, 480, 600, 1200, 2000, rated}) {
                        for (const double load : {0.0, 0.25, 1.0}) {
                            CAPTURE(line);
                            CAPTURE(rated);
                            CAPTURE(rpm);
                            CAPTURE(load);
                            engine_pulse(b, std::int64_t{rpm} * kUnity, std::lround(load * kUnity),
                                         pulse);
                            REQUIRE(pulse.length > 0);
                            REQUIRE(pulse.length <= kMaxPulseSamples);
                            std::int64_t sum = 0;
                            std::int64_t up = 0;
                            int top = 0;
                            int bottom = 0;
                            for (int t = 0; t < pulse.length; ++t) {
                                const int v = pulse.table[static_cast<std::size_t>(t)];
                                sum += v;
                                up += std::max(v, 0);
                                top = std::max(top, v);
                                bottom = std::min(bottom, v);
                            }
                            // Ends near 0: its dip at e^-6, at most 0.25% of full scale.
                            CHECK(
                                std::abs(pulse.table[static_cast<std::size_t>(pulse.length - 1)]) <=
                                100);
                            // No area (no offset), to within the rounding.
                            CHECK(std::abs(sum) <= 2 * pulse.length + up / 200);
                            // The spike on top; the dip no deeper than its own share of it.
                            CHECK(top >= 10'000);
                            CHECK(bottom >= -depth * 1.1 - 1.0);
                            ++tried;
                        }
                    }
                }
            }
        }
    }
    CHECK(tried > 1000);
    CHECK(refused > 0);
}

TEST_CASE("The shipped Merlin's pulse lengthens as the rpm falls, and at idle and 200 rpm still "
          "ends near 0") {
    const EngineBuild b = build_engine(shipped_spec("merlin-2stage"), kSpitfireIX);
    static EnginePulse pulse;
    int longer = 0;
    for (const int rpm : {3000, 2630, 1800, 1200, 600, 200}) {
        CAPTURE(rpm);
        engine_pulse(b, std::int64_t{rpm} * kUnity, 0, pulse);
        CHECK(pulse.length >= longer);
        longer = pulse.length;
        CHECK(std::abs(pulse.table[static_cast<std::size_t>(pulse.length - 1)]) <= 100);
    }
    // At idle it fills the table: as long as it may be, not cut off.
    engine_pulse(b, std::int64_t{600} * kUnity, 0, pulse);
    CHECK(pulse.length >= kMaxPulseSamples - 2);
}

TEST_CASE("The supercharger whines at rpm x its high gear x vanes / 60, a tone a stage") {
    const EngineRow bare{3000, 0, 0, 0};
    const std::string two = std::string(kPlain) + "supercharger 2 gears 5 8 vanes 10 12 level 0\n";
    const std::vector<std::int16_t> with =
        render_engine(build_engine(spec_of(two), bare), 4, inputs(3000, 1.0), kRate);
    const std::vector<std::int16_t> without =
        render_engine(build_engine(spec_of(kPlain), bare), 4, inputs(3000, 1.0), kRate);
    // The high gear's (decided 25): 3,000 x 8 x 10 / 60 = 4,000 Hz, and x 12, 4,800 Hz; not the
    // low gear's 2,500 Hz.
    CHECK(level_at(with, 4000.0) > level_at(without, 4000.0) + 20.0);
    CHECK(level_at(with, 4800.0) > level_at(without, 4800.0) + 20.0);
    CHECK(level_at(with, 2500.0) < level_at(with, 4000.0) - 60.0);
}

TEST_CASE("A supercharger with no vanes builds no whine (decided 17, 24)") {
    const EngineRow bare{3000, 0, 0, 0};
    const EngineBuild no_vanes = build_engine(
        spec_of(std::string(kPlain) + "supercharger 2 gears 5.79 7.06 level 0\n"), bare);
    CHECK(no_vanes.whines == 0);
    const EngineBuild none = build_engine(spec_of(kPlain), bare);
    CHECK(render_engine(no_vanes, 4, inputs(3000, 1.0), kRate / 2) ==
          render_engine(none, 4, inputs(3000, 1.0), kRate / 2));
}

TEST_CASE("The whine stops with the crank and never reaches 24 kHz") {
    const EngineRow bare{3000, 0, 0, 0};
    const std::string whine = std::string(kPlain) + "supercharger 1 gears 8 vanes 10 level 0\n";
    // Stopped after a quarter second: once the resonators have rung down, nothing (not the
    // whine frozen at its last phase, an offset).
    const std::vector<std::int16_t> stop =
        render_engine(build_engine(spec_of(whine), bare), 4, inputs(3000, 1.0), kRate, 0, kRate / 4,
                      inputs(0, 1.0));
    CHECK(peak(stop, kRate * 3 / 4, stop.size()) <= 1);
    // 3,000 x 15 x 40 / 60 = 30 kHz would fold back down: faded out from 16 kHz, gone by 20.
    const std::string shrill = std::string(kPlain) + "supercharger 1 gears 15 vanes 40 level 0\n";
    const EngineBuild high = build_engine(spec_of(shrill), bare);
    const EngineBuild none = build_engine(spec_of(kPlain), bare);
    CHECK(render_engine(high, 4, inputs(3000, 1.0), kRate / 2) ==
          render_engine(none, 4, inputs(3000, 1.0), kRate / 2));
    CHECK(render_engine(high, 4, inputs(2000, 1.0), kRate / 2) ==
          render_engine(none, 4, inputs(2000, 1.0), kRate / 2));
    // At 1,000 rpm (10 kHz) it's there.
    const std::vector<std::int16_t> low = render_engine(high, 4, inputs(1000, 1.0), kRate);
    const std::vector<std::int16_t> low_none = render_engine(none, 4, inputs(1000, 1.0), kRate);
    CHECK(level_at(low, 10000.0) > level_at(low_none, 10000.0) + 20.0);
}

TEST_CASE("Angles move the firing events: pairs 20 degrees apart beat at half the firing rate") {
    const EngineRow bare{3000, 0, 0, 0};
    const EngineBuild even = build_engine(spec_of(kPlain), bare);
    const EngineBuild pairs = build_engine(
        spec_of(std::string(kPlain) + "angles 0 20 120 140 240 260 360 380 480 500 600 620\n"),
        bare);
    CHECK(even.event_phase[1] ==
          static_cast<std::uint32_t>((std::int64_t{60'000} << 32) / 720'000));
    CHECK(pairs.event_phase[1] ==
          static_cast<std::uint32_t>((std::int64_t{20'000} << 32) / 720'000));
    const EngineMeasures e =
        engine_measures(render_engine(even, 11, inputs(2400, 0.8), 2 * kRate), 240.0, 12);
    const EngineMeasures p =
        engine_measures(render_engine(pairs, 11, inputs(2400, 0.8), 2 * kRate), 240.0, 12);
    // Order 6 of the cycle (120 Hz): nothing with even firing, a strong line with the pairs.
    REQUIRE(e.comb.size() == 24);
    REQUIRE(p.comb.size() == 24);
    CHECK(p.comb[5] > e.comb[5] + 10.0);
}

TEST_CASE("A throttle chop pops: afterfire for a while after it, none with no afterfire") {
    const std::string with = std::string(kPlain) + "afterfire 1 rate 10 for 2\n";
    const auto chop = [](const std::string& text) {
        const EngineBuild b = build_engine(spec_of(text), kSpitfireIX);
        EngineInputs off = inputs(3000, 0.0, 150);
        return render_engine(b, 9, inputs(3000, 1.0, 150), 3 * kRate, 0, kRate, off);
    };
    const std::vector<std::int16_t> pops = chop(with);
    const std::vector<std::int16_t> quiet = chop(kPlain);
    // After the chop (and the load's glide down), the pops stand well above the run.
    const std::size_t after = kRate + kRate / 4;
    CHECK(peak(pops, after, pops.size()) > 2 * peak(quiet, after, quiet.size()));
    // Before it, the same engine.
    CHECK(peak(pops, 0, kRate) < 2 * peak(quiet, 0, kRate));

    // Overrun (throttle back in a dive) pops too, chop or not.
    const EngineBuild b = build_engine(spec_of(with), kSpitfireIX);
    EngineInputs dive = inputs(3000, 0.0, 200);
    const std::vector<std::int16_t> steady = render_engine(b, 9, dive, 2 * kRate);
    dive.overrun = kUnity;
    const std::vector<std::int16_t> overrun = render_engine(b, 9, dive, 2 * kRate);
    CHECK(peak(overrun, 0, overrun.size()) > 2 * peak(steady, 0, steady.size()));
}

TEST_CASE("The model gives the same samples on every compiler (golden hashes)") {
    struct Golden {
        const char* what;
        EngineInputs in;
        std::uint64_t hash;
    };
    // Changed on purpose (design/sound_engine_model.md, Determinism and golden hashes):
    // - the review of step 2: a pulse too long for its table is shortened to fit, not cut off
    //   with a step (the idles', and the test spec's, whose 20.3 ms pulse was cut at 20 ms even at
    //   full power); the table grew to 42.7 ms. Full power's are the same.
    // - decided 30: cruise is half throttle, 1,800 rpm (idle 600 + half of 3,000 less 600), no
    //   longer a governed 2,650.
    // - build plan A and B (generic families): the pulse's decay built a sample at a time (one
    //   multiply, its last bits not exp_fixed's), a pulse stretched past the table the same
    //   pulse however far, the phase step's glide ending exactly, the load's too, a closed
    //   throttle's firings an eighth (decided 39, was a quarter), the formants on the groups' sum;
    //   the test spec gained `closed`, `pipe`, `fan` and `turbo`; the shipped specs are the six
    //   families, each at its plane's row (merlin-iii and merlin-66 went).
    // The test spec with every line, through a chop at half a second.
    {
        const EngineBuild b = build_engine(spec_of(kEvery), kSpitfireIX);
        const std::vector<std::int16_t> s =
            render_engine(b, engine_seed("every", 0, 0), inputs(3000, 1.0, 150), kRate, 0,
                          kRate / 2, inputs(3000, 0.0, 150));
        CHECK(hash_samples(s) == 13083341315549413593ull);
    }
    // The shipped families at idle, half throttle and full (the sheet's conditions), a second each.
    const std::uint64_t hashes[][3] = {
        {10955098126849038115ull, 13262205012336847672ull, 6483243808303485651ull}, // merlin
        {4473737504521935695ull, 15897834730325619296ull, 10720087290829055199ull}, // 2stage
        {13173628324558187055ull, 13739173634459351447ull, 3071921642500508684ull}, // db60x
        {2939651623888393814ull, 3109618642366802480ull, 7523387483113292768ull},   // bmw801
        {10876276945780782823ull, 4741228525236594536ull, 3653527184677110106ull},  // double-wasp
        {2667521349675234552ull, 7658105265222787043ull, 1441240763130205669ull},   // its turbo
    };
    for (std::size_t f = 0; f < std::size(kFamilies); ++f) {
        const Family& family = kFamilies[f];
        const EngineBuild b = build_engine(shipped_spec(family.id), family.row);
        const int rated = family.row.rated_rpm;
        const Golden goldens[] = {
            {"idle", inputs(family.idle, 0.0, 0), hashes[f][0]},
            {"half", inputs(family.idle + (rated - family.idle) / 2, 0.5, 120), hashes[f][1]},
            {"full", inputs(rated, 1.0, 150), hashes[f][2]}};
        for (const Golden& g : goldens) {
            CAPTURE(family.id);
            CAPTURE(g.what);
            CHECK(hash_samples(render_engine(b, engine_seed(family.id, 0, 0), g.in, kRate)) ==
                  g.hash);
        }
    }
}
