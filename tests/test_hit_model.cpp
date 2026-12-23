#include "core/hit_model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/gun_spec.hpp"
#include "core/hash.hpp"
#include "core/sound_sheet.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using Samples = std::vector<std::int16_t>;

std::uint64_t hash_samples(const Samples& samples) {
    Fnv1a h;
    for (const std::int16_t s : samples) {
        const auto u = static_cast<std::uint16_t>(s);
        h.add_byte(static_cast<std::uint8_t>(u & 0xffu));
        h.add_byte(static_cast<std::uint8_t>(u >> 8u));
    }
    return h.value();
}

double energy(const Samples& s) {
    double sum = 0.0;
    for (const std::int16_t v : s) {
        sum += static_cast<double>(v) * v;
    }
    return sum;
}

int peak(const Samples& s) {
    int top = 0;
    for (const std::int16_t v : s) {
        top = std::max(top, std::abs(static_cast<int>(v)));
    }
    return top;
}

// The bank, built once for these tests.
const HitTables& bank() {
    static const HitTables t = build_hit_tables();
    return t;
}

Samples hit(Calibre c, HitSurface s, int v) {
    const HitTables::Sound* at = bank().find(static_cast<int>(c), static_cast<int>(s), v);
    REQUIRE(at != nullptr);
    return {bank().at(*at), bank().at(*at) + at->length};
}

// Every hit there is.
template <typename F> void each(F f) {
    for (int c = 0; c < kCalibres; ++c) {
        for (int s = 0; s < kHitSurfaces; ++s) {
            for (int v = 0; v < kHitVariants; ++v) {
                CAPTURE(calibre_word(static_cast<Calibre>(c)));
                CAPTURE(surface_word(static_cast<HitSurface>(s)));
                CAPTURE(v);
                f(static_cast<Calibre>(c), static_cast<HitSurface>(s), v);
            }
        }
    }
}

// It with quiet before it: the measures' frames would hide its start in their windows.
Samples led(const Samples& h) {
    Samples s(4096, 0);
    s.insert(s.end(), h.begin(), h.end());
    return s;
}

double centre_hz(const Samples& h) {
    return sound_numbers(led(h)).centre_hz;
}

// A cannon's: a shell or solid shot.
bool shell(Calibre c) {
    return c != Calibre::Rifle && c != Calibre::Heavy;
}

// How long until it has fallen 40 dB under its loudest 5 ms, ms.
double fallen_ms(const Samples& h) {
    constexpr std::size_t kBlock = 240;
    std::vector<double> power;
    for (std::size_t i = 0; i + kBlock <= h.size(); i += kBlock) {
        const auto from = h.begin() + static_cast<std::ptrdiff_t>(i);
        power.push_back(energy(Samples(from, from + static_cast<std::ptrdiff_t>(kBlock))));
    }
    const double floor = *std::max_element(power.begin(), power.end()) / 1e4;
    std::size_t last = 0;
    for (std::size_t i = 0; i < power.size(); ++i) {
        last = power[i] > floor ? i : last;
    }
    return static_cast<double>(last + 1) * 5.0;
}

// The middle one of a kind's five hits, by `what`.
template <typename F> double middle(Calibre c, HitSurface s, F what) {
    std::array<double, kHitVariants> all{};
    for (int v = 0; v < kHitVariants; ++v) {
        all[static_cast<std::size_t>(v)] = what(hit(c, s, v));
    }
    std::sort(all.begin(), all.end());
    return all[all.size() / 2];
}

} // namespace

TEST_CASE("The hit bank: nine calibres on five surfaces, five variants each, every one there") {
    CHECK(bank().sounds.size() == 225);
    std::size_t samples = 0;
    each([&](Calibre c, HitSurface s, int v) {
        const Samples h = hit(c, s, v);
        CHECK(static_cast<int>(h.size()) == hit_table_ms(c, s) * 48);
        CHECK(peak(h) > 2000);
        samples += h.size();
        // Each on its own is the bank's, though the bank builds each calibre on a thread of its
        // own.
        if (v == 1 || v == 4) {
            CHECK(h == build_hit(c, s, v));
        }
    });
    CHECK(samples == bank().samples.size());
    CHECK(samples * 2 < 6'000'000); // bytes: 5,966,400
    // Nothing past the ends: the audio thread asks with what the main thread sent.
    CHECK(bank().find(-1, 0, 0) == nullptr);
    CHECK(bank().find(kCalibres, 0, 0) == nullptr);
    CHECK(bank().find(0, kHitSurfaces, 0) == nullptr);
    CHECK(bank().find(0, 0, kHitVariants) == nullptr);
    CHECK(HitTables{}.find(0, 0, 0) == nullptr);
}

TEST_CASE("The rounds' energies are the spec's: the blow's half m v^2, and the explosive's") {
    CHECK(hit_round(Calibre::Rifle).blow_j() == doctest::Approx(3119).epsilon(0.001));
    CHECK(hit_round(Calibre::Heavy).blow_j() == 12'800);
    CHECK(hit_round(Calibre::Cannon20).blow_j() == 38'400);
    CHECK(hit_round(Calibre::Cannon57).blow_j() == doctest::Approx(1'137'800).epsilon(0.001));
    // The machine guns' and the two solid shots don't burst; the MK 108's mine shell most of all.
    for (const Calibre c : {Calibre::Rifle, Calibre::Heavy, Calibre::Cannon40, Calibre::Cannon57}) {
        CHECK(hit_round(c).burst_j() == 0);
    }
    CHECK(hit_round(Calibre::Cannon30).burst_j() == 85 * 4184);
    CHECK(hit_round(Calibre::Cannon30).burst_j() > hit_round(Calibre::Cannon37).burst_j());
    CHECK(hit_round(Calibre::Cannon40).solid);
    CHECK(hit_round(Calibre::Cannon57).solid);
    CHECK_FALSE(hit_round(Calibre::Cannon37).solid);
}

TEST_CASE("A hit's level is its energy's, at half its spread in dB, over a rifle round's; none "
          "clips") {
    each([&](Calibre c, HitSurface s, int v) {
        const double ratio =
            static_cast<double>(hit_round(c).energy_j()) / hit_round(Calibre::Rifle).energy_j();
        const double level = 10.0 * std::log10(energy(hit(c, s, v)) / 480.0 / (1680.0 * 1680.0));
        // Its variants' own on top: the plain one's none, the heavier ones up, the lighter down.
        constexpr std::array<double, kHitVariants> kTrim{0.0, 2.1, -2.3, 1.1, -1.2};
        CHECK(level - 5.0 * std::log10(ratio) ==
              doctest::Approx(kTrim[static_cast<std::size_t>(v)]).epsilon(0.05));
        CHECK(peak(hit(c, s, v)) < 20'000);
    });
    // The spread's its own: none at 0, twice as wide at 1.
    const auto over = [](std::int32_t spread) {
        return 10.0 * std::log10(energy(build_hit(Calibre::Cannon57, HitSurface::Wood, 0, spread)) /
                                 energy(build_hit(Calibre::Rifle, HitSurface::Wood, 0, spread)));
    };
    CHECK(std::abs(over(0)) < 0.05);
    CHECK(over(kUnity * 3 / 4) - over(kUnity / 4) ==
          doctest::Approx(12.8).epsilon(0.03)); // (half of 10 log10 of 365)
}

TEST_CASE("No clicks (decided 45): every hit rises from nothing over 0.6 ms x s, and dies away "
          "before its table ends") {
    each([&](Calibre c, HitSurface s, int v) {
        const Samples h = hit(c, s, v);
        const int top = peak(h);
        CHECK(h.front() == 0);
        CHECK(h.back() == 0);
        // Under twice a smooth step to its peak all the way up (0.6 ms on a rifle round, 4.3 on
        // the 57 mm): what a sound begun at full height is far over from its first sample.
        const double up = 0.0006 * 48000.0 * std::cbrt(hit_round(c).blow_j() / 3000.0);
        bool smooth = true;
        for (int i = 0; i < static_cast<int>(up); ++i) {
            const double w = i / up;
            smooth = smooth && std::abs(static_cast<double>(h[static_cast<std::size_t>(i)])) <=
                                   2.0 * top * (3.0 * w * w - 2.0 * w * w * w) + 1.0;
        }
        CHECK(smooth);
        // Nothing cut short: where the table's last eighth begins to fade, it's 35 dB down.
        const std::size_t fade = h.size() - h.size() / 8;
        int late = 0;
        for (std::size_t i = fade; i < h.size(); ++i) {
            late = std::max(late, std::abs(static_cast<int>(h[i])));
        }
        CHECK(late < top / 56 + 2);
    });
}

TEST_CASE(
    "No ticks (decided 47): no hit steps more than 90% of its peak from one sample to the next, "
    "or 35% from 30 ms on, and over 6 kHz it's 12 dB and more under the whole") {
    constexpr std::size_t kLate = 1440;
    each([&](Calibre c, HitSurface s, int v) {
        const Samples h = hit(c, s, v);
        CHECK(biggest_step(h) <= 0.90);
        CHECK(biggest_step(h, kLate) <= 0.35);
        CHECK(band_share_db(led(h), 6000.0, 24'001.0) <= -12.0);
    });
    // A lone late tick is caught, though it's well under the hit's own steps: half its peak high,
    // 60 ms in, where the hit has died away.
    Samples ticks = hit(Calibre::Rifle, HitSurface::Metal, 0);
    ticks[2880] = static_cast<std::int16_t>(ticks[2880] + peak(ticks) / 2);
    CHECK(biggest_step(ticks) <= 0.90);
    CHECK(band_share_db(led(ticks), 6000.0, 24'001.0) <= -12.0);
    CHECK(biggest_step(ticks, kLate) > 0.35);
}

TEST_CASE("Body, not plinks (decided 26): a hit on a skin has its panel's thud, and its ring is "
          "quieter than its impact") {
    for (const HitSurface s : {HitSurface::Fabric, HitSurface::Metal, HitSurface::Wood}) {
        for (int c = 0; c < kCalibres; ++c) {
            CAPTURE(surface_word(s));
            CAPTURE(calibre_word(static_cast<Calibre>(c)));
            const Samples h = hit(static_cast<Calibre>(c), s, 0);
            CHECK(band_share_db(led(h), 20.0, 800.0) > -6.0); // a quarter of its power and more
            CHECK(band_share_db(led(h), 20.0, 200.0) > -13.0);
            // Its first 10 ms stand over everything from 30 ms on.
            const auto loudest = [&h](std::size_t from, std::size_t to) {
                int top = 0;
                for (std::size_t i = from; i < std::min(to, h.size()); ++i) {
                    top = std::max(top, std::abs(static_cast<int>(h[i])));
                }
                return top;
            };
            CHECK(loudest(0, 480) > loudest(1440, h.size()));
        }
    }
}

TEST_CASE("Dry and real, not a cartoon's clang (decided 47): a plate's energy isn't in a few clean "
          "notes, and nothing on it chimes") {
    for (int ci = 0; ci < kCalibres; ++ci) {
        const auto c = static_cast<Calibre>(ci);
        CAPTURE(calibre_word(c));
        const auto lines = [c](HitSurface s) {
            return middle(c, s, [](const Samples& h) { return lines_share(h, 0.01); });
        };
        // Under half of what's over 300 Hz in five lines on metal, where five clean modes held 89%
        // and recordings of struck sheet hold 16-41%; armour's trace of ring lets it have more.
        CHECK(lines(HitSurface::Metal) <= 0.50);
        if (c != Calibre::Cannon30) { // (the mine shell's own boom leads there, not the plate)
            CHECK(lines(HitSurface::Armour) <= 0.65);
        }
        if (!hit_round(c).solid && c != Calibre::Cannon30) {
            CHECK(middle(c, HitSurface::Armour, fallen_ms) < 150.0); // it chimed for 300 and more
        }
    }
}

TEST_CASE("Each surface answers its own way: of the five an engine is the dullest and armour the "
          "brightest (but for the mine shell, all boom), a bullet snaps through fabric where metal "
          "rings on, and wood is dry") {
    for (int ci = 0; ci < kCalibres; ++ci) {
        const auto c = static_cast<Calibre>(ci);
        CAPTURE(calibre_word(c));
        const auto centre = [c](HitSurface s) { return middle(c, s, centre_hz); };
        const auto lasts = [c](HitSurface s) { return middle(c, s, fallen_ms); };
        for (const HitSurface s : {HitSurface::Fabric, HitSurface::Metal, HitSurface::Wood}) {
            CAPTURE(surface_word(s));
            CHECK(centre(HitSurface::Engine) < centre(s));
            if (c != Calibre::Cannon30) {
                CHECK(centre(s) < centre(HitSurface::Armour));
            }
        }
        CHECK(centre(HitSurface::Engine) < centre(HitSurface::Armour));
        if (!shell(c)) {
            CHECK(lasts(HitSurface::Fabric) < lasts(HitSurface::Metal) / 2.0);
        }
        if (!hit_round(c).solid) { // (its crash lasts as long on anything)
            CHECK(lasts(HitSurface::Wood) < lasts(HitSurface::Metal));
        }
    }
}

TEST_CASE("The five variants differ, so a burst is never one sound repeated") {
    for (int c = 0; c < kCalibres; ++c) {
        for (int s = 0; s < kHitSurfaces; ++s) {
            CAPTURE(calibre_word(static_cast<Calibre>(c)));
            CAPTURE(surface_word(static_cast<HitSurface>(s)));
            std::array<double, kHitVariants> centre{};
            for (int v = 0; v < kHitVariants; ++v) {
                const Samples h = hit(static_cast<Calibre>(c), static_cast<HitSurface>(s), v);
                centre[static_cast<std::size_t>(v)] = centre_hz(h);
                for (int w = 0; w < v; ++w) {
                    CHECK(h != hit(static_cast<Calibre>(c), static_cast<HitSurface>(s), w));
                }
            }
            // The second, heavier, is duller than the plain one, and the brightest and dullest of
            // the five are well apart.
            CHECK(centre[1] < centre[0]);
            const auto [dull, bright] = std::minmax_element(centre.begin(), centre.end());
            CHECK(*bright > 1.25 * *dull);
        }
    }
    CHECK(build_hit(Calibre::Rifle, HitSurface::Metal, 7) ==
          build_hit(Calibre::Rifle, HitSurface::Metal, 4)); // past the last, the last
}

TEST_CASE("The words for the surfaces, there and back") {
    for (int s = 0; s < kHitSurfaces; ++s) {
        HitSurface back = HitSurface::Fabric;
        CHECK(parse_surface(surface_word(static_cast<HitSurface>(s)), back));
        CHECK(back == static_cast<HitSurface>(s));
    }
    HitSurface left = HitSurface::Wood;
    CHECK_FALSE(parse_surface("glass", left));
    CHECK_FALSE(parse_surface("", left));
    CHECK(left == HitSurface::Wood);
}

TEST_CASE("The hits are the same samples on every compiler (golden hashes)") {
    // One of each surface: a 20 mm, its burst and its fragments with it; a bullet's; and the 57
    // mm's crash. All seven changed with decided 47: every hit was made anew, dry and real, where
    // the owner heard the first ones as cartoonish.
    struct Golden {
        Calibre calibre;
        HitSurface surface;
        std::uint64_t hash;
    };
    constexpr std::array<Golden, 7> kGolden{{
        {Calibre::Cannon20, HitSurface::Fabric, 0x12d91e4afec8f331ull},
        {Calibre::Cannon20, HitSurface::Metal, 0xdf4c102783a19d43ull},
        {Calibre::Cannon20, HitSurface::Engine, 0x561a00dd722f439ull},
        {Calibre::Cannon20, HitSurface::Armour, 0x98aefda25a6f0a43ull},
        {Calibre::Cannon20, HitSurface::Wood, 0xd310556f8adc5515ull},
        {Calibre::Rifle, HitSurface::Metal, 0x78686396bd14fbd3ull},
        {Calibre::Cannon57, HitSurface::Metal, 0x724e612ac934c531ull},
    }};
    for (const Golden& g : kGolden) {
        CAPTURE(calibre_word(g.calibre));
        CAPTURE(surface_word(g.surface));
        CHECK(hash_samples(hit(g.calibre, g.surface, 0)) == g.hash);
    }
}
