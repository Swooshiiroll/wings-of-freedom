#include "core/blast_model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <set>
#include <string>
#include <vector>

#include "core/bomb_model.hpp"
#include "core/hash.hpp"
#include "core/planes.hpp"
#include "core/sound_sheet.hpp"
#include "core/upgrades.hpp"
#include "core/weapons.hpp"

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

// The bank, built once for these tests.
const BlastTables& bank() {
    static const BlastTables t = build_blast_tables();
    return t;
}

Samples blast(int size, int variant) {
    const BlastTables::Sound* at = bank().find(size, variant);
    REQUIRE(at != nullptr);
    return {bank().at(*at), bank().at(*at) + at->length};
}

template <typename F> void each(F f) {
    for (int size = 0; size < kBlastSizes; ++size) {
        for (int v = 0; v < kBlastVariants; ++v) {
            CAPTURE(size);
            CAPTURE(v);
            f(size, v);
        }
    }
}

int peak(const Samples& s) {
    int top = 0;
    for (const std::int16_t v : s) {
        top = std::max(top, std::abs(static_cast<int>(v)));
    }
    return top;
}

double energy(const Samples& s, std::size_t from, std::size_t to) {
    double sum = 0.0;
    for (std::size_t i = from; i < std::min(to, s.size()); ++i) {
        sum += static_cast<double>(s[i]) * s[i];
    }
    return sum;
}

// The loudest 125 ms, dB: how loud it seems.
double loudest_db(const Samples& s) {
    constexpr std::size_t kWindow = kBlastRate / 8;
    double most = 1.0;
    for (std::size_t i = 0; i < s.size(); i += kWindow / 8) {
        most = std::max(most, energy(s, i, i + kWindow));
    }
    return 10.0 * std::log10(most / kWindow);
}

// How long until all but a hundredth of its energy has gone by, s.
double falls_20db(const Samples& s) {
    double left = energy(s, 0, s.size());
    const double until = left / 100.0;
    std::size_t i = 0;
    while (left > until) {
        left -= static_cast<double>(s[i]) * s[i];
        ++i;
    }
    return static_cast<double>(i) / kBlastRate;
}

// It with quiet before it, at the mixer's rate (each sample held for two, so the measures' Hz are
// right; what that adds is all over 12 kHz): the measures' frames would hide its start.
Samples led(const Samples& b) {
    Samples s(4096, 0);
    for (const std::int16_t v : b) {
        s.push_back(v);
        s.push_back(v);
    }
    return s;
}

} // namespace

TEST_CASE("The bombs' charges: listed by weight, each a believable share of its bomb, and the "
          "nearest one's for any other") {
    const std::span<const BombCharge> all = bomb_charges();
    REQUIRE(all.size() >= 20);
    for (std::size_t i = 0; i < all.size(); ++i) {
        CAPTURE(all[i].weight_lb);
        if (i > 0) {
            CHECK(all[i].weight_lb > all[i - 1].weight_lb);
        }
        const double share = all[i].tnt_g / (all[i].weight_lb * 453.592);
        CHECK(share > 0.08); // a thick-walled 10 kg or an armour-piercing bomb's, a tenth
        CHECK(share < 0.70);
        CHECK(bomb_charge_g(all[i].weight_lb) == all[i].tnt_g);
    }
    CHECK(bomb_charge_g(500.0f) == 110'000); // an AN-M64's, a British MC's and a GP's mean
    CHECK(bomb_charge_g(502.0f) == 110'000); // as a blast's radius rounds it
    CHECK(bomb_charge_g(520.0f) == doctest::Approx(114'400).epsilon(0.001)); // its share
    // Whatever a host sends, a believable bomb.
    CHECK(bomb_charge_g(-5.0f) > 0);
    CHECK(bomb_charge_g(0.0f) == bomb_charge_g(1.0f));
    CHECK(bomb_charge_g(1e30f) == bomb_charge_g(22'000.0f));
    CHECK(bomb_charge_g(std::numeric_limits<float>::quiet_NaN()) > 0);
}

TEST_CASE("Every bomb the roster drops gives a blast, by the weight its blast radius tells") {
    const WeaponParams w;
    std::set<float> weights;
    for (int plane = 0; plane < kPlaneTypes; ++plane) {
        const auto id = static_cast<PlaneId>(plane);
        const int steps = ladder_steps(id, FitPart::Bombs);
        for (int step = 0; step <= steps; ++step) {
            const PlaneType t = fitted_type(id, outfit_with(FitPart::Bombs, step));
            if (t.bombs <= 0) {
                continue;
            }
            CAPTURE(std::string(t.id));
            CAPTURE(t.bomb_lb);
            weights.insert(t.bomb_lb);
            // As a client hears it: from the radius alone, its own listed charge.
            const float told = bomb_weight_lb(blast_of(t.bomb_lb, w).radius_u, w.blast_radius_u);
            CHECK(told == doctest::Approx(t.bomb_lb).epsilon(0.005));
            const std::span<const BombCharge> all = bomb_charges();
            CHECK(std::any_of(all.begin(), all.end(), [&](const BombCharge& c) {
                return std::abs(c.weight_lb - t.bomb_lb) <= 0.01f * t.bomb_lb &&
                       c.tnt_g == bomb_charge_g(told);
            }));
            const BlastPlay play = blast_play(bomb_charge_g(told));
            for (int v = 0; v < kBlastVariants; ++v) {
                const BlastTables::Sound* s = bank().find(play.size, v);
                REQUIRE(s != nullptr);
                CHECK(s->length > 0);
            }
            // Read near its own size: never far off its table's pitch or loudness.
            CHECK(play.pitch > kBlastStep * 0.85f);
            CHECK(play.pitch < kBlastStep * 1.18f);
            CHECK(play.gain > 0.80f);
            CHECK(play.gain < 1.25f);
            CHECK(blast_seconds(play) > 0.5f);
            CHECK(blast_seconds(play) < 8.0f);
        }
    }
    CHECK(weights.size() >= 20);
}

TEST_CASE("The blast bank: eight sizes, four variants each, no bigger than it need be") {
    REQUIRE(bank().sounds.size() == static_cast<std::size_t>(kBlastSizes * kBlastVariants));
    std::size_t samples = 0;
    each([&](int size, int v) {
        const BlastTables::Sound* s = bank().find(size, v);
        REQUIRE(s != nullptr);
        CHECK(s->from == static_cast<std::int32_t>(samples));
        CHECK(s->length == blast_table_length(size));
        samples += static_cast<std::size_t>(s->length);
    });
    CHECK(bank().samples.size() == samples);
    CHECK(samples * sizeof(std::int16_t) < 5'000'000);
    CHECK(bank().find(kBlastSizes, 0) == nullptr);
    CHECK(bank().find(-1, 0) == nullptr);
    CHECK(bank().find(0, kBlastVariants) == nullptr);
    CHECK(BlastTables{}.find(0, 0) == nullptr);
    // One on its own is the bank's, whichever thread built it.
    CHECK(build_blast(3, 2) == blast(3, 2));
}

TEST_CASE("A blast's length goes by its charge's cube root, and it dies away as one does") {
    for (int size = 1; size < kBlastSizes; ++size) {
        CAPTURE(size);
        CHECK(blast_size_g(size) > blast_size_g(size - 1));
        CHECK(blast_table_length(size) > blast_table_length(size - 1));
    }
    // 0.1 s and then the cube root's: eight times the charge, twice as long.
    const auto seconds = [](int size) {
        return static_cast<double>(blast_table_length(size)) / kBlastRate - 0.1;
    };
    const double ratio = seconds(kBlastSizes - 1) / seconds(0);
    const double cube = std::cbrt(static_cast<double>(blast_size_g(kBlastSizes - 1)) /
                                  static_cast<double>(blast_size_g(0)));
    CHECK(ratio == doctest::Approx(cube).epsilon(0.02));
    each([&](int size, int v) {
        const Samples b = blast(size, v);
        const std::size_t third = b.size() / 3;
        const double first = energy(b, 0, third);
        const double middle = energy(b, third, 2 * third);
        const double last = energy(b, 2 * third, b.size());
        CHECK(first > 10.0 * middle);
        CHECK(middle > 3.0 * last);
        // Neither a pop nor a drone: a fifth of its table to two thirds.
        const double length = static_cast<double>(b.size()) / kBlastRate;
        CHECK(falls_20db(b) > 0.2 * length);
        CHECK(falls_20db(b) < 0.67 * length);
    });
}

TEST_CASE("Half the real spread in dB between sizes, by the guns' rule; none clips") {
    // The four variants' mean: each has its own character, and its loudest moment with it.
    const auto level = [](int size, std::int32_t spread) {
        double sum = 0.0;
        for (int v = 0; v < kBlastVariants; ++v) {
            sum += loudest_db(spread == kUnity / 2 ? blast(size, v) : build_blast(size, v, spread));
        }
        return sum / kBlastVariants;
    };
    double before = 0.0;
    for (int size = 0; size < kBlastSizes; ++size) {
        CAPTURE(size);
        const double now = level(size, kUnity / 2);
        CHECK(now > before);
        before = now;
    }
    // The real pressure goes as the cube root of the charge squared's square root: 20 log10 of
    // (W ratio)^(1/2) in all, of which half is kept.
    const double real = 10.0 * std::log10(static_cast<double>(blast_size_g(6)) / blast_size_g(2));
    CHECK(level(6, kUnity / 2) - level(2, kUnity / 2) == doctest::Approx(real / 2).epsilon(0.15));
    CHECK(level(6, 0) == doctest::Approx(level(2, 0)).epsilon(0.01)); // none kept: all as loud
    each([](int size, int v) { CHECK(peak(blast(size, v)) < 29'000); });
    // What each table's samples hold, told apart from the gain they're played at (blast_level).
    for (const std::int32_t spread : {0, kUnity / 4, kUnity / 2}) {
        CAPTURE(spread);
        CHECK(blast_level(4, spread) == doctest::Approx(1.0f)); // the 500 lb bomb's
        for (int size = 0; size < kBlastSizes; ++size) {
            CAPTURE(size);
            const double told = 20.0 * std::log10(static_cast<double>(blast_level(size, spread)));
            CHECK(std::abs(level(size, spread) - level(4, spread) - told) < 1.0);
        }
    }
    // Between two tables' charges: louder and lower the bigger it is.
    const BlastPlay small = blast_play(100'000);
    const BlastPlay large = blast_play(120'000);
    CHECK(small.size == large.size);
    CHECK(small.gain < large.gain);
    CHECK(small.pitch > large.pitch);
}

TEST_CASE("No clicks and no ticks: every blast rises from nothing and ends at nothing, steps no "
          "more than 90% of its peak at once, or 35% from 0.2 s on, and is dark over 6 kHz") {
    each([](int size, int v) {
        const Samples b = blast(size, v);
        CHECK(b.front() == 0);
        CHECK(b.back() == 0);
        const int top = peak(b);
        // Its very start, and the last 10 ms, near nothing.
        for (std::size_t i = 0; i < 4; ++i) {
            CHECK(std::abs(static_cast<int>(b[i])) < top / 4);
        }
        for (std::size_t i = b.size() - kBlastRate / 100; i < b.size(); ++i) {
            REQUIRE(std::abs(static_cast<int>(b[i])) < top / 50);
        }
        CHECK(biggest_step(b) <= 0.90);
        CHECK(biggest_step(b, kBlastRate / 5) <= 0.35);
        CHECK(band_share_db(led(b), 6000.0, 12'000.0) < -12.0);
    });
}

TEST_CASE("Dry and real, not a film's boom: no blast holds a note, and none of it is a glide") {
    each([](int size, int v) {
        const Samples b = led(blast(size, v));
        // As recorded explosions measure (2.5 to 5), a little more for the smallest, over in a few
        // frames.
        const double from = 4096.0 / kSampleRate + 0.02;
        CHECK(held_note_db(b, from) < 8.0);
        if (v == 0) {
            // It would tell: a note 26 dB under the blast's peak, held as it dies away.
            Samples ringing = b;
            const double high = peak(b) / 20.0;
            const double tau = static_cast<double>(b.size()) / 4.0;
            for (std::size_t i = 4096; i < b.size(); ++i) {
                const double t = static_cast<double>(i - 4096);
                const double note = high * std::exp(-t / tau) *
                                    std::sin(2.0 * 3.14159265358979 * 640.0 * t / kSampleRate);
                ringing[i] = static_cast<std::int16_t>(std::clamp(b[i] + note, -32768.0, 32767.0));
            }
            CHECK(held_note_db(ringing, from) > 11.0);
        }
        // The rumble's pitch neither slides down nor up as it rolls away: where its energy is
        // centred under 500 Hz stays within an octave from the first half to the second.
        const std::size_t half = 4096 + (b.size() - 4096) / 3;
        Samples early(b.begin(), b.begin() + static_cast<std::ptrdiff_t>(half));
        Samples late(4096, 0);
        late.insert(late.end(), b.begin() + static_cast<std::ptrdiff_t>(half), b.end());
        const double e = sound_numbers(early).centre_hz;
        const double l = sound_numbers(late).centre_hz;
        CHECK(l < 2.0 * e);
        CHECK(l > 0.25 * e);
    });
}

TEST_CASE("A bigger bomb is deeper, and its whump can still be heard on a small speaker") {
    const auto share = [](int size, double from, double to) {
        return band_share_db(led(blast(size, 0)), from, to);
    };
    CHECK(share(7, 0.0, 60.0) > share(4, 0.0, 60.0));
    CHECK(share(4, 0.0, 60.0) > share(0, 0.0, 60.0) + 6.0);
    for (int size = 0; size < kBlastSizes; ++size) {
        CAPTURE(size);
        CHECK(share(size, 60.0, 1000.0) > -2.0); // most of it where any speaker plays
    }
}

TEST_CASE("The four variants differ, so a stick of bombs is never one sound repeated") {
    for (int size = 0; size < kBlastSizes; ++size) {
        CAPTURE(size);
        std::array<double, kBlastVariants> falls{};
        for (int v = 0; v < kBlastVariants; ++v) {
            const Samples b = blast(size, v);
            falls[static_cast<std::size_t>(v)] = falls_20db(b);
            for (int w = 0; w < v; ++w) {
                CHECK(b != blast(size, w));
            }
        }
        // The sharp one is over sooner than the rolling one.
        CHECK(falls[2] < falls[3]);
    }
    CHECK(build_blast(4, 9) == build_blast(4, kBlastVariants - 1)); // past the last, the last
}

TEST_CASE("The blasts are the same samples on every compiler (golden hashes)") {
    // Every one: each size's four variants. The owner approved them (#409, decided 16).
    constexpr std::array<std::array<std::uint64_t, kBlastVariants>, kBlastSizes> kGolden{{
        {0x427a8244a1d560d2ull, 0x04f010efacc7be13ull, 0x5d23198a29ead9d3ull,
         0xf23e0aab49909a8eull},
        {0xda3734360f1e84fdull, 0x876853d649db7d6cull, 0x700fb6ed9f983fb5ull,
         0x1380c4771365f7aeull},
        {0x3f1143880817dec8ull, 0xeab8970b7f17e8beull, 0x4856f29f2a654fbaull,
         0xe8c32ee2343e26d6ull},
        {0xd66c64f08f270ce9ull, 0xb38d5b219b34cbf0ull, 0xa0dd9a75771ced16ull,
         0xd190c600b43f490bull},
        {0x314eb4cef477d2c8ull, 0xceac64ff6596d5d8ull, 0xe9750a4511643421ull,
         0x823f7957f433a442ull},
        {0x3e5baf4deff3b96dull, 0x048c2b1fafc95cdfull, 0x9a9a0bb72899af48ull,
         0x9bec6595ef4d6d72ull},
        {0x369041cbb270bd29ull, 0x11571bde978af3a9ull, 0x04258bfd17bce849ull,
         0xa30ec8d65991e348ull},
        {0x4c30ca1b22add46full, 0xc2d1d74fbd8c9e5dull, 0xd2617b95172a71b6ull,
         0xa15532577ae316deull},
    }};
    each([&](int size, int v) {
        CHECK(hash_samples(blast(size, v)) ==
              kGolden[static_cast<std::size_t>(size)][static_cast<std::size_t>(v)]);
    });
}
