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

} // namespace

TEST_CASE("The hit bank: nine calibres on five surfaces, three variants each, every one there") {
    CHECK(bank().sounds.size() == 135);
    std::size_t samples = 0;
    each([&](Calibre c, HitSurface s, int v) {
        const Samples h = hit(c, s, v);
        CHECK(static_cast<int>(h.size()) == hit_table_ms(c, s) * 48);
        CHECK(peak(h) > 2500);
        samples += h.size();
        // Each on its own is the bank's.
        if (v == 1) {
            CHECK(h == build_hit(c, s, v));
        }
    });
    CHECK(samples == bank().samples.size());
    CHECK(samples * 2 < 6'000'000); // bytes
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
        // Its variants' own 0, +0.7 and -0.7 dB on top.
        constexpr std::array<double, kHitVariants> kTrim{0.0, 0.7, -0.7};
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

TEST_CASE("No clicks (decided 45): every hit rises from nothing over 0.4 ms x s, and dies away "
          "before its table ends") {
    each([&](Calibre c, HitSurface s, int v) {
        const Samples h = hit(c, s, v);
        const int top = peak(h);
        CHECK(h.front() == 0);
        CHECK(h.back() == 0);
        // Under twice a smooth step to its peak all the way up (0.4 ms on a rifle round, 2.9 on
        // the 57 mm): what a sound begun at full height is far over from its first sample.
        const double up = 0.0004 * 48000.0 * std::cbrt(hit_round(c).blow_j() / 3000.0);
        bool smooth = true;
        for (int i = 0; i < static_cast<int>(up); ++i) {
            const double w = i / up;
            smooth = smooth && std::abs(static_cast<double>(h[static_cast<std::size_t>(i)])) <=
                                   2.0 * top * (3.0 * w * w - 2.0 * w * w * w) + 1.0;
        }
        CHECK(smooth);
        // Nothing cut short: where the table's last eighth begins to fade, it's 38 dB down.
        const std::size_t fade = h.size() - h.size() / 8;
        int late = 0;
        for (std::size_t i = fade; i < h.size(); ++i) {
            late = std::max(late, std::abs(static_cast<int>(h[i])));
        }
        CHECK(late < top / 80 + 2);
    });
}

TEST_CASE("Body, not plinks (decided 26): a hit on a skin has its panel's thud, and its ring is "
          "quieter than its impact") {
    for (const HitSurface s : {HitSurface::Fabric, HitSurface::Metal, HitSurface::Wood}) {
        for (int c = 0; c < kCalibres; ++c) {
            CAPTURE(surface_word(s));
            CAPTURE(calibre_word(static_cast<Calibre>(c)));
            const Samples h = hit(static_cast<Calibre>(c), s, 0);
            // (quiet before it: the frames' windows would hide its start)
            Samples led(4096, 0);
            led.insert(led.end(), h.begin(), h.end());
            CHECK(band_share_db(led, 20.0, 800.0) > -6.0); // a quarter of its power and more
            CHECK(band_share_db(led, 20.0, 200.0) > -13.0);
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

TEST_CASE("Each surface answers its own way: metal rings where fabric rips, an engine duller, "
          "armour's ping at 2-4 kHz the longest, wood dry") {
    for (int ci = 0; ci < kCalibres; ++ci) {
        const auto c = static_cast<Calibre>(ci);
        CAPTURE(calibre_word(c));
        for (int v = 0; v < kHitVariants; ++v) {
            CAPTURE(v);
            CHECK(ringing(hit(c, HitSurface::Metal, v), 0.01).db >
                  ringing(hit(c, HitSurface::Fabric, v), 0.01).db + 1.0);
            const Ringing ping = ringing(hit(c, HitSurface::Armour, v), 0.05);
            CHECK(ping.hz > 2000.0);
            CHECK(ping.hz < 4000.0);
        }
        CHECK(sound_numbers(hit(c, HitSurface::Engine, 0)).centre_hz <
              sound_numbers(hit(c, HitSurface::Armour, 0)).centre_hz);
        CHECK(hit_table_ms(c, HitSurface::Armour) > hit_table_ms(c, HitSurface::Metal));
        CHECK(hit_table_ms(c, HitSurface::Engine) < hit_table_ms(c, HitSurface::Metal));
        CHECK(hit_table_ms(c, HitSurface::Wood) < hit_table_ms(c, HitSurface::Metal) + 50);
    }
}

TEST_CASE("The three variants differ, so a burst is never one sound repeated") {
    for (int c = 0; c < kCalibres; ++c) {
        for (int s = 0; s < kHitSurfaces; ++s) {
            const auto calibre = static_cast<Calibre>(c);
            const auto surface = static_cast<HitSurface>(s);
            CHECK(hit(calibre, surface, 0) != hit(calibre, surface, 1));
            CHECK(hit(calibre, surface, 1) != hit(calibre, surface, 2));
            CHECK(hit(calibre, surface, 2) != hit(calibre, surface, 0));
        }
    }
    // Their pitch, +-6%: a plate's ping (one mode the strongest in each, 2,500-3,750 Hz over the
    // first's) moves with it.
    CHECK(build_hit(Calibre::Rifle, HitSurface::Metal, 7) ==
          build_hit(Calibre::Rifle, HitSurface::Metal, 2)); // past the last, the last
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
    // One of each surface: a 20 mm, its burst and its fragments with it; and the 57 mm's crash.
    struct Golden {
        Calibre calibre;
        HitSurface surface;
        std::uint64_t hash;
    };
    constexpr std::array<Golden, 7> kGolden{{
        {Calibre::Cannon20, HitSurface::Fabric, 0x35395877da54790ull},
        {Calibre::Cannon20, HitSurface::Metal, 0x17d418f1ed3223a6ull},
        {Calibre::Cannon20, HitSurface::Engine, 0xf9120233f7276134ull},
        {Calibre::Cannon20, HitSurface::Armour, 0x18b1c14153d9be06ull},
        {Calibre::Cannon20, HitSurface::Wood, 0xaf9177a3f0e195a3ull},
        {Calibre::Rifle, HitSurface::Metal, 0x16da2b809c431fa6ull},
        {Calibre::Cannon57, HitSurface::Metal, 0x3c2796511d0137fcull},
    }};
    for (const Golden& g : kGolden) {
        CAPTURE(calibre_word(g.calibre));
        CAPTURE(surface_word(g.surface));
        CHECK(hash_samples(hit(g.calibre, g.surface, 0)) == g.hash);
    }
}
