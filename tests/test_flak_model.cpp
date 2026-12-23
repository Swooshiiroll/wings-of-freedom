#include "core/flak_model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "core/blast_model.hpp"
#include "core/flak.hpp"
#include "core/hash.hpp"
#include "core/sound_sheet.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using Samples = std::vector<std::int16_t>;

const FlakTables& bank() {
    static const FlakTables t = build_flak_tables();
    return t;
}

Samples of(bool burst, int shell, int variant) {
    const FlakTables::Sound* s = burst ? bank().burst(shell, variant) : bank().fire(shell, variant);
    REQUIRE(s != nullptr);
    return {bank().at(*s), bank().at(*s) + s->length};
}

template <typename F> void each(F f) {
    for (const bool burst : {true, false}) {
        for (int shell = 0; shell < kFlakShells; ++shell) {
            for (int v = 0; v < (burst ? kBurstVariants : kFlakFireVariants); ++v) {
                CAPTURE(burst);
                CAPTURE(shell);
                CAPTURE(v);
                f(burst, shell, v);
            }
        }
    }
}

double loudest_db(const Samples& s) {
    constexpr std::size_t kWindow = kBlastRate / 8;
    double most = 1.0;
    for (std::size_t i = 0; i + kWindow <= s.size(); i += kWindow / 8) {
        double sum = 0.0;
        for (std::size_t n = i; n < i + kWindow; ++n) {
            sum += static_cast<double>(s[n]) * s[n];
        }
        most = std::max(most, sum / kWindow);
    }
    return 10.0 * std::log10(most / (32768.0 * 32768.0));
}

// At the mixer's rate, each sample held for two, with quiet before it, as the measures want it.
Samples led(const Samples& b) {
    Samples s(4096, 0);
    for (const std::int16_t v : b) {
        s.push_back(v);
        s.push_back(v);
    }
    return s;
}

} // namespace

TEST_CASE(
    "Every nation's heavy gun has its shell, by whose gun it is as the flak's own table has it") {
    for (int n = 0; n <= static_cast<int>(Nation::USSR); ++n) {
        const auto nation = static_cast<Nation>(n);
        CAPTURE(n);
        const int shell = flak_shell_of(nation);
        CHECK(shell >= 0);
        CHECK(shell < kFlakShells);
        // Two nations share a shell's sound only if they share the gun.
        for (int m = 0; m <= static_cast<int>(Nation::USSR); ++m) {
            const auto other = static_cast<Nation>(m);
            CHECK((flak_shell_of(other) == shell) ==
                  (&flak_stats(other, FlakKind::Heavy) == &flak_stats(nation, FlakKind::Heavy)));
        }
    }
    CHECK(flak_shell(flak_shell_of(Nation::Germany)).calibre_um == 88'000);
    CHECK(flak_shell(flak_shell_of(Nation::Japan)).calibre_um == 75'000);
    // Its explosive a twelfth to a tenth of it or so, as a high-explosive shell's is.
    for (int s = 0; s < kFlakShells; ++s) {
        const FlakShellSpec& spec = flak_shell(s);
        CHECK(spec.burst_g * 20 > spec.shell_g);
        CHECK(spec.burst_g * 9 < spec.shell_g);
    }
    // 9.2 kg at 820 m/s is 3.1 MJ, 739 g of TNT's; the UK's 3-inch the slowest.
    CHECK(flak_muzzle_g(flak_shell(1)) == 739);
    CHECK(flak_muzzle_g(flak_shell(2)) < flak_muzzle_g(flak_shell(0)));
    // Past either end: held.
    CHECK(&flak_shell(-1) == &flak_shell(0));
    CHECK(&flak_shell(99) == &flak_shell(kFlakShells - 1));
}

TEST_CASE(
    "The flak bank: every burst and every gun's fire, half a second or so each, under a megabyte") {
    REQUIRE(bank().sounds.size() ==
            static_cast<std::size_t>(kFlakShells * (kBurstVariants + kFlakFireVariants)));
    std::size_t samples = 0;
    each([&](bool burst, int shell, int v) {
        const FlakTables::Sound* s = burst ? bank().burst(shell, v) : bank().fire(shell, v);
        REQUIRE(s != nullptr);
        CHECK(s->from == static_cast<std::int32_t>(samples));
        CHECK(s->length == (burst ? flak_burst_length(shell) : flak_fire_length(shell)));
        CHECK(s->length > kBlastRate * 45 / 100);
        CHECK(s->length < kBlastRate * 65 / 100);
        samples += static_cast<std::size_t>(s->length);
        // One on its own is the bank's, whichever thread built it.
        if (v == 1) {
            CHECK((burst ? build_flak_burst(shell, v) : build_flak_fire(shell, v)) ==
                  of(burst, shell, v));
        }
    });
    CHECK(bank().samples.size() == samples);
    CHECK(samples * sizeof(std::int16_t) < 1'000'000);
    CHECK(bank().burst(kFlakShells, 0) == nullptr);
    CHECK(bank().burst(0, kBurstVariants) == nullptr);
    CHECK(bank().burst(-1, 0) == nullptr);
    CHECK(bank().fire(0, kFlakFireVariants) == nullptr);
    CHECK(bank().fire(0, -1) == nullptr);
    CHECK(FlakTables{}.burst(0, 0) == nullptr);
}

TEST_CASE(
    "A burst is shorter than the smallest bomb's blast, and the bigger the shell the longer and "
    "louder") {
    CHECK(flak_burst_length(1) < blast_table_length(0));
    CHECK(flak_burst_length(1) > flak_burst_length(2));
    CHECK(flak_burst_length(2) > flak_burst_length(0));
    CHECK(flak_burst_level(1) == 1.0f);
    CHECK(flak_burst_level(2) < 1.0f);
    CHECK(flak_burst_level(3) < flak_burst_level(2));
    CHECK(flak_burst_level(3, 0) == 1.0f); // no spread, no difference
    CHECK(flak_fire_level(1) == 1.0f);
    CHECK(flak_fire_level(2) < flak_fire_level(3));
    // What each is told to be is what it is, against a 500 lb bomb's blast (-16 dBFS).
    each([](bool burst, int shell, int v) {
        const double told = 20.0 * std::log10(static_cast<double>(burst ? flak_burst_level(shell)
                                                                        : flak_fire_level(shell))) -
                            16.0;
        CHECK(std::abs(loudest_db(of(burst, shell, v)) - told) < 0.7);
    });
}

TEST_CASE("No burst and no gun clicks, ticks or cuts off") {
    each([](bool burst, int shell, int v) {
        const Samples s = of(burst, shell, v);
        int peak = 0;
        for (const std::int16_t x : s) {
            peak = std::max(peak, std::abs(static_cast<int>(x)));
        }
        CHECK(peak < 32'000); // under full scale
        CHECK(std::abs(static_cast<int>(s.front())) < peak / 20);
        CHECK(s.back() == 0);
        // The hits' and the blasts' limits (#408 decided 45 and 47), and nothing much over 6 kHz.
        CHECK(biggest_step(s) < 0.80);
        CHECK(biggest_step(s, kBlastRate / 5) < 0.35);
        CHECK(band_share_db(led(s), 6000.0, 24'001.0) < -12.0);
    });
}

TEST_CASE("A burst is a hard bang with a whump behind it; its gun's fire only a dull thud") {
    for (int shell = 0; shell < kFlakShells; ++shell) {
        CAPTURE(shell);
        for (int v = 0; v < kBurstVariants; ++v) {
            CAPTURE(v);
            const Samples s = led(of(true, shell, v));
            CHECK(band_share_db(s, 1000.0, 6000.0) > -12.0); // the bang
            CHECK(band_share_db(s, 60.0, 250.0) > -9.0);     // the whump
            CHECK(band_share_db(s, 20.0, 60.0) < -10.0);     // no bomb's depth
        }
        for (int v = 0; v < kFlakFireVariants; ++v) {
            CAPTURE(v);
            const Samples s = led(of(false, shell, v));
            CHECK(band_share_db(s, 60.0, 250.0) > -4.0);
            CHECK(band_share_db(s, 1000.0, 24'001.0) < -30.0);
        }
        // No note in it: the same line would stand out in all of them together.
        for (const bool burst : {true, false}) {
            Samples all;
            for (int v = 0; v < (burst ? kBurstVariants : kFlakFireVariants); ++v) {
                const Samples s = led(of(burst, shell, v));
                all.insert(all.end(), s.begin() + 4096 + 960, s.end());
            }
            CHECK(held_note_db(all, 0.0) < 8.0);
        }
    }
}

TEST_CASE("The flak is the same samples on every compiler (golden hashes)") {
    constexpr std::array<std::uint64_t, 2 * kFlakShells> kGolden{
        3630320546673576150ull,  12901461140871507936ull, 5785209463820055468ull,
        2608038318104443415ull,  7999937584295726086ull,  18086934356484239322ull,
        17921970985264717223ull, 3332595058657518332ull};
    std::size_t at = 0;
    for (const bool burst : {true, false}) {
        for (int shell = 0; shell < kFlakShells; ++shell) {
            Fnv1a h;
            for (int v = 0; v < (burst ? kBurstVariants : kFlakFireVariants); ++v) {
                for (const std::int16_t x : of(burst, shell, v)) {
                    const auto u = static_cast<std::uint16_t>(x);
                    h.add_byte(static_cast<std::uint8_t>(u & 0xffu));
                    h.add_byte(static_cast<std::uint8_t>(u >> 8u));
                }
            }
            CAPTURE(burst);
            CAPTURE(shell);
            CHECK(h.value() == kGolden[at++]);
        }
    }
}
