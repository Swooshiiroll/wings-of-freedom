#pragma once

#include <cstddef>
#include <cstdint>

#include "core/shot_parts.hpp"

// What the blast model (core/blast_model.hpp) and the crash model (core/crash_model.hpp) build
// their tables from (#409; design/sound_blasts.md): layers of noise, a push of pressure and falling
// earth, at the tables' own rate, half the mixer's. As core/shot_parts.hpp's: built on several
// threads at once, so nothing here keeps any state, and integer only, the models' golden hashes
// pinning it.
namespace wof::shot {

// The tables' rate: nothing in a blast or a crash is over 12 kHz. The mixer reads them at half its
// own.
inline constexpr int kLayerRate = kSampleRate / 2;
// A layer's level, before its own dB.
inline constexpr std::int64_t kPart = 4'096;

// At the tables' rate: a time in samples, and as decay_of takes it; and a filter there.
[[nodiscard]] constexpr std::int64_t at_rate(std::int64_t us) noexcept {
    return us * kLayerRate / 1'000'000;
}
[[nodiscard]] constexpr std::int64_t tau_at_rate(std::int64_t us) noexcept {
    return us * kLayerRate * 256 / 1'000'000;
}
[[nodiscard]] Svf cut_there(std::int64_t mhz) noexcept;

// The RMS of x's loudest `window` samples (stepped by a quarter of it).
[[nodiscard]] std::int64_t loudest(const Samples& x, std::size_t window);
// x scaled so that's `level`.
void to_level(Samples& x, std::int64_t level, std::size_t window);

// A layer: noise between two pitches, up over `rise_us` and dying over `tau_us` (1/e). With
// `lump_us` it comes in lumps about that long, each at a height of its own from `floor` (Q16) up:
// a blast's sound coming back off the ground a piece at a time.
struct Layer {
    std::int64_t low_mhz;
    std::int64_t high_mhz;
    std::int64_t rise_us;
    std::int64_t tau_us;
    std::int64_t lump_us = 0;
    std::int64_t floor = kUnity;
};
void add_layer(Samples& out, const Layer& l, std::int32_t cdb, std::uint32_t& rng);

// The push of pressure itself: up, and over into a longer, shallower pull, once, at `mhz` (the
// Friedlander wave's shape: (1 - t / T) e^(-t / T), T = 1 / (2 pi f)), its front over `rise_us`.
void add_push(Samples& out, std::int64_t mhz, std::int64_t rise_us, std::int32_t cdb);

// Earth and stones falling back: `count` of them at random round `mean` samples after `from`, few
// at first, then many, then fewer and smaller, each a soft, broad patter of its own pitch, size and
// length.
void add_earth(Samples& out, int count, std::int64_t from, std::int64_t mean, std::int64_t high_mhz,
               std::int32_t cdb, std::uint32_t& rng);

} // namespace wof::shot
