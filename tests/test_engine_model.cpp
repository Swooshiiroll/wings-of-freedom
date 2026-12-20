#include "core/engine_model.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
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

// Every built line, a whine and a high-cut too, for the golden hash.
constexpr const char* kEvery = "name EVERY\n"
                               "layout vee 12 60\n"
                               "order 1A 6B 4A 3B 2A 5B 6A 1B 3A 4B 5A 2B\n"
                               "angles 0 55 120 185 240 300 360 415 480 545 600 660\n"
                               "rpm idle 600\n"
                               "supercharger 2 gears 5.79 7.06 vanes 16 15 level -20\n"
                               "outlets stubs 6 side spacing 0.15 from 0.6 height 0.3\n"
                               "pulse rise 0.3 decay 1.2 dip 0.4\n"
                               "stub 0.12 q 2 level -6\n"
                               "formant 220 2 -4\n"
                               "formant 900 1.5 -10\n"
                               "direct -12\n"
                               "flow 0.4\n"
                               "jitter 0.25 timing 0.1 wander 0.03 1.0\n"
                               "trim 0 -1 1 0 -2 1 0 1 -1 0 2 -1\n"
                               "afterfire 0.6 rate 10 for 1\n"
                               "highcut 6000\n";

constexpr EngineRow kSpitfireI{3000, 3, 4770, 3280};
constexpr EngineRow kSpitfireIX{3000, 4, 4770, 3280};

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
    CHECK(engine_seed("merlin-66", 0, 0) == engine_seed("merlin-66", 0, 0));
    CHECK(engine_seed("merlin-66", 0, 0) != engine_seed("merlin-66", 1, 0));
    CHECK(engine_seed("merlin-66", 0, 0) != engine_seed("merlin-66", 0, 1));
    CHECK(engine_seed("merlin-66", 0, 0) != engine_seed("merlin-iii", 0, 0));
}

TEST_CASE("The model is plain fixed-size data: it allocates nothing, so the audio thread can run "
          "it") {
    static_assert(std::is_trivially_copyable_v<EngineBuild>);
    static_assert(std::is_trivially_copyable_v<EngineModel>);
    CHECK(sizeof(EngineModel) < 16 * 1024);
}

TEST_CASE("A spec and seed give the same samples every time; another seed, others") {
    const EngineBuild b = build_engine(spec_of(kEvery), kSpitfireIX);
    const std::vector<std::int16_t> one = render_engine(b, 7, inputs(2650, 0.5, 120), kRate / 2);
    const std::vector<std::int16_t> two = render_engine(b, 7, inputs(2650, 0.5, 120), kRate / 2);
    const std::vector<std::int16_t> other = render_engine(b, 8, inputs(2650, 0.5, 120), kRate / 2);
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
    // The test spec with every line, through a chop at half a second.
    {
        const EngineBuild b = build_engine(spec_of(kEvery), kSpitfireIX);
        const std::vector<std::int16_t> s =
            render_engine(b, engine_seed("every", 0, 0), inputs(3000, 1.0, 150), kRate, 0,
                          kRate / 2, inputs(3000, 0.0, 150));
        CHECK(hash_samples(s) == 8583132836641753524ull);
    }
    // The shipped Merlins at idle, cruise and full, a second each.
    const Golden iii[] = {{"idle", inputs(600, 0.0, 0), 4988501823663745662ull},
                          {"cruise", inputs(2650, 0.5, 120), 1112727826092498277ull},
                          {"full", inputs(3000, 1.0, 150), 6584505072730823412ull}};
    const Golden m66[] = {{"idle", inputs(600, 0.0, 0), 13567266069326858326ull},
                          {"cruise", inputs(2650, 0.5, 120), 3083879518422924315ull},
                          {"full", inputs(3000, 1.0, 150), 6632625427627471452ull}};
    const EngineBuild b3 = build_engine(shipped_spec("merlin-iii"), kSpitfireI);
    for (const Golden& g : iii) {
        CAPTURE(g.what);
        CHECK(hash_samples(render_engine(b3, engine_seed("merlin-iii", 0, 0), g.in, kRate)) ==
              g.hash);
    }
    const EngineBuild b66 = build_engine(shipped_spec("merlin-66"), kSpitfireIX);
    for (const Golden& g : m66) {
        CAPTURE(g.what);
        CHECK(hash_samples(render_engine(b66, engine_seed("merlin-66", 0, 0), g.in, kRate)) ==
              g.hash);
    }
}
