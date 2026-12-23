#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/sound_recipe.hpp"

namespace wof {

// The blast model (#409; design/sound_blasts.md, Bombs): what a bomb sounds like as it bursts, by
// its real charge, built at load beside the guns' and hits' tables and played by core/blast_listen.
//
// A blast's layers, all of them noise, so nothing in it rings on a note, and none of them glides:
//   the crack    the shock wave: a short, broad burst, 700 Hz up, gone in tens of milliseconds. The
//                air takes it away first (core/blast_listen.hpp, blast_air), so it says how near;
//   the whump    the body: a push of pressure and the roar round it, from the blast's own pitch
//                (45-160 Hz) up to 1,100 Hz, a tenth of a second and up;
//   the tail     a rumble rolling away in uneven lumps, as it comes back off the ground, and earth
//                and stones falling back.
// By its charge W, as TNT: it's as long as W's cube root, as a real one is; its pitch falls with it
// too, squeezed into what a speaker plays (45 Hz for 1,000 kg to 160 for 0.9: taken literally, 14
// to 148); and its loudness keeps `spread` of the real spread in dB (sound.gun_level_spread's rule,
// as the guns and hits have it).
//
// kBlastSizes tables of charges, kBlastVariants of each, so a stick of bombs is never one sound
// repeated: a plain one, a duller and heavier, a sharper and shorter, a longer and rolling, each
// with its own noise. A bomb plays the table nearest its charge, read a little faster or slower and
// a little louder or softer to its own (blast_play).
//
// None clicks or ticks (the hits' limits, #408 decided 45 and 47): each rises from nothing, ends at
// nothing, and no two samples running are further apart than 90% of its peak, or 35% from 0.2 s on;
// what's over 6 kHz is 12 dB and more under the whole. Integer maths only
// (tests/test_blast_model.cpp pins each size with a golden hash). The figures are est., set by ear
// and against free recordings (design/sound_blasts.md, Recordings).

// The bombs the roster drops (design/sound_blasts.md, The bombs' charges): each weight the game
// drops, as it's written (pounds), and the explosive in the real bomb, as grams of TNT. Two
// nations' bombs of one weight share the mean of theirs, as a blast tells only its weight.
struct BombCharge {
    float weight_lb = 0.0f;
    std::int32_t tnt_g = 0;
};
[[nodiscard]] std::span<const BombCharge> bomb_charges() noexcept;
// The charge of a bomb of any weight: the nearest listed one's, by its share of the weight.
[[nodiscard]] std::int32_t bomb_charge_g(float weight_lb) noexcept;

inline constexpr int kBlastSizes = 8;
inline constexpr int kBlastVariants = 4;
// The tables' own rate: half the mixer's, as nothing in a blast is over 12 kHz. The mixer reads
// them at kBlastStep of its rate.
inline constexpr int kBlastRate = kSampleRate / 2;
inline constexpr float kBlastStep = 0.5f;

// A size's charge (grams of TNT), and its table's length in samples (at kBlastRate).
[[nodiscard]] std::int32_t blast_size_g(int size) noexcept;
[[nodiscard]] int blast_table_length(int size) noexcept;

// How a charge plays: its table, read at `pitch` (kBlastStep, and a little up or down to its own
// size) and `gain` of it.
struct BlastPlay {
    int size = 0;
    float pitch = kBlastStep;
    float gain = 1.0f;
};
[[nodiscard]] BlastPlay blast_play(std::int32_t tnt_g,
                                   std::int32_t level_spread = kUnity / 2) noexcept;
// A size's table's own loudness against the 500 lb bomb's (1): what its samples already hold, so a
// voice's gain doesn't say it (14 dB from the smallest to the largest at half the spread). Past
// about three quarters of the spread the largest are really a little softer: turned down to fit.
[[nodiscard]] float blast_level(int size, std::int32_t level_spread = kUnity / 2) noexcept;
// How long it plays, seconds.
[[nodiscard]] float blast_seconds(const BlastPlay& b) noexcept;

// Every blast's samples: kBlastSizes x kBlastVariants one-shots at kBlastRate.
struct BlastTables {
    struct Sound {
        std::int32_t from = 0; // into `samples`
        std::int32_t length = 0;
    };
    std::int32_t level_spread = 0; // what it was built with (Q16)
    std::vector<Sound> sounds;
    std::vector<std::int16_t> samples;

    // One blast's: nullptr with none built, or past the end of either.
    [[nodiscard]] const Sound* find(int size, int variant) const noexcept {
        if (size < 0 || size >= kBlastSizes || variant < 0 || variant >= kBlastVariants) {
            return nullptr;
        }
        const auto at = static_cast<std::size_t>(size * kBlastVariants + variant);
        return at < sounds.size() ? &sounds[at] : nullptr;
    }
    [[nodiscard]] const std::int16_t* at(const Sound& s) const noexcept {
        return samples.data() + s.from;
    }
};

// One blast on its own, and all of them, at `level_spread` (Q16; the guns',
// sound.gun_level_spread). Built on the loader or the main thread, never the audio thread (it
// allocates); the whole bank a task for each size and variant, to the same samples, so nothing it
// calls may keep or share state that changes.
[[nodiscard]] std::vector<std::int16_t> build_blast(int size, int variant,
                                                    std::int32_t level_spread = kUnity / 2);
[[nodiscard]] BlastTables build_blast_tables(std::int32_t level_spread = kUnity / 2);

} // namespace wof
