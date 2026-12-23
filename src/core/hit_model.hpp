#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "core/planes.hpp"
#include "core/sound_recipe.hpp"

namespace wof {

// The hit model (#408 build plan D; design/sound_guns.md, Hits): what a round makes of what it
// strikes, by its calibre and by the surface, built at load beside the guns' tables from the
// rounds' real figures and played by a struck plane's hit stream (core/hit_voice.hpp).
//
// Every hit is an impact, a short burst of noise sized by the round's energy, and a thud under it
// (the airframe's lowest modes: body, not plinks, decided 26), and then the surface's answer: its
// plate, whose many modes, spread at random and as close together as a real panel's, run together
// into a dry, coloured crack (decided 47: three to five clean notes were a cartoon's clang). Each
// kind has a density, a top and a length of its own:
//   Fabric: a doped skin, dead in a few ms. A machine gun's round snaps through it, with a few
//     threads after; a shell or solid shot tears a ragged hole, a rip in jerks at random (90-210
//     ms), with no sweep in pitch;
//   Metal: sheet, 40 modes a kHz, 40 dB down in about 135 ms on a rifle round;
//   Engine: a cast block, lower, duller and shorter, a solid clank over a heavy thud;
//   Armour: thick plate bolted down, a short, hard tack with a trace of its ring (seven close
//     modes, 1.6-4.4 kHz on a rifle round). The plate alone: in the game it's over a softer hit on
//     the part's own skin (core/hit_listen.hpp, kArmourSkinCdb);
//   Wood: a dry knock (from 210 Hz, dead in a few ms) and splinters.
// A shell with explosive bursts: a small blast (core/shot_parts.hpp, the guns' report) sized by its
// charge, its fragments thinning out at random and mostly buried in it. Solid shot (the 40 and
// 57 mm) doesn't: a crash of torn structure and debris instead.
//
// Every sound rises from nothing over 0.6 ms x s, by the round's energy (s, core/shot_parts.hpp),
// and dies away before its table ends, so none clicks (decided 45); each fragment, thread and
// splinter rises over 0.4 ms of its own. None ticks either (decided 47): no two samples running are
// further apart than 90% of its peak, or 35% from 30 ms on, and what's over 6 kHz is 12 dB and more
// under the whole, as its peaks are turned down and never bent. Its level is
// its energy's: spread x 10 log10(E / E of a rifle round) dB over a rifle round's, E the round's
// and its burst's together, a rifle round's hit 3 dB under a .303's own shot.
//
// Five of each kind, so a burst is never one sound repeated: a plain one, one lighter and shorter,
// three duller, two of those heavier, each with its own modes and noise (but a shell's five share
// three bursts). Integer maths only
// (tests/test_hit_model.cpp pins each surface with a golden hash). The figures are est., set by
// ear.

enum class HitSurface : std::uint8_t { Fabric, Metal, Engine, Armour, Wood };
inline constexpr int kHitSurfaces = 5;
inline constexpr int kHitVariants = 5;

// The word each surface is written with ("fabric", ..., "wood"), and back: false for none of them.
[[nodiscard]] const char* surface_word(HitSurface s) noexcept;
[[nodiscard]] bool parse_surface(std::string_view word, HitSurface& out) noexcept;

// A calibre's round as it strikes (design/sound_guns.md, The calibres' numbers).
struct HitRound {
    std::int32_t mass_dg = 0; // its weight, tenths of a gram
    std::int32_t speed_m_s = 0;
    std::int32_t filler_dg = 0; // its explosive, tenths of a gram (0: none)
    bool solid = false;         // solid shot: the crash
    std::int32_t rip_ms = 0;    // how long a shell or solid shot tears fabric (0: it snaps)

    // The energy it strikes with, its explosive's (as TNT, 4.2 kJ a gram), and both, joules.
    [[nodiscard]] constexpr std::int32_t blow_j() const noexcept {
        return static_cast<std::int32_t>(std::int64_t{mass_dg} * speed_m_s * speed_m_s / 20'000);
    }
    [[nodiscard]] constexpr std::int32_t burst_j() const noexcept {
        return static_cast<std::int32_t>(std::int64_t{filler_dg} * 4184 / 10);
    }
    [[nodiscard]] constexpr std::int32_t energy_j() const noexcept { return blow_j() + burst_j(); }
};
[[nodiscard]] const HitRound& hit_round(Calibre c) noexcept;

// How long a hit's table is, ms.
[[nodiscard]] int hit_table_ms(Calibre c, HitSurface s) noexcept;

// Every hit's samples: kCalibres x kHitSurfaces x kHitVariants one-shots.
struct HitTables {
    struct Sound {
        std::int32_t from = 0; // into `samples`
        std::int32_t length = 0;
    };
    std::int32_t level_spread = 0; // what it was built with (Q16)
    std::vector<Sound> sounds;
    std::vector<std::int16_t> samples;

    // One hit's: nullptr with none built, or past the end of any of the three.
    [[nodiscard]] const Sound* find(int calibre, int surface, int variant) const noexcept {
        if (calibre < 0 || calibre >= kCalibres || surface < 0 || surface >= kHitSurfaces ||
            variant < 0 || variant >= kHitVariants) {
            return nullptr;
        }
        const auto at =
            static_cast<std::size_t>((calibre * kHitSurfaces + surface) * kHitVariants + variant);
        return at < sounds.size() ? &sounds[at] : nullptr;
    }
    [[nodiscard]] const std::int16_t* at(const Sound& s) const noexcept {
        return samples.data() + s.from;
    }
};

// One hit on its own, and all of them, at `level_spread` (Q16; the guns', sound.gun_level_spread).
// Built on the loader or the main thread, never the audio thread (it allocates); the whole bank a
// calibre to a thread, to the same samples. So nothing it calls (core/shot_parts, core/synth) may
// keep or share any state that changes.
[[nodiscard]] std::vector<std::int16_t> build_hit(Calibre c, HitSurface s, int variant,
                                                  std::int32_t level_spread = kUnity / 2);
[[nodiscard]] HitTables build_hit_tables(std::int32_t level_spread = kUnity / 2);

} // namespace wof
