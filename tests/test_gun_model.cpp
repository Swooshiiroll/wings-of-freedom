#include "core/gun_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/engine_model.hpp"
#include "core/gun_spec.hpp"
#include "core/hash.hpp"
#include "core/sound_sheet.hpp"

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

double peak_db(const std::vector<std::int16_t>& s) {
    int top = 0;
    for (const std::int16_t v : s) {
        top = std::max(top, std::abs(static_cast<int>(v)));
    }
    return top > 0 ? 20.0 * std::log10(top / 32768.0) : -120.0;
}

// The sum of the squares, dB.
double energy_db(const std::vector<std::int16_t>& s) {
    double e = 0.0;
    for (const std::int16_t v : s) {
        e += static_cast<double>(v) * v;
    }
    return e > 0.0 ? 10.0 * std::log10(e) : -120.0;
}

// One table's samples.
std::vector<std::int16_t> table_of(const GunTables& t, GunMix mix, int variant) {
    const std::int16_t* p = t.table(mix, variant);
    return {p, p + t.length};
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

// Where each click lands, in order.
std::vector<int> clicks_in(const std::vector<std::int16_t>& s) {
    std::vector<int> at;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != 0) {
            at.push_back(static_cast<int>(i));
        }
    }
    return at;
}

std::vector<std::int16_t> play(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int count,
                               const std::array<std::uint32_t, kMaxGunSlots>& seeds, int samples,
                               int block, const GunSoundParams& p = {}) {
    GunPlayer player;
    player.start(slots, count, seeds, p);
    std::vector<std::int16_t> out(static_cast<std::size_t>(samples));
    for (int at = 0; at < samples; at += block) {
        player.render(out.data() + at, std::min(block, samples - at));
    }
    return out;
}

// The report centre as the sheet measures it: each variant's outside table on its own, averaged.
double report_centre(const GunTables& t) {
    double sum = 0.0;
    for (int v = 0; v < t.variants; ++v) {
        sum += shot_centre_hz(table_of(t, GunMix::Outside, v), static_cast<std::size_t>(t.pre));
    }
    return sum / t.variants;
}

// A test gun for each action (test figures, not real guns'), every optional line among them.
constexpr const char* kActionSpecs[kGunActions] = {
    "gun 1\nname CLOSED\ncalibre heavy\nenergy 16.8\naction closed-bolt\nweight 29\nimpulse 50\n",
    "gun 1\nname OPEN\ncalibre rifle\nenergy 3\naction open-bolt\nweight 10\nimpulse 10\n",
    "gun 1\nname BLOWBACK\ncalibre cannon30\nenergy 42\naction blowback\nweight 58\n"
    "impulse 217\n",
    "gun 1\nname GAS\ncalibre rifle\nenergy 3.2\naction gas\nweight 6.5\nimpulse 10.9\n"
    "event -0.1 3500 -3 1.5\nevent 0.3 1800 -6 2.5\nevent 0.6 6000 -9 0.8\n",
    "gun 1\nname DELAYED\ncalibre cannon20\nenergy 50.3\naction delayed-blowback\nweight 50\n"
    "impulse 149\n",
    "gun 1\nname RECOIL\ncalibre cannon37\nenergy 113\naction recoil\nweight 97\nimpulse 482\n",
    "gun 1\nname LOADER\ncalibre cannon57\nenergy 842\naction loader\nweight 500\n"
    "impulse 2770\n",
    "gun 1\nname ROTARY\ncalibre cannon20\nenergy 53\naction rotary\nweight 112\nimpulse 134\n"
    "report 700\nblast 1.5\nring 1800 20\nvariants 2\njitter 0\nspin 0.4\n",
};

GunSoundParams led(GunLead lead) {
    GunSoundParams p;
    p.lead = lead;
    return p;
}

// The sheet's fit, its tables built from the shipped specs (held in `store`).
std::array<GunSlotPlay, kMaxGunSlots> fit_slots(const GunSheetFit& f,
                                                std::map<std::string, GunTables>& store,
                                                bool sim = false, GunLead lead = GunLead::Crack) {
    std::array<const GunTables*, kMaxGunSlots> tabs{};
    for (int s = 0; s < f.slots; ++s) {
        const GunSheetSlot& slot = f.slot[static_cast<std::size_t>(s)];
        const std::string key =
            std::string(slot.gun) + "@" + std::to_string(slot.rpm) + "-" + lead_word(lead);
        auto it = store.find(key);
        if (it == store.end()) {
            it = store
                     .emplace(key, build_gun_tables(shipped_spec(slot.gun), slot.gun, slot.rpm,
                                                    led(lead)))
                     .first;
        }
        tabs[static_cast<std::size_t>(s)] = &it->second;
    }
    return sheet_slots(f, tabs, sim);
}

} // namespace

TEST_CASE(
    "The figures: s, the report's centre, the ring and the knock, from the energy, weight and "
    "impulse") {
    const GunSoundSpec browning = spec_of(kActionSpecs[1]); // the .303's figures
    CHECK(std::abs(gun_scale_q16(browning) - kUnity) <= 70);
    CHECK(std::abs(report_mhz_of(browning) - 1'600'000) <= 2'000);
    CHECK(std::abs(ring_mhz_of(browning) - 2'400'000) <= 3'000);
    CHECK(std::abs(knock_mhz_of(browning) - 120'000) <= 200);
    // The Hispano's: s = (50.3 / 3)^(1/3) = 2.56, so 625 Hz; its ring 2,400 x (10 / 50)^(1/3) =
    // 1,404 Hz; its knock 120 x (10 / 149)^(1/4) = 61 Hz.
    const GunSoundSpec hispano = spec_of(kActionSpecs[4]);
    CHECK(std::abs(gun_scale_q16(hispano) - 167'800) <= 400);
    CHECK(std::abs(report_mhz_of(hispano) - 625'000) <= 2'000);
    CHECK(std::abs(ring_mhz_of(hispano) - 1'404'000) <= 3'000);
    CHECK(std::abs(knock_mhz_of(hispano) - 61'000) <= 500);
    // The spec's own lines win; the knock never goes under 40 Hz.
    const GunSoundSpec rotary = spec_of(kActionSpecs[7]);
    CHECK(report_mhz_of(rotary) == 700'000);
    CHECK(ring_mhz_of(rotary) == 1'800'000);
    CHECK(knock_mhz_of(spec_of(kActionSpecs[6])) == 40'000);
}

TEST_CASE("Each action sounds its cycle's events; a spec's own events replace them") {
    std::array<GunEvent, kMaxGunEvents> e{};
    const int counts[kGunActions] = {4, 4, 2, 3, 5, 3, 2, 0};
    for (int a = 0; a < kGunActions; ++a) {
        CAPTURE(a);
        CHECK(gun_events(spec_of(kActionSpecs[a]), e) == counts[a]);
    }
    // The open bolt's: the bolt going home just before the shot, at 2,200 Hz for a 10 kg gun (step
    // A2 lowered it from 3,000).
    REQUIRE(gun_events(spec_of(kActionSpecs[1]), e) == 4);
    CHECK(e[0].phase == -3932);
    CHECK(std::abs(e[0].mhz - 2'200'000) <= 3'000);
    // A heavier gun's are lower, as its ring is.
    REQUIRE(gun_events(spec_of(kActionSpecs[0]), e) == 4);
    CHECK(e[3].mhz < 2'200'000);
    CHECK(e[3].phase > kUnity / 2); // the closed bolt's slam, late in the cycle
    // The gas test gun's own three.
    REQUIRE(gun_events(spec_of(kActionSpecs[3]), e) == 3);
    CHECK(e[1] == GunEvent{19'661, 1'800'000, -600, 2500});
}

TEST_CASE("The tables: their length the calibre's, a lead for an open bolt, five mixes of each "
          "variant") {
    const GunTables open = build_gun_tables(spec_of(kActionSpecs[1]), "open", 1150);
    CHECK(open.variants == 4);
    // The bolt home 0.06 of a cycle (2,504 samples at 1,150 a minute) before the shot.
    CHECK(std::abs(open.pre - 150) <= 1);
    CHECK(open.length == open.pre + 60 * 48);
    CHECK(open.samples.size() ==
          static_cast<std::size_t>(kGunMixes) * 4u * static_cast<std::size_t>(open.length));
    const GunTables delayed = build_gun_tables(spec_of(kActionSpecs[4]), "delayed", 650);
    CHECK(delayed.pre == 0);
    CHECK(delayed.length == 150 * 48);
    const GunTables loader = build_gun_tables(spec_of(kActionSpecs[6]), "loader", 30);
    CHECK(loader.length == 450 * 48);
    // Outside is the report only: nothing before the shot, where the open bolt's slam is.
    const std::vector<std::int16_t> outside = table_of(open, GunMix::Outside, 0);
    const std::vector<std::int16_t> close = table_of(open, GunMix::Close, 0);
    CHECK(std::all_of(outside.begin(), outside.begin() + open.pre,
                      [](std::int16_t v) { return v == 0; }));
    CHECK(std::any_of(close.begin(), close.begin() + open.pre,
                      [](std::int16_t v) { return v != 0; }));
    // Each table fades to nothing at its end.
    for (int m = 0; m < kGunMixes; ++m) {
        for (int v = 0; v < open.variants; ++v) {
            CHECK(open.table(static_cast<GunMix>(m), v)[open.length - 1] == 0);
        }
    }
    // The variants differ.
    CHECK(table_of(open, GunMix::Close, 0) != table_of(open, GunMix::Close, 1));
}

TEST_CASE("A spec, id and rate build the same tables every time; another id, other noise") {
    const GunSoundSpec spec = spec_of(kActionSpecs[0]);
    const GunTables a = build_gun_tables(spec, "closed", 800);
    const GunTables b = build_gun_tables(spec, "closed", 800);
    CHECK(a.samples == b.samples);
    const GunTables c = build_gun_tables(spec, "other", 800);
    CHECK(a.samples != c.samples);
    // The report's noise is one stream for every gun (time-scaled by its centre), so its outside
    // table is the same whatever the id, but for its level's +-1 dB.
    CHECK(shot_centre_hz(table_of(a, GunMix::Outside, 0), 0) ==
          doctest::Approx(shot_centre_hz(table_of(c, GunMix::Outside, 0), 0)).epsilon(0.001));
    // The rate moves the mechanism's events, not the report.
    const GunTables d = build_gun_tables(spec, "closed", 600);
    CHECK(table_of(a, GunMix::Close, 0) != table_of(d, GunMix::Close, 0));
    CHECK(table_of(a, GunMix::Outside, 0) == table_of(d, GunMix::Outside, 0));
}

TEST_CASE("The player is plain fixed-size data: it allocates nothing, so the audio thread can run "
          "it") {
    static_assert(std::is_trivially_copyable_v<GunPlayer>);
    static_assert(std::is_trivially_copyable_v<GunSlotPlay>);
    static_assert(sizeof(GunPlayer) < 8192);
}

TEST_CASE("Barrel 0 fires at exactly the game's rate, from its start delay") {
    const GunTables t = click();
    GunSoundParams p;
    p.start_ms = 0;
    // 1,200 a minute: a shot every 2,400 samples, the first at once.
    {
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 1200, 1}}};
        const std::vector<int> at = clicks_in(play(one, 1, {7}, kRate * 2, kGunBlock, p));
        REQUIRE(at.size() == 40);
        for (std::size_t k = 0; k < at.size(); ++k) {
            CHECK(at[k] == static_cast<int>(k) * 2400);
        }
    }
    // A rate that isn't a whole number of samples (700 a minute: 4,114.29): each shot on the
    // sample its clock (Q16) gives, never drifting from the true time.
    {
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 700, 1}}};
        const std::vector<int> at = clicks_in(play(one, 1, {7}, kRate * 59 / 10, kGunBlock, p));
        REQUIRE(at.size() == 69);
        const std::int64_t period_q16 = (std::int64_t{60} * kRate << 16) / 700;
        for (std::size_t k = 0; k < at.size(); ++k) {
            CHECK(at[k] == static_cast<int>((static_cast<std::int64_t>(k) * period_q16) >> 16));
            CHECK(std::abs(at[k] - static_cast<double>(k) * 60.0 * kRate / 700.0) <= 1.01);
        }
    }
    // A second slot's barrel 0: its start delay up to 25 ms, from the seed, then the same rate.
    {
        GunPlayer player;
        const std::array<GunSlotPlay, kMaxGunSlots> two{
            {{&t, GunMix::Close, 1200, 1}, {&t, GunMix::Close, 1200, 1}}};
        player.start(two, 2, {7, 7}, {});
        const std::int64_t first = player.first_shot(1, 0);
        CHECK(first > 0);
        CHECK(first < 25 * 48);
        std::vector<std::int16_t> out(static_cast<std::size_t>(kRate));
        player.render(out.data(), kRate);
        std::vector<int> at;
        for (const int c : clicks_in(out)) {
            if (c % 2400 != 0) {
                at.push_back(c); // slot 0's are on the 2,400s
            }
        }
        REQUIRE(at.size() >= 19);
        for (std::size_t k = 0; k < at.size(); ++k) {
            CHECK(at[k] == first + static_cast<int>(k) * 2400);
        }
    }
}

TEST_CASE(
    "The burst's first barrel fires the instant the trigger is pressed; every other barrel up "
    "to 25 ms late (decided 29)") {
    const GunTables t = click();
    const std::array<GunSlotPlay, kMaxGunSlots> slots{
        {{&t, GunMix::Close, 1200, 4}, {&t, GunMix::Close, 1200, 2}}};
    bool some_late = false;
    for (std::uint32_t seed = 1; seed < 20; ++seed) {
        CAPTURE(seed);
        GunPlayer player;
        player.start(slots, 2, {seed, seed + 100}, {});
        CHECK(player.first_shot(0, 0) == 0);
        for (const auto& [s, guns] : {std::pair{0, 4}, std::pair{1, 2}}) {
            for (int g = s == 0 ? 1 : 0; g < guns; ++g) {
                const std::int64_t first = player.first_shot(s, g);
                CHECK(first >= 0);
                CHECK(first < 25 * 48);
                some_late = some_late || first > 0;
            }
        }
        // The first sample is the first barrel's shot.
        std::vector<std::int16_t> out(16);
        player.render(out.data(), 16);
        CHECK(out[0] != 0);
    }
    CHECK(some_late);
    // An open bolt's first shot: its lead plays from the press, the shot after it.
    const GunTables open = build_gun_tables(spec_of(kActionSpecs[1]), "open", 1150);
    const std::array<GunSlotPlay, kMaxGunSlots> one{{{&open, GunMix::Close, 1150, 1}}};
    GunPlayer player;
    player.start(one, 1, {3}, {});
    CHECK(player.first_shot(0, 0) == open.pre);
}

TEST_CASE("A table's lead plays before the shot: the shot lands at the start delay plus the lead") {
    const GunTables open = build_gun_tables(spec_of(kActionSpecs[1]), "open", 1150);
    const std::array<GunSlotPlay, kMaxGunSlots> one{{{&open, GunMix::Outside, 1150, 1}}};
    GunSoundParams p;
    p.start_ms = 0;
    GunPlayer player;
    player.start(one, 1, {3}, p);
    CHECK(player.first_shot(0, 0) == open.pre);
    std::vector<std::int16_t> out(static_cast<std::size_t>(open.length));
    player.render(out.data(), open.length);
    // Outside, the report alone: silent until the shot, then sounding.
    CHECK(std::all_of(out.begin(), out.begin() + open.pre, [](std::int16_t v) { return v == 0; }));
    CHECK(out[static_cast<std::size_t>(open.pre) + 2] != 0);
}

TEST_CASE("A slot's other barrels are detuned evenly either side, summing to nothing; a lone other "
          "is the detune off") {
    const GunTables t = click();
    const std::int32_t d = GunSoundParams{}.detune;
    for (int guns = 1; guns <= kMaxGunsPerSlot; ++guns) {
        CAPTURE(guns);
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 1200, guns}}};
        GunPlayer player;
        player.start(one, 1, {11}, {});
        CHECK(player.detune(0, 0) == 0);
        std::int64_t sum = 0;
        std::int32_t lo = 0;
        std::int32_t hi = 0;
        for (int g = 1; g < guns; ++g) {
            const std::int32_t x = player.detune(0, g);
            sum += x;
            lo = std::min(lo, x);
            hi = std::max(hi, x);
            CHECK(std::abs(x) <= d);
        }
        if (guns == 2) {
            CHECK(std::abs(player.detune(0, 1)) == d);
        } else if (guns > 2) {
            CHECK(sum == 0);
            CHECK(lo == -d);
            CHECK(hi == d);
        }
    }
    // The seed picks who is which: the same seed the same, others not always.
    const std::array<GunSlotPlay, kMaxGunSlots> four{{{&t, GunMix::Close, 1200, 5}}};
    GunPlayer a;
    GunPlayer b;
    a.start(four, 1, {11}, {});
    b.start(four, 1, {11}, {});
    bool differs = false;
    for (std::uint32_t seed = 1; seed < 20; ++seed) {
        GunPlayer c;
        c.start(four, 1, {seed}, {});
        for (int g = 0; g < 5; ++g) {
            CHECK(a.detune(0, g) == b.detune(0, g));
            differs = differs || c.detune(0, g) != a.detune(0, g);
        }
    }
    CHECK(differs);
}

TEST_CASE("Two guns 2% apart drift through each other: one gun's clicks at its own rate") {
    const GunTables t = click(1);
    GunSoundParams p;
    p.start_ms = 0;
    const std::array<GunSlotPlay, kMaxGunSlots> two{{{&t, GunMix::Close, 1200, 2}}};
    GunPlayer player;
    player.start(two, 1, {5}, p);
    const std::int32_t d = player.detune(0, 1);
    std::vector<std::int16_t> out(static_cast<std::size_t>(kRate * 5));
    player.render(out.data(), kRate * 5);
    // 5 s: gun 0's 100 shots and gun 1's 100 x (1 + detune), within one.
    const double expected = 100.0 + 100.0 * (1.0 + static_cast<double>(d) / kUnity);
    CHECK(std::abs(static_cast<double>(player.shots()) - expected) <= 1.5);
}

TEST_CASE("However it's cut into blocks, the player plays the same samples") {
    const GunTables open = build_gun_tables(spec_of(kActionSpecs[1]), "open", 1150);
    const GunTables delayed = build_gun_tables(spec_of(kActionSpecs[4]), "delayed", 650);
    const std::array<GunSlotPlay, kMaxGunSlots> slots{{{&delayed, GunMix::Wing, 650, 1},
                                                       {&delayed, GunMix::Wing, 650, 1},
                                                       {&open, GunMix::Wing, 1150, 2},
                                                       {&open, GunMix::Wing, 1150, 2}}};
    const std::array<std::uint32_t, kMaxGunSlots> seeds{1, 2, 3, 4};
    const std::vector<std::int16_t> whole = play(slots, 4, seeds, kRate, kGunBlock);
    for (const int block : {1, 37, 100, 255}) {
        CAPTURE(block);
        CHECK(play(slots, 4, seeds, kRate, block) == whole);
    }
    // And seeded: the same seeds the same, others not.
    CHECK(play(slots, 4, seeds, kRate, kGunBlock) == whole);
    CHECK(play(slots, 4, {5, 6, 7, 8}, kRate, kGunBlock) != whole);
}

TEST_CASE("Let go, no shot starts; the ones playing ring out, then it's done") {
    const GunTables delayed = build_gun_tables(spec_of(kActionSpecs[4]), "delayed", 650);
    const std::array<GunSlotPlay, kMaxGunSlots> one{{{&delayed, GunMix::Close, 650, 1}}};
    std::int64_t shots = 0;
    std::int64_t dropped = 0;
    const std::vector<std::int16_t> s =
        render_guns(one, 1, "let-go", kRate / 2, kRate * 2, false, {}, &shots, &dropped);
    // Half a second at 650 a minute: 6 shots (the first at the press), then the last rings out.
    CHECK(shots >= 5);
    CHECK(shots <= 6);
    CHECK(dropped == 0);
    CHECK(static_cast<int>(s.size()) <= kRate / 2 + delayed.length + kGunBlock);
    CHECK(static_cast<int>(s.size()) < kRate * 2);
    // Padded, it runs to the end, silent after.
    const std::vector<std::int16_t> padded =
        render_guns(one, 1, "let-go", kRate / 2, kRate * 2, true);
    CHECK(static_cast<int>(padded.size()) == kRate * 2);
    CHECK(std::all_of(padded.begin() + kRate, padded.end(), [](std::int16_t v) { return v == 0; }));
}

TEST_CASE("Past 24 shots sounding at once the oldest is dropped, and counted") {
    // A table a second long, 24 guns at 1,200 a minute: some 480 shots a second sounding.
    GunTables t = click();
    t.length = kRate;
    t.samples.assign(static_cast<std::size_t>(kGunMixes) * static_cast<std::size_t>(kRate), 10);
    const std::array<GunSlotPlay, kMaxGunSlots> busy{
        {{&t, GunMix::Close, 1200, 12}, {&t, GunMix::Close, 1200, 12}}};
    GunPlayer player;
    player.start(busy, 2, {1, 2}, {});
    std::array<std::int16_t, kGunBlock> block{};
    for (int k = 0; k < kRate / kGunBlock; ++k) {
        player.render(block.data(), kGunBlock);
        CHECK(player.playing() <= kMaxGunPlayheads);
    }
    CHECK(player.dropped() > 0);
    CHECK(player.shots() > kMaxGunPlayheads);
    // Never more than 24 tables' worth.
    CHECK(std::all_of(block.begin(), block.end(), [](std::int16_t v) { return v <= 240; }));
}

TEST_CASE("The sheet's fits: every gun shot, none dropped, the right count of shots") {
    std::map<std::string, GunTables> store;
    for (const GunSheetFit& f : kGunSheetFits) {
        CAPTURE(f.id);
        double a_second = 0.0;
        for (int s = 0; s < f.slots; ++s) {
            const GunSheetSlot& slot = f.slot[static_cast<std::size_t>(s)];
            a_second += slot.rpm * slot.guns / 60.0;
        }
        std::int64_t shots = 0;
        std::int64_t dropped = 0;
        const std::vector<std::int16_t> s =
            render_guns(fit_slots(f, store), f.slots, f.id, kGunFitSamples,
                        kGunFitSamples + kMaxGunTableSamples, false, {}, &shots, &dropped);
        CHECK(dropped == 0);
        // 3 s of each gun, less its start delay (up to 25 ms) and give or take its detune.
        const double expected = a_second * 3.0;
        CHECK(static_cast<double>(shots) >= expected * 0.97 - 6.0);
        CHECK(static_cast<double>(shots) <= expected * 1.03 + 6.0);
    }
}

TEST_CASE("The guards (design/sound_guns.md, Validation): each gun's pulse within 2% of its game "
          "rate; the report centres in the energies' order; the loudest ARCADE fit under -1 dBFS; "
          "crack-led and thump-led") {
    const GunLead lead = GENERATE(GunLead::Crack, GunLead::Thump);
    const std::string word = lead_word(lead);
    CAPTURE(word);
    struct Measured {
        std::int32_t energy_j;
        double centre;
    };
    std::vector<Measured> centres;
    for (const GunSheetGun& g : kGunSheetGuns) {
        CAPTURE(g.id);
        const GunSoundSpec spec = shipped_spec(g.id);
        const GunTables t = build_gun_tables(spec, g.id, g.rpm, led(lead));
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, g.rpm, 1}}};
        const std::vector<std::int16_t> burst = render_guns(
            one, 1, g.id, kGunBurstSamples, kGunBurstSamples + kMaxGunTableSamples, false);
        const double rate = g.rpm / 60.0;
        const double pulse = shot_rate_hz(burst);
        CAPTURE(pulse);
        CHECK(std::abs(pulse / rate - 1.0) < 0.02);
        centres.push_back({spec.energy_j, report_centre(t)});
    }
    std::sort(centres.begin(), centres.end(),
              [](const Measured& a, const Measured& b) { return a.energy_j < b.energy_j; });
    for (std::size_t i = 1; i < centres.size(); ++i) {
        CAPTURE(centres[i - 1].centre);
        CAPTURE(centres[i].centre);
        CHECK(centres[i].centre < centres[i - 1].centre);
    }
    // ARCADE: the close mix.
    std::map<std::string, GunTables> store;
    double loudest = -120.0;
    for (const GunSheetFit& f : kGunSheetFits) {
        const std::vector<std::int16_t> s =
            render_guns(fit_slots(f, store, false, lead), f.slots, f.id, kGunFitSamples,
                        kGunFitSamples + kMaxGunTableSamples, false);
        CAPTURE(f.id);
        CAPTURE(peak_db(s));
        loudest = std::max(loudest, peak_db(s));
    }
    CHECK(loudest < -1.0);
}

TEST_CASE("Body (decided 26): a shot's power between the thump and the crack, 200-800 Hz, isn't "
          "scooped out") {
    // Step A's Browning burst had 13 dB of its power there less than a flat share would; the
    // Hurricane's 8 the same. Now within 8 dB, in both leads.
    const GunLead lead = GENERATE(GunLead::Crack, GunLead::Thump);
    const std::string word = lead_word(lead);
    CAPTURE(word);
    for (const char* id : {"browning-303", "hispano-ii"}) {
        CAPTURE(id);
        const GunTables t = build_gun_tables(shipped_spec(id), id, 1000, led(lead));
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 1000, 1}}};
        const std::vector<std::int16_t> burst = render_guns(
            one, 1, id, kGunBurstSamples, kGunBurstSamples + kMaxGunTableSamples, false);
        CHECK(band_share_db(burst, 200.0, 800.0) > -8.0);
    }
}

TEST_CASE("Crack-led and thump-led (decided 30 and 37): the same report; thump-led, the default, "
          "heavier, its crack still over its thump") {
    CHECK(GunSoundParams{}.lead == GunLead::Thump);
    CHECK(std::string_view(lead_word(GunLead::Crack)) == "crack");
    CHECK(std::string_view(lead_word(GunLead::Thump)) == "thump");
    const std::string id = GENERATE(std::string("browning-303"), std::string("hispano-ii"));
    CAPTURE(id);
    const GunSoundSpec spec = shipped_spec(id);
    const GunTables crack = build_gun_tables(spec, id, 900, led(GunLead::Crack));
    const GunTables thump = build_gun_tables(spec, id, 900);
    CHECK(crack.lead == GunLead::Crack);
    CHECK(thump.lead == GunLead::Thump);
    for (int v = 0; v < crack.variants; ++v) {
        CAPTURE(v);
        // Outside, the report alone: the same sound, only its level differs.
        const std::vector<std::int16_t> a = table_of(crack, GunMix::Outside, v);
        const std::vector<std::int16_t> b = table_of(thump, GunMix::Outside, v);
        CHECK(
            shot_centre_hz(a, static_cast<std::size_t>(crack.pre)) ==
            doctest::Approx(shot_centre_hz(b, static_cast<std::size_t>(thump.pre))).epsilon(0.01));
        // Close, thump-led has less of its power in the crack's band (each shot 50 ms into quiet,
        // as the sheet's single is, so the spectrum's frames see it whole); a .303's more in its
        // thump's, its knock well under its report (a Hispano's report has its own body there).
        const std::vector<std::int16_t> c = table_of(crack, GunMix::Close, v);
        const std::vector<std::int16_t> t = table_of(thump, GunMix::Close, v);
        const auto quiet_around = [](const std::vector<std::int16_t>& s) {
            std::vector<std::int16_t> q(static_cast<std::size_t>(kRate / 10) + s.size(), 0);
            std::copy(s.begin(), s.end(), q.begin() + kRate / 20);
            return q;
        };
        const std::vector<std::int16_t> cq = quiet_around(c);
        const std::vector<std::int16_t> tq = quiet_around(t);
        CHECK(band_share_db(tq, 1000.0, 24'001.0) < band_share_db(cq, 1000.0, 24'001.0));
        if (id == "browning-303") {
            CHECK(band_share_db(tq, 0.0, 200.0) > band_share_db(cq, 0.0, 200.0) + 1.0);
        }
        // The close mix less its report (the outside table: close has it at 0 dB too) is the
        // thump and the mechanism. Crack-led, the report has about 5 dB more energy; thump-led,
        // about 2 dB more (kThumpCrackCdb), the same for every gun; both with the report's peak
        // on top.
        const auto rest_of = [](const std::vector<std::int16_t>& close,
                                const std::vector<std::int16_t>& report) {
            std::vector<std::int16_t> r(close.size());
            for (std::size_t i = 0; i < close.size(); ++i) {
                r[i] = static_cast<std::int16_t>(close[i] - report[i]);
            }
            return r;
        };
        const std::vector<std::int16_t> crack_rest = rest_of(c, a);
        const std::vector<std::int16_t> thump_rest = rest_of(t, b);
        const double crack_over = energy_db(a) - energy_db(crack_rest);
        const double thump_over = energy_db(b) - energy_db(thump_rest);
        CHECK(crack_over > 4.0);
        CHECK(thump_over > 1.0);
        CHECK(thump_over < 3.0);
        CHECK(crack_over > thump_over + 2.0);
        CHECK(peak_db(b) > peak_db(thump_rest) + 2.0);
        CHECK(peak_db(a) > peak_db(crack_rest) + 2.0);
    }
}

TEST_CASE("The sheet's level-matched copy of a thump-led burst (decided 34): its crack-led twin's "
          "RMS, or a -1 dBFS peak") {
    const GunSoundSpec spec = shipped_spec("browning-303");
    const GunTables crack = build_gun_tables(spec, "browning-303", 1150, led(GunLead::Crack));
    const GunTables thump = build_gun_tables(spec, "browning-303", 1150, led(GunLead::Thump));
    const auto burst = [](const GunTables& t) {
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, 1150, 1}}};
        return render_guns(one, 1, "browning-303", kGunBurstSamples,
                           kGunBurstSamples + kMaxGunTableSamples, false);
    };
    const std::vector<std::int16_t> c = burst(crack);
    const std::vector<std::int16_t> t = burst(thump);
    const SoundNumbers cn = sound_numbers(c);
    const LevelMatch m = level_matched(t, cn.rms_db, -1.0);
    const SoundNumbers mn = sound_numbers(m.samples);
    CAPTURE(m.gain_db);
    CAPTURE(m.short_db);
    if (m.short_db > 0.0) {
        CHECK(mn.peak_db == doctest::Approx(-1.0).epsilon(0.001));
    } else {
        CHECK(std::abs(mn.rms_db - cn.rms_db) < 0.1);
        CHECK(mn.peak_db <= -1.0);
    }
}

TEST_CASE("The model gives the same samples on every compiler (golden hashes)") {
    // Pinned on MSVC and checked with clang (design/sound_guns.md, Build plan A). A deliberate
    // change to the model updates them in the same change and says why. Re-pinned in step A2: the
    // report's body and wider, longer gas, the tamer ring, the lower, broader transients, the new
    // thump, both leads (decided 26 and 30) and the first barrel at the press (decided 29). The
    // thump-led ones again in A2's round 3 (decided 37): its report by energy, 2 dB over its thump,
    // and its level re-set for the budget; the crack-led ones didn't move.
    // Each action's test gun: its every table, every mix and variant, built at 900 a minute,
    // crack-led and thump-led.
    const std::uint64_t tables[kGunLeads][kGunActions] = {
        {
            15427242711850645770ull, // closed-bolt
            2032198745787994216ull,  // open-bolt
            15144996848437879689ull, // blowback
            11844307371711042807ull, // gas (its own events)
            204089888755248574ull,   // delayed-blowback
            137916785424301908ull,   // recoil
            7244333602791326647ull,  // loader
            11350791303782774716ull, // rotary (every optional line)
        },
        {
            15119953540582272895ull, // closed-bolt
            11497491758360338557ull, // open-bolt
            2512388580465102989ull,  // blowback
            6799750468321396769ull,  // gas (its own events)
            11029835674153539036ull, // delayed-blowback
            11410036029503893300ull, // recoil
            16729842441963436392ull, // loader
            2842875822900535451ull,  // rotary (every optional line)
        },
    };
    // A second of the Hurricane I's eight Brownings (the shipped spec), close and in the wing.
    const std::uint64_t hurricane_close[kGunLeads] = {5127872624229246574ull,
                                                      7266054675698775518ull};
    const std::uint64_t hurricane_wing[kGunLeads] = {16595042704332980545ull,
                                                     7894476670334785812ull};
    const GunSheetFit& hurricane = kGunSheetFits[0];
    REQUIRE(std::string_view(hurricane.id) == "hurricane1-0");
    for (int l = 0; l < kGunLeads; ++l) {
        const auto lead = static_cast<GunLead>(l);
        const std::string word = lead_word(lead);
        CAPTURE(word);
        for (int a = 0; a < kGunActions; ++a) {
            CAPTURE(a);
            const GunTables t =
                build_gun_tables(spec_of(kActionSpecs[a]), "golden", 900, led(lead));
            CHECK(hash_samples(t.samples) == tables[l][a]);
        }
        std::map<std::string, GunTables> store;
        CHECK(hash_samples(render_guns(fit_slots(hurricane, store, false, lead), hurricane.slots,
                                       hurricane.id, kRate, kRate, true)) == hurricane_close[l]);
        CHECK(hash_samples(render_guns(fit_slots(hurricane, store, true, lead), hurricane.slots,
                                       hurricane.id, kRate, kRate, true)) == hurricane_wing[l]);
    }
}
