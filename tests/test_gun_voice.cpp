#include "core/gun_voice.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/gun_listen.hpp"
#include "core/gun_model.hpp"
#include "core/gun_spec.hpp"
#include "core/hash.hpp"
#include "core/planes.hpp"
#include "core/sound_space.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

constexpr int kRate = kSampleRate;

GunSoundSpec spec_of(std::string_view text) {
    const GunSpecParse p = parse_gun_spec(text);
    REQUIRE(p.ok());
    return p.spec;
}

std::optional<std::string> shipped_text(std::string_view id) {
    const std::filesystem::path path =
        std::filesystem::path(WOF_ASSETS_DIR) / "sound" / "guns" / (std::string(id) + ".txt");
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

GunSoundSpec shipped_spec(std::string_view id) {
    const std::optional<std::string> text = shipped_text(id);
    REQUIRE(text.has_value());
    const GunSpecParse p = parse_gun_spec(*text, shipped_text);
    REQUIRE(p.ok());
    return p.spec;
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

// A table one sample long, `value` in every mix: each shot a single click where it lands.
GunTables click(std::int16_t value = 1000) {
    GunTables t;
    t.rpm = 1200;
    t.pre = 0;
    t.length = 1;
    t.variants = 1;
    t.jitter = 0;
    t.samples.assign(kGunMixes, value);
    return t;
}

// The voice dry: no body, no drive, its ceiling full scale and its look-ahead a sample, so a click
// comes out as it went in, a sample late.
GunSoundParams dry() {
    GunSoundParams p;
    p.body = false;
    p.drive_cdb = 0;
    p.ceiling_cdb = 0;
    p.attack_us = 0;
    return p;
}

// Where each click lands, in order, less the limiter's latency.
std::vector<std::int64_t> clicks_in(const std::vector<std::int16_t>& s, int latency = 1) {
    std::vector<std::int64_t> at;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != 0) {
            at.push_back(static_cast<std::int64_t>(i) - latency);
        }
    }
    return at;
}

// A voice played as the game plays it: each tick, `rounds(tick)` given, then the tick's 800
// samples rendered `block` at a time.
template <typename Rounds>
std::vector<std::int16_t> play(GunVoice& v, int ticks, int block, Rounds rounds) {
    std::vector<std::int16_t> out(static_cast<std::size_t>(ticks) * kGunTickSamples);
    for (int t = 0; t < ticks; ++t) {
        v.fire(rounds(t));
        for (int at = 0; at < kGunTickSamples; at += block) {
            const int n = std::min(block, kGunTickSamples - at);
            v.render(out.data() + static_cast<std::ptrdiff_t>(t) * kGunTickSamples + at, n);
        }
    }
    return out;
}

// The game's rounds for a slot entry firing `rpm` (its guns' together) from tick `from` to before
// `to`: each tick's new ones (rounds_by_tick).
std::array<int, kMaxGunSlots> held_rounds(std::array<std::int32_t, kMaxGunSlots> rpm, int tick,
                                          int from = 0, int to = 1 << 30) {
    std::array<int, kMaxGunSlots> r{};
    if (tick < from || tick >= to) {
        return r;
    }
    for (std::size_t s = 0; s < r.size(); ++s) {
        r[s] = static_cast<int>(rounds_by_tick(rpm[s], tick - from) -
                                rounds_by_tick(rpm[s], tick - from - 1));
    }
    return r;
}

} // namespace

TEST_CASE("The gun voice is plain fixed-size data: it allocates nothing, so the audio thread can "
          "run it") {
    static_assert(std::is_trivially_copyable_v<GunVoice>);
    static_assert(std::is_trivially_copyable_v<GunLimiter>);
    static_assert(std::is_trivially_copyable_v<GunSlotPlay>);
    // design/sound_guns.md, Memory and load: 9,432 bytes on MSVC, the pool of 24 about 0.23 MB.
    static_assert(sizeof(GunVoice) < 12 * 1024);
}

TEST_CASE("The game's rounds by tick: the first at the press, then one each 60 / rpm s, more than "
          "one a tick past 3,600 a minute") {
    CHECK(rounds_by_tick(1200, -1) == 0);
    CHECK(rounds_by_tick(1200, 0) == 1);
    CHECK(rounds_by_tick(1200, 2) == 1);
    CHECK(rounds_by_tick(1200, 3) == 2);
    CHECK(rounds_by_tick(1200, 59) == 20);
    CHECK(rounds_by_tick(55, 0) == 1);
    CHECK(rounds_by_tick(55, 65) == 2); // 1.09 s in
    CHECK(rounds_by_tick(6000, 0) == 2);
    CHECK(rounds_by_tick(6000, 59) == 100);
    CHECK(rounds_by_tick(0, 10) == 0);
}

TEST_CASE("Exact shot counts: a voice fires every round it's given, and not one more") {
    const GunTables t = click();
    for (const auto& [rpm, guns, ticks] :
         {std::tuple{1150, 2, 90}, std::tuple{700, 1, 40}, std::tuple{55, 1, 1},
          std::tuple{6000, 1, 30}, std::tuple{1500, 6, 180}, std::tuple{160, 1, 200}}) {
        CAPTURE(rpm);
        CAPTURE(guns);
        CAPTURE(ticks);
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, rpm, guns}}};
        GunVoice v;
        v.start(one, 1, {9}, dry());
        const std::int64_t given = rounds_by_tick(rpm * guns, ticks - 1);
        const std::vector<std::int16_t> s = play(v, ticks + 180, 256, [&](int tick) {
            return held_rounds({rpm * guns}, tick, 0, ticks);
        });
        CHECK(v.stats().rounds == given);
        CHECK(v.stats().shots == given);
        CHECK(static_cast<std::int64_t>(clicks_in(s).size()) == given);
        CHECK(v.idle());
    }
    // A single 57 mm round is a single shot, at the press.
    const GunTables molins = build_gun_tables(shipped_spec("molins-57"), "molins-57", 55);
    const std::array<GunSlotPlay, kMaxGunSlots> one{{{&molins, GunMix::Close, 55, 1}}};
    GunVoice v;
    v.start(one, 1, {3}, dry());
    v.fire({1});
    std::vector<std::int16_t> s(static_cast<std::size_t>(kRate * 3));
    v.render(s.data(), kRate * 3);
    CHECK(v.stats().shots == 1);
    CHECK(v.first_shot(0, 0) == molins.pre);
    CHECK(v.idle());
}

TEST_CASE("Barrel 0 fires at exactly the game's rate from the press, fed as the game fires") {
    const GunTables t = click();
    // 1,200 a minute: a shot every 2,400 samples, the first at the press.
    {
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 1200, 1}}};
        GunVoice v;
        v.start(one, 1, {7}, dry());
        const std::vector<std::int64_t> at =
            clicks_in(play(v, 120, kGunBlock, [](int tick) { return held_rounds({1200}, tick); }));
        REQUIRE(at.size() >= 39);
        for (std::size_t k = 0; k < at.size(); ++k) {
            CHECK(at[k] == static_cast<std::int64_t>(k) * 2400);
        }
    }
    // A rate that isn't a whole number of samples (700 a minute: 4,114.29): each shot on the sample
    // its clock (Q16) gives, never drifting, or where its round comes if that's later (a sample, at
    // a time that falls on a tick: the clock rounds down, the game's tick up).
    {
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 700, 1}}};
        GunVoice v;
        v.start(one, 1, {7}, dry());
        const std::vector<std::int64_t> at =
            clicks_in(play(v, 354, kGunBlock, [](int tick) { return held_rounds({700}, tick); }));
        REQUIRE(at.size() >= 68);
        const std::int64_t period_q16 = (std::int64_t{60} * kRate << 16) / 700;
        int late = 0;
        for (std::size_t k = 0; k < at.size(); ++k) {
            int tick = 0;
            while (rounds_by_tick(700, tick) < static_cast<std::int64_t>(k) + 1) {
                ++tick;
            }
            const std::int64_t clock = (static_cast<std::int64_t>(k) * period_q16) >> 16;
            const std::int64_t round = std::int64_t{tick} * kGunTickSamples;
            CHECK(at[k] == std::max(clock, round));
            CHECK(std::abs(static_cast<double>(at[k]) -
                           static_cast<double>(k) * 60.0 * kRate / 700.0) <= 1.0);
            late += round > clock ? 1 : 0;
        }
        CHECK(late <= 10); // only where its time falls on a tick
    }
}

TEST_CASE("The burst's first barrel fires the instant its first round comes; every other up to "
          "start_ms late (decided 29 and 36)") {
    const GunTables t = click();
    const std::array<GunSlotPlay, kMaxGunSlots> slots{
        {{&t, GunMix::Close, 1200, 4}, {&t, GunMix::Close, 1200, 2}}};
    bool some_late = false;
    for (std::uint32_t seed = 1; seed < 20; ++seed) {
        CAPTURE(seed);
        GunVoice v;
        v.start(slots, 2, {seed, seed + 100}, dry());
        CHECK(v.first_shot(0, 0) == -1); // nothing before its rounds
        // Pressed 300 samples in.
        std::vector<std::int16_t> out(300 + 2000);
        v.render(out.data(), 300);
        v.fire({8, 4});
        v.render(out.data() + 300, 2000);
        CHECK(v.first_shot(0, 0) == 300);
        CHECK(out[301] != 0); // the press's shot, a sample late
        for (const auto& [s, guns] : {std::pair{0, 4}, std::pair{1, 2}}) {
            for (int g = s == 0 ? 1 : 0; g < guns; ++g) {
                const std::int64_t first = v.first_shot(s, g);
                CHECK(first >= 300);
                CHECK(first < 300 + 25 * 48);
                some_late = some_late || first > 300;
            }
        }
    }
    CHECK(some_late);
    // An open bolt's first shot: its lead plays from the round's coming, the shot after it.
    const GunSoundSpec open_spec =
        spec_of("gun 1\nname OPEN\ncalibre rifle\nenergy 3\naction open-bolt\nweight 10\n"
                "impulse 10\n");
    const GunTables open = build_gun_tables(open_spec, "open", 1150);
    REQUIRE(open.pre > 0);
    const std::array<GunSlotPlay, kMaxGunSlots> one{{{&open, GunMix::Outside, 1150, 1}}};
    GunVoice v;
    v.start(one, 1, {3}, dry());
    v.fire({1});
    std::vector<std::int16_t> out(static_cast<std::size_t>(open.length + 8));
    v.render(out.data(), open.length + 8);
    CHECK(v.first_shot(0, 0) == open.pre);
    // Outside, the report alone: silent until the shot, then sounding.
    CHECK(std::all_of(out.begin(), out.begin() + open.pre, [](std::int16_t x) { return x == 0; }));
    CHECK(out[static_cast<std::size_t>(open.pre) + 3] != 0);
}

TEST_CASE("A slot's other barrels are detuned evenly either side, summing to nothing; a lone other "
          "is the detune off") {
    const GunTables t = click();
    const std::int32_t d = GunSoundParams{}.detune;
    for (int guns = 1; guns <= kMaxGunsPerSlot; ++guns) {
        CAPTURE(guns);
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 1200, guns}}};
        GunVoice v;
        v.start(one, 1, {11}, {});
        CHECK(v.detune(0, 0) == 0);
        std::int64_t sum = 0;
        std::int32_t lo = 0;
        std::int32_t hi = 0;
        for (int g = 1; g < guns; ++g) {
            const std::int32_t x = v.detune(0, g);
            sum += x;
            lo = std::min(lo, x);
            hi = std::max(hi, x);
            CHECK(std::abs(x) <= d);
        }
        if (guns == 2) {
            CHECK(std::abs(v.detune(0, 1)) == d);
        } else if (guns > 2) {
            CHECK(sum == 0);
            CHECK(lo == -d);
            CHECK(hi == d);
        }
    }
    // The seed picks who is which: the same seed the same, others not always.
    const std::array<GunSlotPlay, kMaxGunSlots> five{{{&t, GunMix::Close, 1200, 5}}};
    GunVoice a;
    GunVoice b;
    a.start(five, 1, {11}, {});
    b.start(five, 1, {11}, {});
    bool differs = false;
    for (std::uint32_t seed = 1; seed < 20; ++seed) {
        GunVoice c;
        c.start(five, 1, {seed}, {});
        for (int g = 0; g < 5; ++g) {
            CHECK(a.detune(0, g) == b.detune(0, g));
            differs = differs || c.detune(0, g) != a.detune(0, g);
        }
    }
    CHECK(differs);
}

TEST_CASE(
    "Out of rounds, a barrel waits up to 2 ticks and 5 ms, then stops; rounds again start the "
    "burst afresh, its first barrel at once") {
    const GunTables t = click();
    const std::array<GunSlotPlay, kMaxGunSlots> two{{{&t, GunMix::Close, 1150, 2}}};
    GunVoice v;
    v.start(two, 1, {5}, dry());
    // Held 30 ticks, let go for 60, held again 30.
    const std::vector<std::int16_t> s = play(v, 150, 100, [](int tick) {
        return tick < 30 ? held_rounds({2300}, tick, 0, 30) : held_rounds({2300}, tick, 90, 120);
    });
    const std::int64_t burst = rounds_by_tick(2300, 29);
    CHECK(v.stats().shots == 2 * burst);
    const std::vector<std::int64_t> at = clicks_in(s);
    REQUIRE(static_cast<std::int64_t>(at.size()) == 2 * burst);
    // The first burst's shots all before the let go and its wait; none in the gap.
    CHECK(at[static_cast<std::size_t>(burst - 1)] < 30 * kGunTickSamples + kGunLateSamples);
    // The second burst's first shot at its first round, the tick it comes.
    CHECK(at[static_cast<std::size_t>(burst)] == 90 * kGunTickSamples);
    CHECK(v.idle());
}

TEST_CASE("Rounds past what the barrels fire on their clocks fire early, so none is left behind") {
    const GunTables t = click();
    const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 600, 1}}};
    GunVoice v;
    v.start(one, 1, {5}, dry());
    // Five rounds at once (a reconciliation's catch-up), then no more.
    v.fire({5});
    std::vector<std::int16_t> s(static_cast<std::size_t>(kRate));
    v.render(s.data(), kRate);
    CHECK(v.stats().shots == 5);
    // At 600 a minute five shots take 0.4 s on the clock; early, they're all out within 0.1 s.
    const std::vector<std::int64_t> at = clicks_in(s);
    REQUIRE(at.size() == 5);
    CHECK(at.front() == 0);
    CHECK(at.back() < kRate / 10);
    CHECK(v.idle());
}

TEST_CASE("However it's cut into blocks, the voice plays the same samples") {
    const GunSoundSpec open_spec =
        spec_of("gun 1\nname OPEN\ncalibre rifle\nenergy 3\naction open-bolt\nweight 10\n"
                "impulse 10\n");
    const GunSoundSpec delayed_spec =
        spec_of("gun 1\nname DELAYED\ncalibre cannon20\nenergy 50.3\naction delayed-blowback\n"
                "weight 50\nimpulse 149\n");
    const GunTables open = build_gun_tables(open_spec, "open", 1150);
    const GunTables delayed = build_gun_tables(delayed_spec, "delayed", 650);
    const std::array<GunSlotPlay, kMaxGunSlots> slots{{{&delayed, GunMix::Wing, 650, 1},
                                                       {&delayed, GunMix::Wing, 650, 1},
                                                       {&open, GunMix::Wing, 1150, 2},
                                                       {&open, GunMix::Wing, 1150, 2}}};
    const std::array<std::uint32_t, kMaxGunSlots> seeds{1, 2, 3, 4};
    // Held 20 ticks, let go 10, held 20 more, with the body and the limiter.
    const auto rounds = [](int tick) {
        const std::array<std::int32_t, kMaxGunSlots> rpm{650, 650, 2300, 2300};
        return tick < 20 ? held_rounds(rpm, tick, 0, 20) : held_rounds(rpm, tick, 30, 50);
    };
    const auto run = [&](int block, const std::array<std::uint32_t, kMaxGunSlots>& s) {
        GunVoice v;
        v.start(slots, 4, s, {});
        return play(v, 70, block, rounds);
    };
    const std::vector<std::int16_t> whole = run(kGunBlock, seeds);
    for (const int block : {1, 37, 100, 255, 800}) {
        CAPTURE(block);
        CHECK(run(block, seeds) == whole);
    }
    // And seeded: the same seeds the same, others not.
    CHECK(run(kGunBlock, {5, 6, 7, 8}) != whole);
}

TEST_CASE("Ceased, no shot starts and the rounds waiting go; the ones playing ring out, then it's "
          "done") {
    const GunSoundSpec delayed_spec =
        spec_of("gun 1\nname DELAYED\ncalibre cannon20\nenergy 50.3\naction delayed-blowback\n"
                "weight 50\nimpulse 149\n");
    const GunTables delayed = build_gun_tables(delayed_spec, "delayed", 650);
    const std::array<GunSlotPlay, kMaxGunSlots> one{{{&delayed, GunMix::Close, 650, 1}}};
    GunVoice v;
    v.start(one, 1, {4}, {});
    v.fire({20});
    std::vector<std::int16_t> s(static_cast<std::size_t>(kRate / 4));
    v.render(s.data(), kRate / 4);
    const std::int64_t shots = v.stats().shots;
    CHECK(shots >= 3);
    v.cease();
    CHECK(v.budget(0) == 0);
    v.fire({5}); // ignored once ceased
    CHECK(v.budget(0) == 0);
    int took = 0;
    while (!v.done() && took < kRate) {
        v.render(s.data(), kGunBlock);
        took += kGunBlock;
    }
    CHECK(v.done());
    CHECK(v.stats().shots == shots);
    // Its last shot's table, then the body's and the limiter's tail.
    CHECK(took <= delayed.length + kGunTailSamples + 2 * kGunBlock);
}

TEST_CASE("Past 24 shots sounding at once the oldest is dropped, and counted") {
    // A table a second long, 24 guns at 1,200 a minute: some 480 shots a second sounding.
    GunTables t = click();
    t.length = kRate;
    t.samples.assign(static_cast<std::size_t>(kGunMixes) * static_cast<std::size_t>(kRate), 10);
    const std::array<GunSlotPlay, kMaxGunSlots> busy{
        {{&t, GunMix::Close, 1200, 12}, {&t, GunMix::Close, 1200, 12}}};
    GunVoice v;
    v.start(busy, 2, {1, 2}, dry());
    std::array<std::int16_t, kGunBlock> block{};
    for (int k = 0; k < kRate / kGunBlock; ++k) {
        if (k % 3 == 0) {
            v.fire({100, 100});
        }
        v.render(block.data(), kGunBlock);
        CHECK(v.playing() <= kMaxGunPlayheads);
    }
    CHECK(v.stats().dropped > 0);
    CHECK(v.stats().shots > kMaxGunPlayheads);
    // Never more than 24 tables' worth.
    CHECK(std::all_of(block.begin(), block.end(), [](std::int16_t x) { return x <= 240; }));
}

TEST_CASE("The limiter (decided 35): never over its ceiling, a quiet sound through untouched and a "
          "look-ahead late, and back to unity over its release") {
    GunSoundParams p;
    p.drive_cdb = 0;
    p.ceiling_cdb = -300;
    p.attack_us = 1000;
    p.release_ms = 40;
    GunLimiter lim;
    lim.set(p);
    CHECK(lim.look() == 48);
    const std::int64_t ceiling = (std::int64_t{32767} * gain_of_cdb(-300)) >> 16;
    // A quiet tone: through as it went in, 48 samples late.
    std::vector<std::int32_t> in;
    for (int i = 0; i < 2000; ++i) {
        in.push_back(static_cast<std::int32_t>(8000.0 * std::sin(i * 0.05)));
    }
    std::vector<std::int16_t> out;
    for (const std::int32_t x : in) {
        out.push_back(lim.next(x));
    }
    for (std::size_t i = 48; i < out.size(); ++i) {
        CHECK(out[i] == in[i - 48]);
    }
    CHECK(lim.limited() == 0);
    // Shots far over full scale, driven 24 dB more: never over the ceiling.
    p.drive_cdb = 2400;
    lim.set(p);
    std::int64_t top = 0;
    std::uint32_t r = 1;
    for (int i = 0; i < kRate; ++i) {
        r = r * 1664525u + 1013904223u;
        const bool shot = i % 2400 < 300;
        const auto x =
            static_cast<std::int32_t>(shot ? (static_cast<std::int32_t>(r >> 16) - 32768) * 4 : 0);
        top = std::max<std::int64_t>(top, std::abs(lim.next(x)));
    }
    CHECK(top <= ceiling);
    CHECK(top > ceiling * 9 / 10);
    CHECK(lim.lowest_q24() < (1 << 24) / 10);
    // Let go, the gain comes back: within 1% of unity after five releases' quiet.
    for (int i = 0; i < 5 * 40 * 48; ++i) {
        (void)lim.next(0);
    }
    CHECK(lim.gain_q24() > (1 << 24) * 99 / 100);
}

TEST_CASE("The limiter at its longest look-ahead: a peak falling away for longer than the window, "
          "each sample needing less than the last, stays under the ceiling") {
    GunSoundParams p;
    p.drive_cdb = 0;
    p.ceiling_cdb = -1200;
    p.attack_us = 1'000'000; // held to the longest
    p.release_ms = 1;        // the gain back up as fast as the needs let it
    GunLimiter lim;
    lim.set(p);
    REQUIRE(lim.look() == kMaxGunLook);
    const std::int64_t ceiling = (std::int64_t{32767} * gain_of_cdb(-1200)) >> 16;
    // Many windows' worth, over the ceiling throughout, so each need is above the last and none
    // leaves the running minimum before it's out of the window.
    std::int64_t x = 40'000'000;
    std::int64_t top = 0;
    for (int i = 0; i < 16 * kMaxGunLook; ++i) {
        top = std::max<std::int64_t>(top, std::abs(lim.next(static_cast<std::int32_t>(x))));
        x -= x / 700 + 1;
        REQUIRE(x > ceiling);
    }
    // And the quiet after.
    for (int i = 0; i < 2 * kMaxGunLook; ++i) {
        top = std::max<std::int64_t>(top, std::abs(lim.next(0)));
    }
    CHECK(top <= ceiling);
    CHECK(top > ceiling * 9 / 10);
}

TEST_CASE("The voice's limiter holds eight Brownings and four Hispanos under its ceiling") {
    const GunSoundParams p; // the default: driven 9 dB into -3 dBFS
    const std::int64_t ceiling = (std::int64_t{32767} * gain_of_cdb(p.ceiling_cdb)) >> 16;
    const GunTables browning = build_gun_tables(shipped_spec("browning-303"), "browning-303", 1150);
    const GunTables hispano = build_gun_tables(shipped_spec("hispano-ii"), "hispano-ii", 650);
    for (const GunTables* t : {&browning, &hispano}) {
        const bool b = t == &browning;
        const GunSlotPlay slot{t, GunMix::Close, b ? 1150 : 650, b ? 2 : 1};
        const std::array<GunSlotPlay, kMaxGunSlots> four{{slot, slot, slot, slot}};
        GunVoiceStats st;
        const std::vector<std::int16_t> s =
            render_gun_voice(four, 4, b ? "eight" : "four", kRate * 2, kRate * 3, false, p, &st);
        const auto top = std::abs(static_cast<int>(
            *std::max_element(s.begin(), s.end(), [](std::int16_t x, std::int16_t y) {
                return std::abs(x) < std::abs(y);
            })));
        CHECK(top <= ceiling);
        CHECK(st.limited > 0);
        CHECK(st.shots == st.rounds);
    }
}

TEST_CASE("The voice gives the same samples on every compiler (golden hashes)") {
    // Pinned on MSVC and checked with clang (design/sound_guns.md, Build plan B): one second of the
    // Hurricane I's eight Brownings (the shipped spec) as the voice plays them, fed as the game
    // fires, with its body and limiter at their defaults: close (ARCADE) and in the wing
    // (SIMULATION), crack-led and thump-led tables. A deliberate change to the voice updates them
    // in the same change and says why.
    const std::uint64_t close[kGunLeads] = {15428620458844792336ull, 4925858945905633309ull};
    const std::uint64_t wing[kGunLeads] = {17784155378483101507ull, 14836021162226008876ull};
    const GunFit fit = gun_fit_of(plane_type(PlaneId::Hurricane1));
    REQUIRE(fit.count == 4);
    const GunSoundSpec spec = shipped_spec("browning-303");
    const SoundParams sp;
    for (int l = 0; l < kGunLeads; ++l) {
        const auto lead = static_cast<GunLead>(l);
        CAPTURE(lead_word(lead));
        GunSoundParams p = gun_params_of(sp, lead);
        const GunTables t = build_gun_tables(spec, "browning-303", 1150, p);
        for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
            std::array<GunSlotPlay, kMaxGunSlots> slots = own_slots(fit, mode, sp);
            for (int s = 0; s < fit.count; ++s) {
                slots[static_cast<std::size_t>(s)].tables = &t;
            }
            const std::uint64_t h = hash_samples(
                render_gun_voice(slots, fit.count, "hurricane1-0", kRate, kRate, true, p));
            CHECK(h == (mode == HearMode::Arcade ? close[l] : wing[l]));
        }
    }
}
