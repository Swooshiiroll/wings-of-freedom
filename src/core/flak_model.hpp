#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "core/planes.hpp"
#include "core/sound_recipe.hpp"

namespace wof {

// The flak model (#409 step 3; design/sound_blasts.md, Flak): what a heavy flak shell sounds like
// as it bursts, and its gun as it fires, built at load from the same parts as the bombs' blasts
// (core/blast_parts.hpp) and played by core/blast_listen.
//
// A burst, by its shell's real charge and calibre, all of it noise, dry, in the air: no earth, and
// nothing coming back off the ground:
//   the bang     the shock wave and the steel case torn open by it: hard, broad and gone in some
//                hundredths of a second. The air takes it away first (blast_air), so close ones
//                crack and far ones only thud. A bigger calibre's case is thicker: a little duller;
//   the whump    behind it: a push of pressure and the roar round it, at the blasts' own pitch for
//                its charge (161 to 187 Hz) and well under it;
//   the tail     the last of the roar, smooth and short.
// It's as long as a bomb's by the same rule, 0.50 to 0.62 s.
//
// Its gun's own fire, from the ground: a dull thud, by the energy its shell leaves with (its weight
// and muzzle velocity), nothing over 700 Hz.
//
// kBurstVariants bursts and kFlakFireVariants thuds of each gun, each with its own noise. None
// clicks, ticks or rings (the blasts' limits, core/blast_model.hpp). Integer maths only
// (tests/test_flak_model.cpp pins them with golden hashes). The levels are est., set by ear.

// A heavy gun's shell (design/sound_blasts.md, The flak shells): its calibre, its explosive as TNT,
// its weight and how fast it leaves the gun.
struct FlakShellSpec {
    std::int32_t calibre_um = 88'000;
    std::int32_t burst_g = 860;
    std::int32_t shell_g = 9'200;
    std::int32_t muzzle_mm_s = 820'000;
};
// The US 3-inch M3's, the German 8.8 cm Flak 18's, the UK's 3-inch 20 cwt's and Japan's 75 mm Type
// 88's; and whose gun fires which (flak_stats' rule).
inline constexpr int kFlakShells = 4;
[[nodiscard]] const FlakShellSpec& flak_shell(int shell) noexcept;
[[nodiscard]] int flak_shell_of(Nation n) noexcept;
// The energy a shell leaves its gun with, as grams of TNT.
[[nodiscard]] std::int32_t flak_muzzle_g(const FlakShellSpec& s) noexcept;

inline constexpr int kBurstVariants = 5;
inline constexpr int kFlakFireVariants = 3;
// Their tables' rate is the blasts' (kBlastRate), read at kBlastStep; and how long each is.
[[nodiscard]] int flak_burst_length(int shell) noexcept;
[[nodiscard]] int flak_fire_length(int shell) noexcept;
// A table's own loudness against the 500 lb bomb's blast (blast_level), which a voice's gain
// doesn't say: the 8.8 cm's burst, and its fire, as loud as it; the others' under, by their charge
// and energy, at `level_spread` as the guns and the blasts have it.
[[nodiscard]] float flak_burst_level(int shell, std::int32_t level_spread = kUnity / 2) noexcept;
[[nodiscard]] float flak_fire_level(int shell, std::int32_t level_spread = kUnity / 2) noexcept;

// Every burst's and every gun's samples, one-shots at kBlastRate.
struct FlakTables {
    struct Sound {
        std::int32_t from = 0; // into `samples`
        std::int32_t length = 0;
    };
    std::vector<Sound> sounds;
    std::vector<std::int16_t> samples;

    // nullptr with none built, or past the end of either.
    [[nodiscard]] const Sound* burst(int shell, int variant) const noexcept {
        return find(shell, variant, kBurstVariants, 0);
    }
    [[nodiscard]] const Sound* fire(int shell, int variant) const noexcept {
        return find(shell, variant, kFlakFireVariants, kFlakShells * kBurstVariants);
    }
    [[nodiscard]] const std::int16_t* at(const Sound& s) const noexcept {
        return samples.data() + s.from;
    }

  private:
    [[nodiscard]] const Sound* find(int shell, int variant, int variants,
                                    int first) const noexcept {
        if (shell < 0 || shell >= kFlakShells || variant < 0 || variant >= variants) {
            return nullptr;
        }
        const auto at = static_cast<std::size_t>(first + shell * variants + variant);
        return at < sounds.size() ? &sounds[at] : nullptr;
    }
};

// One on its own, and all of them, at `level_spread` (Q16, the guns'). As the blasts': the loader's
// or the main thread's, a task for each, to the same samples.
[[nodiscard]] std::vector<std::int16_t> build_flak_burst(int shell, int variant,
                                                         std::int32_t level_spread = kUnity / 2);
[[nodiscard]] std::vector<std::int16_t> build_flak_fire(int shell, int variant,
                                                        std::int32_t level_spread = kUnity / 2);
[[nodiscard]] FlakTables build_flak_tables(std::int32_t level_spread = kUnity / 2);

} // namespace wof
