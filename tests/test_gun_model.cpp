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
#include "core/gun_listen.hpp"
#include "core/gun_spec.hpp"
#include "core/gun_voice.hpp"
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

// The mixes as they were until decided 45, the mechanism in all but the outside's: what turning it
// back on gives, so its model stays tested.
constexpr GunMixTable kWithMechanism{{
    {0, -1200, -600},
    {-600, -600, 0},
    {-300, -1800, -600},
    {-300, -1200, -1200},
    {0, kGunMixOff, kGunMixOff},
}};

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

TEST_CASE("Each action has its cycle's events; a spec's own events replace them") {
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

TEST_CASE("The tables: their length the calibre's, from the shot, five mixes of each variant") {
    const GunTables open = build_gun_tables(spec_of(kActionSpecs[1]), "open", 1150);
    CHECK(open.variants == 4);
    CHECK(open.pre == 0); // no lead for an open bolt (decided 45)
    CHECK(open.length == 60 * 48);
    CHECK(open.samples.size() ==
          static_cast<std::size_t>(kGunMixes) * 4u * static_cast<std::size_t>(open.length));
    const GunTables delayed = build_gun_tables(spec_of(kActionSpecs[4]), "delayed", 650);
    CHECK(delayed.pre == 0);
    CHECK(delayed.length == 150 * 48);
    const GunTables loader = build_gun_tables(spec_of(kActionSpecs[6]), "loader", 30);
    CHECK(loader.length == 450 * 48);
    // Each table fades to nothing at its end.
    for (int m = 0; m < kGunMixes; ++m) {
        for (int v = 0; v < open.variants; ++v) {
            CHECK(open.table(static_cast<GunMix>(m), v)[open.length - 1] == 0);
        }
    }
    // The variants differ.
    CHECK(table_of(open, GunMix::Close, 0) != table_of(open, GunMix::Close, 1));
}

TEST_CASE(
    "The mechanism is in no mix (decided 45): every table starts at its shot, and nothing that "
    "sets the mechanism changes a sample") {
    CHECK_FALSE(mechanism_heard());
    for (const GunMixLevels& m : kGunMixLevels) {
        CHECK(m.mechanism_cdb == kGunMixOff);
    }
    const GunLead lead = GENERATE(GunLead::Crack, GunLead::Thump);
    const std::string word = lead_word(lead);
    CAPTURE(word);
    for (int a = 0; a < kGunActions; ++a) {
        CAPTURE(a);
        const GunSoundSpec spec = spec_of(kActionSpecs[a]);
        const GunTables t = build_gun_tables(spec, "gun", 900, led(lead));
        CHECK(t.pre == 0);
        // With the mechanism turned back on by the table, its tables differ.
        const std::vector<std::int16_t> on =
            build_gun_tables(spec, "gun", 900, led(lead), kWithMechanism).samples;
        if (spec.action != GunAction::Rotary) { // (its own has no events)
            CHECK(on != t.samples);
        }
        // Its events are the action's (on a gun with none of its own), placed by the rate, pitched
        // by the weight, rung by the ring. (A rotary gun's tables are shorter: gun_table_ms.)
        for (int b = 0; b < kGunActions; ++b) {
            CAPTURE(b);
            GunSoundSpec as = spec;
            as.action = static_cast<GunAction>(b);
            as.custom_events = false;
            as.event_count = 0;
            if (b == a ||
                gun_table_ms(as.calibre, as.action) != gun_table_ms(spec.calibre, spec.action)) {
                continue;
            }
            CHECK(build_gun_tables(as, "gun", 900, led(lead)).samples == t.samples);
            CHECK(build_gun_tables(as, "gun", 900, led(lead), kWithMechanism).samples != on);
        }
        CHECK(build_gun_tables(spec, "gun", 300, led(lead)).samples == t.samples);
        GunSoundSpec other = spec;
        other.weight_g = 3 * spec.weight_g;
        other.ring_mhz = 900'000;
        other.ring_ms = 90;
        other.custom_events = true;
        other.event_count = 1;
        other.events[0] = {-20'000, 5'000'000, 1200, 20'000}; // loud, long before the shot
        const GunTables o = build_gun_tables(other, "gun", 900, led(lead));
        CHECK(o.pre == 0);
        CHECK(o.samples == t.samples);
    }
    for (int ti = 0; ti < kGunTypes; ++ti) {
        const auto type = static_cast<GunType>(ti);
        const std::string id = gun_type_id(type);
        CAPTURE(id);
        CHECK(build_gun_tables(shipped_spec(id), id, gun_sheet_rpm(type), led(lead)).pre == 0);
    }
}

TEST_CASE("Turned back on in the mixes, the mechanism is as it was: an open bolt's lead, its slam "
          "before the shot, its events placed by the rate; outside the report alone") {
    CHECK(mechanism_heard(kWithMechanism));
    const GunSoundSpec spec = spec_of(kActionSpecs[1]);
    const GunTables open = build_gun_tables(spec, "open", 1150, {}, kWithMechanism);
    // The bolt home 0.06 of a cycle (2,504 samples at 1,150 a minute) before the shot.
    CHECK(std::abs(open.pre - 150) <= 1);
    CHECK(open.length == open.pre + 60 * 48);
    const std::vector<std::int16_t> outside = table_of(open, GunMix::Outside, 0);
    const std::vector<std::int16_t> close = table_of(open, GunMix::Close, 0);
    CHECK(std::all_of(outside.begin(), outside.begin() + open.pre,
                      [](std::int16_t v) { return v == 0; }));
    CHECK(std::any_of(close.begin(), close.begin() + open.pre,
                      [](std::int16_t v) { return v != 0; }));
    // The report's the same without it, but for the lead.
    const GunTables without = build_gun_tables(spec, "open", 1150);
    CHECK(std::vector<std::int16_t>(outside.begin() + open.pre, outside.end()) ==
          table_of(without, GunMix::Outside, 0));
    // The rate moves the events, not the report.
    const GunSoundSpec closed = spec_of(kActionSpecs[0]);
    const GunTables a = build_gun_tables(closed, "closed", 800, {}, kWithMechanism);
    const GunTables d = build_gun_tables(closed, "closed", 600, {}, kWithMechanism);
    CHECK(table_of(a, GunMix::Close, 0) != table_of(d, GunMix::Close, 0));
    CHECK(table_of(a, GunMix::Outside, 0) == table_of(d, GunMix::Outside, 0));
}

TEST_CASE(
    "The crack's start (decided 45): every shot rises from near silence, over 0.4 ms on a .303 "
    "and longer for a bigger gun, not from its full height at once") {
    const GunLead lead = GENERATE(GunLead::Crack, GunLead::Thump);
    const std::string word = lead_word(lead);
    CAPTURE(word);
    for (int ti = 0; ti < kGunTypes; ++ti) {
        const auto type = static_cast<GunType>(ti);
        const std::string id = gun_type_id(type);
        CAPTURE(id);
        const GunSoundSpec spec = shipped_spec(id);
        const GunTables t = build_gun_tables(spec, id, gun_sheet_rpm(type), led(lead));
        // An eighth of the rise in, the smooth step is at a 23rd.
        const auto eighth = static_cast<std::size_t>(400 * 48 * gun_scale_q16(spec) /
                                                     (std::int64_t{kUnity} * 8'000));
        for (int m = 0; m < kGunMixes; ++m) {
            CAPTURE(m);
            for (int v = 0; v < t.variants; ++v) {
                const std::vector<std::int16_t> s = table_of(t, static_cast<GunMix>(m), v);
                const auto size = [](std::int16_t x) { return std::abs(static_cast<int>(x)); };
                int peak = 0;
                for (const std::int16_t x : s) {
                    peak = std::max(peak, size(x));
                }
                REQUIRE(peak > 0);
                if (static_cast<GunMix>(m) == GunMix::Outside) {
                    // The report alone: from nothing.
                    CHECK(s[0] == 0);
                    for (std::size_t i = 0; i <= eighth; ++i) {
                        CHECK(size(s[i]) * 10 < peak);
                    }
                } else {
                    // The thump's panel rattle is under it, from the first sample: most where the
                    // thump leads, in the cowl.
                    CHECK(size(s[0]) * 100 <
                          peak * (static_cast<GunMix>(m) == GunMix::Close ? 6 : 8));
                }
            }
        }
    }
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
}

TEST_CASE(
    "A laser bolt (the XF-77 Starling's L-7s): a bright falling chirp, no thump, its mixes the "
    "report alone") {
    const GunSoundSpec spec = shipped_spec("xwing-laser");
    REQUIRE(spec.laser);
    const GunTables t = build_gun_tables(spec, "xwing-laser", 1000);
    CHECK(t.laser);
    CHECK(t.pre == 0);                          // no mechanism: the bolt starts at the shot
    CHECK(t.length == (110 * 3 / 2 + 20) * 48); // its chirp and a tail
    CHECK(t.variants == kDefaultGunVariants);
    // The laser's tables are integer-only and pinned on MSVC and checked with clang, as the
    // firearms' are (design/sound_guns.md, Determinism and tests): every mix and variant at 1,000
    // a minute.
    CHECK(hash_samples(t.samples) == 10778220322030582110ull);
    // No thump and no mechanism: close and outside are the same report, variant by variant; the
    // cockpit installations are that report turned down.
    for (int v = 0; v < t.variants; ++v) {
        CAPTURE(v);
        const std::vector<std::int16_t> outside = table_of(t, GunMix::Outside, v);
        CHECK(table_of(t, GunMix::Close, v) == outside);
        CHECK(table_of(t, GunMix::Cowl, v) != outside);
        CHECK(energy_db(table_of(t, GunMix::Cowl, v)) < energy_db(outside));
        CHECK(energy_db(table_of(t, GunMix::Wing, v)) > energy_db(table_of(t, GunMix::Cowl, v)));
        // Every shot starts and ends in silence, and the variants differ.
        CHECK(outside.front() == 0);
        CHECK(outside.back() == 0);
    }
    CHECK(table_of(t, GunMix::Outside, 0) != table_of(t, GunMix::Outside, 1));
    // It's a bright bolt, not a low thump: most of its power is above the thump's 120 Hz knock.
    const std::vector<std::int16_t> outside = table_of(t, GunMix::Outside, 0);
    CHECK(band_share_db(outside, 200.0, 24'001.0) > -3.0);
    // The chirp falls: the first 50 ms' spectrum is higher than the last 50 ms'.
    const double early = shot_centre_hz(outside, 1000);
    const double late = shot_centre_hz(outside, 5000);
    CAPTURE(early);
    CAPTURE(late);
    CHECK(early > late * 1.2);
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
        const std::vector<std::int16_t> burst = render_gun_voice(
            one, 1, id, kGunBurstSamples, kGunBurstSamples + kMaxGunTableSamples, false, led(lead));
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
        // Close, a .303's thump-led has less of its power in the crack's band and more in its
        // thump's, its knock well under its report (each shot 50 ms into quiet, as the sheet's
        // single is, so the spectrum's frames see it whole). A Hispano's report has its own body
        // there, and since the mechanism went (decided 45) the two leads' shares are alike.
        const std::vector<std::int16_t> c = table_of(crack, GunMix::Close, v);
        const std::vector<std::int16_t> t = table_of(thump, GunMix::Close, v);
        const auto quiet_around = [](const std::vector<std::int16_t>& s) {
            std::vector<std::int16_t> q(static_cast<std::size_t>(kRate / 10) + s.size(), 0);
            std::copy(s.begin(), s.end(), q.begin() + kRate / 20);
            return q;
        };
        const std::vector<std::int16_t> cq = quiet_around(c);
        const std::vector<std::int16_t> tq = quiet_around(t);
        if (id == "browning-303") {
            CHECK(band_share_db(tq, 1000.0, 24'001.0) < band_share_db(cq, 1000.0, 24'001.0));
            CHECK(band_share_db(tq, 0.0, 200.0) > band_share_db(cq, 0.0, 200.0) + 1.0);
        }
        // The close mix less its report (the outside table: close has it at 0 dB too) is the
        // thump. Crack-led, the report has about 6 dB more energy; thump-led, about 2 dB more
        // (kThumpCrackCdb), the same for every gun; both with the report's peak on top.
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
    if (id == "hispano-ii") {
        // Each lead's level is set so that four Hispanos peak at the same place in the close mix
        // (design/sound_guns.md, The shot tables), so one is as loud in either, over its variants.
        std::vector<std::int16_t> c;
        std::vector<std::int16_t> t;
        for (int v = 0; v < crack.variants; ++v) {
            const std::vector<std::int16_t> cv = table_of(crack, GunMix::Close, v);
            const std::vector<std::int16_t> tv = table_of(thump, GunMix::Close, v);
            c.insert(c.end(), cv.begin(), cv.end());
            t.insert(t.end(), tv.begin(), tv.end());
        }
        CHECK(std::abs(energy_db(t) - energy_db(c)) < 1.0);
        CHECK(std::abs(peak_db(t) - peak_db(c)) < 1.0);
    }
}

TEST_CASE("The model gives the same samples on every compiler (golden hashes)") {
    // Pinned on MSVC and checked with clang (design/sound_guns.md, Build plan A). A deliberate
    // change to the model updates them in the same change and says why. Re-pinned in step A2: the
    // report's body and wider, longer gas, the tamer ring, the lower, broader transients, the new
    // thump, both leads (decided 26 and 30) and the first barrel at the press (decided 29). The
    // thump-led ones again in A2's round 3 (decided 37): its report by energy, 2 dB over its thump,
    // and its level re-set for the budget; the crack-led ones didn't move. All again for decided
    // 45, the owner hearing a click on the guns: the mechanism off in every mix, so no lead before
    // an open bolt's shot, and the crack rising from nothing over 0.4 ms x s.
    // Each action's test gun: its every table, every mix and variant, built at 900 a minute,
    // crack-led and thump-led.
    const std::uint64_t tables[kGunLeads][kGunActions] = {
        {
            17320468722315488780ull, // closed-bolt
            18331685073431522766ull, // open-bolt
            4594018062229834921ull,  // blowback
            2373644970450890531ull,  // gas (its own events)
            17672343144889517360ull, // delayed-blowback
            6090001511293299356ull,  // recoil
            7443040953817408958ull,  // loader
            8643413793182458588ull,  // rotary (every optional line)
        },
        {
            17481862023158995521ull, // closed-bolt
            10650028569142716711ull, // open-bolt
            18092076624001585394ull, // blowback
            10359228720391341404ull, // gas (its own events)
            8249134319828708986ull,  // delayed-blowback
            10727195194984912218ull, // recoil
            1140046202811164990ull,  // loader
            16118807712882367874ull, // rotary (every optional line)
        },
    };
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
    }
}

TEST_CASE("The mechanism, off in every mix since decided 45, gives the same samples on every "
          "compiler when it's turned back on (golden hashes)") {
    // Pinned on MSVC and checked with clang, so the model kept for its return doesn't drift
    // unheard: each action's test gun as above, in the mixes as they were until decided 45. The gas
    // gun's events are its own; its action's cycle comes after, on the same gun. The rotary has no
    // events, so its tables are those without the mechanism.
    const std::uint64_t tables[kGunLeads][kGunActions + 1] = {
        {
            1442201186668748569ull,  // closed-bolt
            8410713986738743436ull,  // open-bolt
            17534014766053798168ull, // blowback
            14550614668007735800ull, // gas (its own events)
            5663527137860298520ull,  // delayed-blowback
            13746459319122512688ull, // recoil
            7665595796450068141ull,  // loader
            8643413793182458588ull,  // rotary (every optional line)
            3995956900767282775ull,  // gas (its action's)
        },
        {
            12011180827166213880ull, // closed-bolt
            7354514359185491823ull,  // open-bolt
            17797750777333479499ull, // blowback
            15203838591372428152ull, // gas (its own events)
            14568304111408852765ull, // delayed-blowback
            3130924117836868121ull,  // recoil
            2091736043571741162ull,  // loader
            16118807712882367874ull, // rotary (every optional line)
            590992992834731618ull,   // gas (its action's)
        },
    };
    for (int l = 0; l < kGunLeads; ++l) {
        const auto lead = static_cast<GunLead>(l);
        const std::string word = lead_word(lead);
        CAPTURE(word);
        for (int a = 0; a <= kGunActions; ++a) {
            CAPTURE(a);
            GunSoundSpec spec =
                spec_of(kActionSpecs[a < kGunActions ? a : static_cast<int>(GunAction::Gas)]);
            if (a == kGunActions) {
                spec.custom_events = false;
                spec.event_count = 0;
            }
            const GunTables t = build_gun_tables(spec, "golden", 900, led(lead), kWithMechanism);
            CHECK(hash_samples(t.samples) == tables[l][a]);
            if (spec.action == GunAction::Rotary) {
                CHECK(t.samples == build_gun_tables(spec, "golden", 900, led(lead)).samples);
            }
        }
    }
}

TEST_CASE("The guards (design/sound_guns.md, Validation) on every shipped firearm: its pulse "
          "within 2% of its game rate, and the report centres in the energies' order") {
    struct Measured {
        std::string id;
        std::int32_t energy_j;
        double centre;
    };
    std::vector<Measured> centres;
    GunSoundParams dry;
    dry.body = false;
    dry.drive_cdb = 0;
    dry.ceiling_cdb = 0;
    for (int ti = 0; ti < kGunTypes; ++ti) {
        const auto type = static_cast<GunType>(ti);
        const std::string id = gun_type_id(type);
        CAPTURE(id);
        const std::int32_t rpm = gun_sheet_rpm(type);
        const GunSoundSpec spec = shipped_spec(id);
        const GunTables t = build_gun_tables(spec, id, rpm);
        // A laser's bolt isn't a muzzle report: its chirp falls from its `laser` line, not from its
        // energy, so it has no report centre to keep in that order. Its pulse is still its game
        // rate (the dry measure reads 16.67 a second), so that guard holds it too.
        if (type != GunType::XWingLaser) {
            centres.push_back({id, spec.energy_j, report_centre(t)});
        }
        const double rate = rpm / 60.0;
        if (rate > 50.0) {
            continue; // the M61A2's shots are a tone: the sheet reads its rate from its spectrum
        }
        // Fired as the game fires, at least six shots, measured while it fires.
        const int held =
            std::max(kGunBurstSamples, static_cast<int>(std::ceil(6.0 * 60.0 / rpm * kRate)));
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, rpm, 1}}};
        const std::vector<std::int16_t> s =
            render_gun_voice(one, 1, id, held, held + kMaxGunTableSamples, false, dry);
        const std::vector<std::int16_t> firing(
            s.begin() + kRate / 10,
            s.begin() + std::min<std::size_t>(s.size(), static_cast<std::size_t>(held)));
        const double pulse = shot_rate_hz(firing, std::min(1.0, rate * 0.5), 60.0);
        CAPTURE(pulse);
        CHECK(std::abs(pulse / rate - 1.0) < 0.02);
    }
    // Lighter guns' reports higher, between guns whose energies differ by more than 10% (the
    // rifle-calibre guns' 3.0-3.3 kJ may fall either way).
    for (const Measured& a : centres) {
        for (const Measured& b : centres) {
            if (b.energy_j > a.energy_j * 11 / 10) {
                CAPTURE(a.id);
                CAPTURE(b.id);
                CHECK(b.centre < a.centre);
            }
        }
    }
}

TEST_CASE("Japan's guns (design/sound_guns.md, Japan's guns): each on its beat at every rate their "
          "fighters fire them at, wing, nose, drum and belt, each shot sounded once") {
    // The rates design/japan.md gives: the guard above holds only each gun's sheet rate. The
    // Ho-103's, Ho-5's and Type 3's second is through the propeller (est.), the Type 99 Mark 2's
    // belt-fed.
    struct Fired {
        const char* id;
        std::int32_t rpm;
    };
    constexpr Fired kFired[] = {
        {"type89", 850},   {"ho103", 900},    {"ho103", 675}, {"type3-13", 800}, {"type3-13", 600},
        {"type99-2", 480}, {"type99-2", 500}, {"ho5", 750},   {"ho5", 560},      {"ho3", 400}};
    GunSoundParams dry;
    dry.body = false;
    dry.drive_cdb = 0;
    dry.ceiling_cdb = 0;
    for (const Fired& f : kFired) {
        const std::string id = f.id;
        CAPTURE(id);
        CAPTURE(f.rpm);
        const GunTables t = build_gun_tables(shipped_spec(id), id, f.rpm);
        const std::array<GunSlotPlay, kMaxGunSlots> one{{{&t, GunMix::Close, f.rpm, 1}}};
        GunVoiceStats stats;
        const std::vector<std::int16_t> s =
            render_gun_voice(one, 1, id, kGunBurstSamples, kGunBurstSamples + kMaxGunTableSamples,
                             false, dry, &stats);
        const double rate = f.rpm / 60.0;
        const double pulse = shot_rate_hz(
            std::vector<std::int16_t>(s.begin() + kRate / 10, s.begin() + kGunBurstSamples),
            rate * 0.5, 60.0);
        CAPTURE(pulse);
        CHECK(std::abs(pulse / rate - 1.0) < 0.02);
        CHECK(stats.shots == stats.rounds);
        CHECK(stats.shots >= static_cast<std::int64_t>(rate * 1.5) - 1);
    }
}

TEST_CASE("Japan's guns are told apart by their figures (design/sound_guns.md, Japan's guns): each "
          "report between the guns its energy sits between") {
    const auto centre = [](const char* id) { return report_mhz_of(shipped_spec(id)); };
    // The Type 89 under the Vickers .303 it copies; the Ho-103 between the MG 131 and the Type 3,
    // the Navy's Browning just over the .50's.
    CHECK(centre("type89") < centre("vickers-303"));
    CHECK(centre("ho103") < centre("mg131"));
    CHECK(centre("type3-13") < centre("ho103"));
    CHECK(centre("type3-13") > centre("browning-50"));
    // The cannon: the Ho-5 beside the MG FF, then the Type 99 Mark 2, then the Ho-3 over the
    // Hispano.
    CHECK(centre("ho5") < centre("browning-50"));
    CHECK(centre("type99-2") < centre("ho5"));
    CHECK(centre("ho3") < centre("type99-2"));
    CHECK(centre("ho3") > centre("hispano-ii"));
    // The two that share a size and nearly a report, the Ho-5 and MG FF, by their actions: a
    // Browning's four events against a blowback's heavy bolt.
    std::array<GunEvent, kMaxGunEvents> e{};
    CHECK(gun_events(shipped_spec("ho5"), e) == 4);
    CHECK(gun_events(shipped_spec("mg-ff"), e) == 2);
}
