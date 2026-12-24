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

#include "core/engine_sound.hpp"
#include "core/hash.hpp"
#include "core/loudness.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_sheet.hpp"
#include "core/synth.hpp"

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
    PlaneId plane; // the sheet's plane and engine step
    int step;
};
constexpr Family kFamilies[] = {
    {"merlin", {3000, 3, 4770, 3280}, 600, PlaneId::Spitfire1, 0},
    {"merlin-2stage", {3000, 4, 4770, 3277}, 600, PlaneId::Spitfire9, 1},
    {"db60x", {2800, 3, 5940, 3000}, 600, PlaneId::Bf109G6, 0},
    {"bmw801", {2700, 3, 5430, 3300}, 550, PlaneId::Fw190A8, 0},
    {"double-wasp", {2700, 3, 5000, 3988}, 500, PlaneId::F6F3, 0},
    {"double-wasp-turbo", {2700, 4, 5000, 3708}, 500, PlaneId::P47D, 0},
    {"kotobuki", {2600, 2, 6875, 2900}, 500, PlaneId::Ki27b, 0},
    {"sakae", {2550, 3, 6875, 2900}, 500, PlaneId::A6M2, 0},
    {"sakae-stacks", {2750, 3, 5833, 3050}, 500, PlaneId::A6M5, 0},
    {"ha109", {2650, 3, 6875, 3000}, 500, PlaneId::Ki44, 0},
    {"homare", {2900, 4, 5000, 3050}, 500, PlaneId::Ki84, 0},
    {"allison", {3000, 3, 5000, 3353}, 700, PlaneId::P40E, 0},
    {"allison-turbo", {3000, 3, 5000, 3505}, 700, PlaneId::P38F, 0},
    {"jumo", {2600, 3, 5950, 3400}, 550, PlaneId::Ju87D, 0},
    {"jumo-213", {3250, 3, 4170, 3500}, 600, PlaneId::Fw190D9, 0},
    {"kestrel", {2750, 2, 5530, 3000}, 550, PlaneId::Fury1, 0},
    {"bmw6", {1700, 2, 10000, 3000}, 350, PlaneId::He51B, 0},
    {"sabre", {3700, 4, 2740, 4267}, 700, PlaneId::Tempest5, 0},
};

// The sheet's renders (design/sound_engine_model.md, The sheet's renders): six seconds after a
// quarter-second settle at rated rpm and full load, 150 m/s; the chop to no load at 3 s.
constexpr int kSheetSettle = kRate / 4;
constexpr int kSheetCount = 6 * kRate;

// dBFS of a level (32,768 full scale).
double dbfs(double level) {
    return 20.0 * std::log10(std::max(level, 1e-9) / 32768.0);
}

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

// A family's engine `engine` (0 or 1, a twin's second a little higher: sound.twin_detune's 0.4%)
// as the sheet renders it at full power, chopped at 3 s or not, seeded for `voice`.
std::vector<std::int16_t> sheet_full(const Family& f, int engine, int voice, bool chop) {
    const EngineBuild b = build_engine(shipped_spec(f.id), f.row);
    const std::int64_t rpm_q16 =
        std::int64_t{f.row.rated_rpm} * kUnity * (engine == 0 ? 1000 : 1004) / 1000;
    EngineInputs in = inputs(0, 1.0, 150);
    in.rpm = static_cast<std::int32_t>(rpm_q16);
    EngineInputs off = in;
    off.load = 0;
    return render_engine(b, engine_seed(f.id, engine, voice), in, kSheetCount, kSheetSettle,
                         chop ? kSheetCount / 2 : -1, off);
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

TEST_CASE("A dive's overrun pops at a closed throttle's idle too (decided 47); a chop's don't, and "
          "a stopped engine's never") {
    const std::string with = std::string(kPlain) + "afterfire 1 rate 10 for 2\n";
    const EngineBuild b = build_engine(spec_of(with), kSpitfireIX);
    // At its 600 rpm idle, the throttle shut: the revs follow the throttle (decided 30), so a dive
    // with it shut turns at idle.
    EngineInputs idle = inputs(600, 0.0, 200);
    const std::vector<std::int16_t> steady = render_engine(b, 9, idle, 2 * kRate);
    idle.overrun = kUnity;
    const std::vector<std::int16_t> overrun = render_engine(b, 9, idle, 2 * kRate);
    CHECK(peak(overrun, 0, overrun.size()) > 2 * peak(steady, 0, steady.size()));
    // Half of it: fewer pops, as a pop's place differs, but some.
    idle.overrun = kUnity / 2;
    const std::vector<std::int16_t> half = render_engine(b, 9, idle, 2 * kRate);
    CHECK(peak(half, 0, half.size()) > 2 * peak(steady, 0, steady.size()));
    // A chop down to idle doesn't pop there (not near idle, as before).
    const std::vector<std::int16_t> chop =
        render_engine(b, 9, inputs(600, 1.0, 200), 2 * kRate, 0, kRate / 2, inputs(600, 0.0, 200));
    CHECK(peak(chop, kRate, chop.size()) < 2 * peak(steady, kRate, steady.size()));
    // Stopped (spinning down, nothing firing): no overrun pops.
    EngineInputs dead = idle;
    dead.overrun = kUnity;
    dead.firing = false;
    const std::vector<std::int16_t> spun = render_engine(b, 9, dead, 2 * kRate);
    EngineInputs dead_quiet = dead;
    dead_quiet.overrun = 0;
    CHECK(spun == render_engine(b, 9, dead_quiet, 2 * kRate));
}

TEST_CASE("The high-cut is the spec's times sound.engine_highcut, gliding there, as a recipe's "
          "(decided 50); a spec with none cuts nothing at any scale") {
    const std::string cut = std::string(kPlain) + "highcut 6000\n";
    const EngineBuild b = build_engine(spec_of(cut), kSpitfireIX);
    EngineInputs in = inputs(3000, 1.0, 150);
    const std::vector<std::int16_t> written = render_engine(b, 3, in, kRate);
    in.highcut = kUnity / 2; // 3 kHz
    const std::vector<std::int16_t> lower = render_engine(b, 3, in, kRate);
    in.highcut = 2 * kUnity; // 12 kHz
    const std::vector<std::int16_t> higher = render_engine(b, 3, in, kRate);
    // Around 5 kHz: well down under the 3 kHz cut, up past the 12 kHz one.
    CHECK(level_at(lower, 5000.0) < level_at(written, 5000.0) - 6.0);
    CHECK(level_at(higher, 5000.0) > level_at(written, 5000.0) + 3.0);
    // Its scale held from kMinHighcutScale to kMaxHighcutScale, as a recipe's.
    in.highcut = 1000 * kUnity;
    EngineInputs most = in;
    most.highcut = kMaxHighcutScale;
    CHECK(render_engine(b, 3, in, kRate / 4) == render_engine(b, 3, most, kRate / 4));
    // Changed while it plays, it gets there: from a quarter of a second after the change, more than
    // 6 dB down at 5 kHz. Only where it ends is checked here; the way there is the synth's Glide (a
    // recipe's high-cut's too), whose glide test_synth.cpp checks.
    EngineInputs from = inputs(3000, 1.0, 150);
    EngineInputs to = from;
    to.highcut = kUnity / 2;
    const std::vector<std::int16_t> moved = render_engine(b, 3, from, kRate, 0, kRate / 2, to);
    CHECK(level_at(std::vector<std::int16_t>(moved.begin() + kRate * 3 / 4, moved.end()), 5000.0) <
          level_at(std::vector<std::int16_t>(written.begin() + kRate * 3 / 4, written.end()),
                   5000.0) -
              6.0);
    // No `highcut` line: nothing cut, the same samples at any scale (a recipe without one).
    const EngineBuild plain = build_engine(spec_of(kPlain), kSpitfireIX);
    EngineInputs open = inputs(3000, 1.0, 150);
    const std::vector<std::int16_t> as_built = render_engine(plain, 3, open, kRate / 2);
    open.highcut = kUnity / 4;
    CHECK(render_engine(plain, 3, open, kRate / 2) == as_built);
}

TEST_CASE("Headroom: every shipped family peaks at -6 dBFS or under, full and through a chop; a "
          "twin's two engines together stay under full scale") {
    // The review of build plan B: the mixer only clips after summing every voice, and a twin's
    // engines add with no gain (the spec dropped pre.6's 1/sqrt 2), so each engine keeps 6 dB of
    // headroom at the model's output, and a twin's two peaks, even landing on the same sample, add
    // to under full scale there (the mixer's own-engine gain, up to 2, isn't in this: the spec's
    // Headroom gives the gain they stay under at). Four seeds each (the pops are random), as the
    // sheet renders them.
    for (const Family& f : kFamilies) {
        for (int voice = 0; voice < 4; ++voice) {
            for (const bool chop : {false, true}) {
                CAPTURE(f.id);
                CAPTURE(voice);
                CAPTURE(chop);
                const std::vector<std::int16_t> left = sheet_full(f, 0, voice, chop);
                const std::vector<std::int16_t> right = sheet_full(f, 1, voice, chop);
                const int l = peak(left, 0, left.size());
                const int r = peak(right, 0, right.size());
                CHECK(dbfs(l) <= -6.0);
                CHECK(dbfs(r) <= -6.0);
                CHECK(l + r < 32767);
            }
        }
    }
}

TEST_CASE("The guards, automatic (decided 32): at full power no louder than its family's pre.6 "
          "recipe, and no brighter above 2 kHz than the Merlin 66 was") {
    // Each family on its sheet row at full power, against its pre.6 recipe as the game played it
    // for the same plane at full throttle (the synth, one engine, its tune), both measured from 1 s
    // (past the recipe's 0.3 s attack). The brightness guard is pinned: step 2's Merlin 66, the
    // merlin-2stage family as built in build plan B, -27.2 dB above 2 kHz.
    constexpr double kBrightest = -27.2;
    for (const Family& f : kFamilies) {
        CAPTURE(f.id);
        const std::vector<std::int16_t> model = sheet_full(f, 0, 0, false);
        const EngineMeasures m = engine_measures(model, 0.0, 0); // the sheet's six seconds

        const EngineEntry* entry = engine_entry(f.plane, f.step);
        REQUIRE(entry != nullptr);
        const std::filesystem::path path = std::filesystem::path(WOF_ASSETS_DIR) / "sound" /
                                           (family_recipe(entry->sound.family) + ".txt");
        std::ifstream in(path, std::ios::binary);
        REQUIRE(in);
        std::ostringstream text;
        text << in.rdbuf();
        const RecipeParse recipe = parse_recipe(text.str());
        REQUIRE(recipe.ok());
        EngineSound one = entry->sound;
        one.engines = 1;
        ContinuousVoice voice;
        voice.start(recipe.recipe, 1, kUnity, kUnity, engine_tune(one, recipe.recipe, 0.0f),
                    kUnity);
        std::vector<std::int16_t> pre6(static_cast<std::size_t>(kSheetCount));
        voice.render(pre6.data(), kSheetCount);
        const double pre6_rms = dbfs(rms(pre6, kRate, pre6.size()));
        const double model_rms = dbfs(rms(model, kRate, model.size()));
        CHECK(model_rms <= pre6_rms);
        CHECK(m.above_2k_db <= kBrightest + 0.05);
    }
}

TEST_CASE("The whine and the fan fade out from 16 kHz to nothing at 20 kHz, and below idle with "
          "the rpm") {
    // Not firing (an engine spinning down), with no prop: the whine or the fan alone, a pure tone.
    const EngineRow bare{2700, 0, 0, 0};
    const auto tone = [&bare](const std::string& line, int rpm, double hz) {
        const EngineBuild b = build_engine(spec_of(std::string(kPlain) + line + "\n"), bare);
        EngineInputs in = inputs(rpm, 1.0);
        in.firing = false;
        const std::vector<std::int16_t> s = render_engine(b, 4, in, kRate, kRate / 10);
        return level_at(s, hz);
    };
    // The whine: 15 x 40 a crank turn, at 1,500 rpm 15 kHz (whole), 1,800 rpm 18 kHz (half: -6
    // dB), 1,900 rpm 19 kHz (a quarter: -12 dB). Its level doesn't change with the rpm above idle.
    const std::string whine = "supercharger 1 gears 15 vanes 40 level 0";
    const double whole = tone(whine, 1500, 15000.0);
    CHECK(tone(whine, 1800, 18000.0) - whole == doctest::Approx(-6.02).epsilon(0.05));
    CHECK(tone(whine, 1900, 19000.0) - whole == doctest::Approx(-12.04).epsilon(0.05));
    // Below idle (600) it falls with the rpm: at 300 half as loud as at idle, at 150 a quarter.
    const double idle = tone(whine, 600, 6000.0);
    CHECK(tone(whine, 300, 3000.0) - idle == doctest::Approx(-6.02).epsilon(0.05));
    CHECK(tone(whine, 150, 1500.0) - idle == doctest::Approx(-12.04).epsilon(0.05));
    // The fan: 40 x 10 a crank turn, its level with the rpm squared (rated 2,700) and the same
    // fade: at 2,400 rpm 16 kHz (whole, (24 / 27)^2: -2.05 dB), at 2,700 18 kHz (half: -6.02).
    const std::string fan = "fan 40 10 level 0";
    CHECK(tone(fan, 2700, 18000.0) - tone(fan, 2400, 16000.0) ==
          doctest::Approx(-6.02 + 2.05).epsilon(0.1));
    CHECK(tone(fan, 2850, 19000.0) - tone(fan, 2400, 16000.0) ==
          doctest::Approx(-12.04 + 20.0 * std::log10(2850.0 * 2850.0 / (2400.0 * 2400.0)))
              .epsilon(0.05));
    // ... and below idle with the rpm squared too: at 300 a quarter of 600's (-12 dB).
    CHECK(tone(fan, 300, 2000.0) - tone(fan, 600, 4000.0) == doctest::Approx(-12.04).epsilon(0.05));
}

TEST_CASE("Every shipped family, stopped, stays silent four minutes on; silent() says so") {
    for (const Family& f : kFamilies) {
        CAPTURE(f.id);
        const EngineBuild b = build_engine(shipped_spec(f.id), f.row);
        EngineModel m;
        m.start(b, engine_seed(f.id, 0, 0), inputs(f.row.rated_rpm, 1.0, 150));
        std::vector<std::int16_t> block(kRate / 10);
        m.render(block.data(), static_cast<int>(block.size()));
        CHECK_FALSE(m.silent());
        m.set(inputs(0, 1.0, 0));
        int highest = -32768;
        int lowest = 32767;
        for (int i = 0; i < 2400; ++i) {
            m.render(block.data(), static_cast<int>(block.size()));
            if (i == 10) {
                CHECK(m.silent()); // a second after the stop: at rest, nothing sounding
            }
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

TEST_CASE(
    "A stopped engine fires nothing as it spins down, and pops nothing; at rest it's silent") {
    // The review of build plan B, note 7: once an engine isn't running its cylinders stop firing,
    // though its revs (and its prop) take a while to run down.
    const std::string pops = std::string(kPlain) + "afterfire 1 rate 20 for 3\n";
    const EngineRow bare{3000, 0, 0, 0};
    const EngineBuild b = build_engine(spec_of(pops), bare);
    EngineInputs dead = inputs(3000, 0.0, 150);
    dead.firing = false;
    dead.overrun = kUnity; // a dive: it would pop all the time if it fired
    // Chopped and stopped at once at half a second: after the last pulses ring down, nothing.
    const std::vector<std::int16_t> s =
        render_engine(b, 3, inputs(3000, 1.0, 150), 3 * kRate, 0, kRate / 2, dead);
    CHECK(peak(s, 0, kRate / 2) > 1000);
    CHECK(peak(s, kRate, s.size()) <= 2);
    // Its prop still turns, heard while the revs run down.
    const std::vector<std::int16_t> prop =
        render_engine(build_engine(spec_of(pops), kSpitfireIX), 3, dead, kRate);
    const std::vector<std::int16_t> no_prop = render_engine(b, 3, dead, kRate);
    CHECK(level_at(prop, 95.4) > level_at(no_prop, 95.4) + 20.0);
    // silent(): running or turning is not; at rest, its last pulses gone, it is, and stays so.
    EngineModel m;
    m.start(b, 3, inputs(3000, 1.0));
    CHECK_FALSE(m.silent());
    std::vector<std::int16_t> block(kEngineBlock);
    m.render(block.data(), kEngineBlock);
    m.set(dead);
    for (int i = 0; i < 20; ++i) {
        m.render(block.data(), kEngineBlock);
    }
    CHECK_FALSE(m.silent()); // still turning
    dead.rpm = 0;
    m.set(dead);
    for (int i = 0; i < 20; ++i) {
        m.render(block.data(), kEngineBlock);
    }
    CHECK(m.silent());
    m.render(block.data(), kEngineBlock);
    CHECK(m.silent());
}

TEST_CASE("A shrouded plane's exhaust is duller and its bark softer; its prop the same") {
    // decided 44: the Mosquito's flame-damping shrouds, its row's, not its family's.
    const EngineSpec merlin = shipped_spec("merlin");
    EngineRow mosquito{3000, 3, 4200, 3658, false};
    const EngineBuild open = build_engine(merlin, mosquito);
    mosquito.shroud = true;
    const EngineBuild shrouded = build_engine(merlin, mosquito);
    CHECK(shrouded.shrouded);
    CHECK_FALSE(open.shrouded);
    const std::vector<std::int16_t> o = render_engine(open, 5, inputs(3000, 1.0, 150), 2 * kRate);
    const std::vector<std::int16_t> s =
        render_engine(shrouded, 5, inputs(3000, 1.0, 150), 2 * kRate);
    const EngineMeasures om = engine_measures(o, 300.0, 12);
    const EngineMeasures sm = engine_measures(s, 300.0, 12);
    CHECK(sm.rms_db < om.rms_db - 1.0);
    CHECK(sm.above_2k_db < om.above_2k_db - 6.0);
    CHECK(sm.centre_hz < om.centre_hz);
    // The prop's blade-pass (3,000 / 60 x 0.42 x 3 = 63 Hz) as loud either way.
    CHECK(std::abs(level_at(s, 63.0) - level_at(o, 63.0)) < 1.5);
    // The spec's shroud line sets how it sounds; an open plane never hears it.
    const EngineSpec darker = spec_of(std::string(kPlain) + "shroud muffle 400 level -10\n");
    EngineRow row{3000, 0, 0, 0, true};
    const std::vector<std::int16_t> dark =
        render_engine(build_engine(darker, row), 5, inputs(3000, 1.0), kRate);
    const std::vector<std::int16_t> plain =
        render_engine(build_engine(spec_of(kPlain), row), 5, inputs(3000, 1.0), kRate);
    CHECK(rms(dark, 0, dark.size()) < rms(plain, 0, plain.size()) / 2.0);
    row.shroud = false;
    CHECK(render_engine(build_engine(darker, row), 5, inputs(3000, 1.0), kRate / 2) ==
          render_engine(build_engine(spec_of(kPlain), row), 5, inputs(3000, 1.0), kRate / 2));
}

TEST_CASE("A build set to another row plays as if built for it") {
    const EngineSpec spec = spec_of(kEvery);
    EngineBuild moved = build_engine(spec, EngineRow{2400, 2, 10000, 2500, false});
    const EngineRow row{3000, 4, 4770, 3277, true};
    set_row(moved, row);
    CHECK(render_engine(moved, 2, inputs(3000, 1.0, 150), kRate / 2) ==
          render_engine(build_engine(spec, row), 2, inputs(3000, 1.0, 150), kRate / 2));
    // Started on a row (the game's way: one build a family, each plane's row as it starts), the
    // same, rendered in uneven pieces as the mixer asks.
    const EngineBuild family = build_engine(spec, EngineRow{});
    EngineModel m;
    m.start(family, row, 2, inputs(3000, 1.0, 150));
    std::vector<std::int16_t> pieces(static_cast<std::size_t>(kRate / 2));
    for (std::size_t at = 0, n = 1; at < pieces.size(); at += n, n = n * 7 % 515 + 1) {
        n = std::min(n, pieces.size() - at);
        m.render(pieces.data() + at, static_cast<int>(n));
    }
    CHECK(pieces == render_engine(build_engine(spec, row), 2, inputs(3000, 1.0, 150), kRate / 2));
}

TEST_CASE(
    "An h's event is two cylinders at once: half a pulse each, the two never quite together") {
    // The same twelve firings, the sides in turn, as an h 24's and a V12's: with nothing random the
    // same sound.
    const std::string rest = "rpm idle 600\npulse rise 0.4 decay 0.9 dip 0.6\nstub 0.17 q 1.5\n";
    const std::string h = "name H\nlayout h 24\norder T1/B1 T7/B7 T2/B2 T8/B8 T3/B3 T9/B9 T4/B4 "
                          "T10/B10 T5/B5 T11/B11 T6/B6 T12/B12\n"
                          "outlets pairs 6 side spacing 0.15 from 0.6 height 0\n" +
                          rest;
    const std::string v = "name V\nlayout vee 12 60\norder 1A 1B 2A 2B 3A 3B 4A 4B 5A 5B 6A 6B\n"
                          "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n" +
                          rest;
    const EngineRow bare{3700, 0, 0, 0};
    const EngineBuild two = build_engine(spec_of(h), bare);
    CHECK(two.two_at_once);
    CHECK(two.events == 12);
    CHECK(two.groups == 2);
    for (int e = 0; e < two.events; ++e) {
        CHECK(static_cast<int>(two.event_group[static_cast<std::size_t>(e)]) == e % 2);
    }
    CHECK_FALSE(build_engine(spec_of(v), bare).two_at_once);
    const std::vector<std::int16_t> a = render_engine(two, 4, inputs(3700, 1.0), kRate);
    const std::vector<std::int16_t> b =
        render_engine(build_engine(spec_of(v), bare), 4, inputs(3700, 1.0), kRate);
    int apart = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        apart = std::max(apart, std::abs(a[i] - b[i]));
    }
    CHECK(peak(b, 0, b.size()) > 1000);
    CHECK(apart <= 4); // (the halves' rounding)
    // Its two cylinders' timing their own: apart, their pulses pile up less.
    const std::vector<std::int16_t> loose = render_engine(
        build_engine(spec_of(h + "jitter 0 timing 0.3\n"), bare), 4, inputs(3700, 1.0), kRate);
    CHECK(rms(loose, 0, loose.size()) < 0.95 * rms(a, 0, a.size()));
    // At the parser's limits none of its 24 is dropped.
    std::string most = h + "jitter 1 timing 0.4 wander 0.1 5\nafterfire 1 rate 20 for 5\n"
                           "pipe left 1\n";
    most.replace(most.find("pulse rise 0.4 decay 0.9 dip 0.6"), 32, "pulse rise 2 decay 5.5 dip 1");
    EngineModel m;
    m.start(build_engine(spec_of(most), EngineRow{4000, 4, 2740, 4267}), 13,
            inputs(4000, 1.0, 150));
    std::vector<std::int16_t> s(static_cast<std::size_t>(4 * kRate));
    m.render(s.data(), 4 * kRate);
    EngineInputs dive = inputs(4000, 0.0, 200);
    dive.overrun = kUnity;
    m.set(dive);
    m.render(s.data(), 4 * kRate);
    CHECK(m.dropped() == 0);
}

TEST_CASE("Each inline engine is told apart from every other family, the Allison from the Merlin "
          "above all; none has a steady buzz") {
    // design/sound_engine_model.md, The inline engines as built: at full throttle, by the third
    // octaves from 63 Hz to 5 kHz (none counted under -40 dB): the approved V12s are 3.2 dB apart.
    constexpr std::array<const char*, 7> kInline{"allison", "allison-turbo", "jumo", "jumo-213",
                                                 "kestrel", "bmw6",          "sabre"};
    std::vector<EngineMeasures> all;
    for (const Family& f : kFamilies) {
        const double firing = f.row.rated_rpm * shipped_spec(f.id).events / 120.0;
        all.push_back(engine_measures(sheet_full(f, 0, 0, false), firing, 12));
    }
    const auto of = [&all](std::string_view id) -> const EngineMeasures& {
        std::size_t at = 0;
        while (id != kFamilies[at].id) {
            ++at;
        }
        return all[at];
    };
    for (const char* id : kInline) {
        CAPTURE(id);
        const EngineMeasures& mine = of(id);
        for (std::size_t k = 0; k < all.size(); ++k) {
            if (std::string_view(id) == kFamilies[k].id) {
                continue;
            }
            CAPTURE(kFamilies[k].id);
            double sum = 0.0;
            int bands = 0;
            for (int b = 0; b < kThirdOctaves; ++b) {
                if (third_octave_hz(b) > 60.0 && third_octave_hz(b) < 5'200.0) {
                    const auto i = static_cast<std::size_t>(b);
                    const double d =
                        std::max(mine.bands_db[i], -40.0) - std::max(all[k].bands_db[i], -40.0);
                    sum += d * d;
                    ++bands;
                }
            }
            CHECK(std::sqrt(sum / bands) > 3.1);
        }
        // No steadier a note than the firing beat of the approved ones (17 dB), but for the BMW
        // VI, whose every beat is meant to be heard; and no spikier.
        CHECK(mine.pulse_db < (std::string_view(id) == "bmw6" ? 20.0 : 18.0));
        CHECK(mine.kurtosis < 4.0);
    }
    // The Allison and the Merlin, both a V12 at 3,000 rpm: the Allison's tones are higher, its
    // firing beat over its half-turn lope (the comb's 12th line and its 4th), the Merlin's under.
    const EngineMeasures& allison = of("allison");
    const EngineMeasures& merlin = of("merlin");
    CHECK(allison.centre_hz > merlin.centre_hz + 60.0);
    CHECK(allison.comb[11] > allison.comb[3] + 4.0);
    CHECK(merlin.comb[11] < merlin.comb[3] - 4.0);
}

TEST_CASE("Every shipped family crackles after a chop and in a dive with the throttle back, and "
          "misses when it's hurt") {
    // Decided 5, 47 and 51, and #410's misfires, over each family as it ships.
    for (const Family& f : kFamilies) {
        CAPTURE(f.id);
        const EngineBuild b = build_engine(shipped_spec(f.id), f.row);
        const int falling = f.idle + (f.row.rated_rpm - f.idle) * 4 / 10; // (its revs on the way)
        const EngineInputs open = inputs(f.row.rated_rpm, 1.0, 100);
        const EngineInputs shut = inputs(falling, 0.0, 100);
        const EngineInputs calm = inputs(f.idle, 0.0, 220);
        EngineInputs dive = calm;
        dive.overrun = kUnity;
        const std::uint32_t seed = engine_seed(f.id, 0, 0);
        const std::vector<std::int16_t> steady = render_engine(b, seed, shut, 2 * kRate, kRate / 2);
        const std::vector<std::int16_t> chop =
            render_engine(b, seed, open, 3 * kRate, 0, kRate, shut);
        // From a quarter of a second after it, the last full pulses gone.
        CHECK(dbfs(peak(chop, kRate * 5 / 4, chop.size())) >
              dbfs(peak(steady, 0, steady.size())) + 8.0);
        const std::vector<std::int16_t> level = render_engine(b, seed, calm, 2 * kRate, kRate / 2);
        const std::vector<std::int16_t> diving = render_engine(b, seed, dive, 4 * kRate);
        CHECK(dbfs(peak(diving, 0, diving.size())) > dbfs(peak(level, 0, level.size())) + 12.0);
        // Rough: whole firings go missing, so its loudness from one 20 ms to the next jumps about.
        EngineInputs hurt = open;
        hurt.faults.miss = kUnity / 4;
        hurt.faults.cough = kUnity;
        const auto spread = [&](const EngineInputs& in) {
            const std::vector<std::int16_t> s = render_engine(b, seed, in, 5 * kRate, kRate / 4);
            constexpr std::size_t kSome = kRate / 50;
            double sum = 0.0;
            double squares = 0.0;
            const auto n = static_cast<double>(s.size() / kSome);
            for (std::size_t at = 0; at + kSome <= s.size(); at += kSome) {
                const double l = dbfs(rms(s, at, at + kSome));
                sum += l / n;
                squares += l * l / n;
            }
            return std::sqrt(squares - sum * sum);
        };
        CHECK(spread(open) < 1.6);
        CHECK(spread(hurt) > 3.0);
    }
}

TEST_CASE(
    "Throttled back, every inline engine falls as the Merlin does: 7 dB at half, 26 at idle") {
    for (const Family& f : kFamilies) {
        const std::string_view id = f.id;
        if (id != "merlin" && id != "allison" && id != "allison-turbo" && id != "jumo" &&
            id != "jumo-213" && id != "kestrel" && id != "bmw6" && id != "sabre") {
            continue;
        }
        CAPTURE(f.id);
        const EngineBuild b = build_engine(shipped_spec(f.id), f.row);
        const auto loud = [&](int rpm, double load, int airspeed) {
            return loudness_lufs(render_engine(b, engine_seed(f.id, 0, 0),
                                               inputs(rpm, load, airspeed), kSheetCount,
                                               kSheetSettle));
        };
        const double full = loud(f.row.rated_rpm, 1.0, 150);
        const double half = loud(f.idle + (f.row.rated_rpm - f.idle) / 2, 0.5, 120);
        CHECK(std::abs(half - full + 7.0) < 1.6);
        CHECK(std::abs(loud(f.idle, 0.0, 0) - full + 26.0) < 1.6);
    }
}

TEST_CASE("The families' rows here are the game's table's, as the sheet plays them") {
    for (const Family& f : kFamilies) {
        CAPTURE(f.id);
        const EngineEntry* e = engine_entry(f.plane, f.step);
        REQUIRE(e != nullptr);
        CHECK(engine_row(e->sound) == f.row);
        CHECK(std::string(family_id(e->sound.family)) == f.id);
        CHECK(shipped_spec(f.id).idle_rpm == f.idle);
    }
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
    // - the review of build plan B (headroom): the whole engine 1 dB down (kEngineGain 15,500 to
    //   13,815) and the afterfire's pops half the size (kPopGain 3 to 1.5), every hash.
    // - decided 52: each shipped spec gained `highcut 20000`, so its engine now plays through the
    //   high-cut's two low-passes at 20 kHz (the key's default): the eighteen family hashes moved
    //   in their last bits (the cut near 20 kHz and the two filters' rounding, under -90 dBFS).
    //   The sheet's peaks and RMS are as they were to 0.1 dB. The test spec's (its own `highcut
    //   6000`) didn't move.
    // - Japan's families (2026-12-22): five new specs, their fifteen hashes added; no other moved.
    // - the inline engines (2026-12-23, build plan E): seven new specs, their twenty-one hashes
    //   added (the Sabre's an h, whose events are two cylinders); no other moved.
    // The test spec with every line, through a chop at half a second.
    {
        const EngineBuild b = build_engine(spec_of(kEvery), kSpitfireIX);
        const std::vector<std::int16_t> s =
            render_engine(b, engine_seed("every", 0, 0), inputs(3000, 1.0, 150), kRate, 0,
                          kRate / 2, inputs(3000, 0.0, 150));
        CHECK(hash_samples(s) == 9886775480637806613ull);
    }
    // The shipped families at idle, half throttle and full (the sheet's conditions), a second each.
    const std::uint64_t hashes[][3] = {
        {8422765125893182382ull, 8301176635588382109ull, 16062222870649249249ull},   // merlin
        {18371262136550998329ull, 4313190573225137335ull, 15986779436085476267ull},  // 2stage
        {16805139228734787379ull, 9953142637113429553ull, 1902923564899473085ull},   // db60x
        {5329665171598986678ull, 13821176322641921073ull, 1559854360893834137ull},   // bmw801
        {9003078821394796781ull, 9407238188681815845ull, 13091165963175272618ull},   // double-wasp
        {2770697808253965929ull, 7951974641320833602ull, 2510504114394016211ull},    // its turbo
        {12283144519466119859ull, 14437224487837367688ull, 15544510165744274169ull}, // kotobuki
        {893361367010746011ull, 6553598653832238503ull, 14495114348875670880ull},    // sakae
        {13059785707622051623ull, 7368491289501733545ull, 10716280072591148095ull},  // sakae-stacks
        {12095654548490870185ull, 15173112392664117411ull, 12027009416718803312ull}, // ha109
        {7956132624939618121ull, 1670257762551308549ull, 252534022130148364ull},     // homare
        {6686499336094228069ull, 5860337806412817369ull, 9349989637475688483ull},    // allison
        {17719321004610658923ull, 13639645700270833973ull, 8266768792653505294ull}, // allison-turbo
        {11342649379538308938ull, 5195326811097562458ull, 17565289583734390614ull}, // jumo
        {5535091121967464344ull, 6543308876479604059ull, 8265238094491550083ull},   // jumo-213
        {6821793086509594429ull, 15699049848276760937ull, 13755314600628892510ull}, // kestrel
        {6272427995561778641ull, 2351309238928869846ull, 5677977256282520404ull},   // bmw6
        {860676565028417739ull, 7336171978439406226ull, 2599488899807521870ull},    // sabre
    };
    REQUIRE(std::size(hashes) == std::size(kFamilies));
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
