#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "core/hash.hpp"
#include "core/synth.hpp"

// What the gun model (core/gun_model.hpp), the hit model (core/hit_model.hpp) and the blast model
// (core/blast_model.hpp) build their tables from (#408, #409; design/sound_guns.md,
// design/sound_blasts.md): a gun blast's report, a thump through an airframe, and the integer maths
// they share. Built at load, on the loader or the main thread, and the hit and blast banks on
// several threads at once: so nothing here may keep or share any state that changes (some of it
// allocates). Integer only (Q16 and Q30 decays, the synth's sine table and filters, xorshift
// noise), so every compiler builds the same tables; the models' golden hashes pin them.
namespace wof::shot {

using Samples = std::vector<std::int64_t>;

inline constexpr std::int64_t kQ30 = std::int64_t{1} << 30;
// A part's level is its energy (a short sound is heard by its energy, not its peak): the RMS it
// would have over this many samples (10 ms).
inline constexpr std::int64_t kLevelSamples = kSampleRate / 100;
// How long a sound takes to rise from nothing, x its scale s (decided 45: 0.4 ms on a .303's shot,
// 2.9 ms on the 57 mm's): started at full height at once, it was heard as a tick.
inline constexpr std::int64_t kRiseUs = 400;
// The .303's muzzle energy, the reference a scale s is over: s = (E / 3.0 kJ)^(1/3).
inline constexpr std::int64_t kRefEnergyJ = 3000;
// And its report's centre (milli-Hz): a blast's is 1,600 Hz / s.
inline constexpr std::int64_t kRefCentreMhz = 1'600'000;

// e^(-1 / tau) a sample for tau in samples (Q8, at least one sample), Q30.
[[nodiscard]] std::int64_t decay_of(std::int64_t tau_q8) noexcept;

// xorshift32: the next state, its top 16 bits the number (0..65535); and as noise, -32767..32767.
inline std::int32_t xorshift(std::uint32_t& s) noexcept {
    s ^= s << 13u;
    s ^= s >> 17u;
    s ^= s << 5u;
    return static_cast<std::int32_t>(s >> 16u);
}
inline std::int32_t noise(std::uint32_t& s) noexcept {
    return std::max(-32767, xorshift(s) - 32768);
}
// An xorshift's state from any number (never 0), and a name's number.
[[nodiscard]] inline std::uint32_t seed_of(std::uint64_t x) noexcept {
    const auto s = static_cast<std::uint32_t>(splitmix64(x));
    return s == 0 ? 1u : s;
}
[[nodiscard]] std::uint64_t id_hash(std::string_view id) noexcept;

// A ratio (num / den, both above 0) to a power (Q16), Q16.
[[nodiscard]] std::int64_t ratio_pow(std::int64_t num, std::int64_t den, std::int32_t p) noexcept;
// A blast's or a blow's scale, s = (E / 3.0 kJ)^(1/3) (Q16), of its energy in joules.
[[nodiscard]] std::int64_t scale_of(std::int64_t energy_j) noexcept;
// The whole-number square root (rounded down).
[[nodiscard]] std::uint64_t isqrt(std::uint64_t x) noexcept;

// A time in samples, and in samples, Q8 (decay_of's), from microseconds.
[[nodiscard]] constexpr std::int64_t samples_of(std::int64_t us) noexcept {
    return us * kSampleRate / 1'000'000;
}
[[nodiscard]] constexpr std::int64_t tau_q8(std::int64_t us) noexcept {
    return us * kSampleRate * 256 / 1'000'000;
}
// A number squared, and a number's smooth step, 3 w^2 - 2 w^3 (0 to 1), Q16.
[[nodiscard]] constexpr std::int64_t squared(std::int64_t x) noexcept {
    return (x * x) >> 16;
}
[[nodiscard]] constexpr std::int64_t smooth(std::int64_t w) noexcept {
    return (squared(w) * (3 * kUnity - 2 * w)) >> 16;
}
// A filter at a cutoff (milli-Hz).
[[nodiscard]] Svf cut_at(std::int64_t mhz) noexcept;

// The sum of the squares of x from `from` on (each clamped to 2^22), its largest sample either way,
// and x scaled so its level (its energy as an RMS over kLevelSamples) is `level`, or its peak
// `peak` (unless it's silent).
[[nodiscard]] std::uint64_t energy_of(const std::vector<std::int64_t>& x,
                                      std::size_t from) noexcept;
[[nodiscard]] std::int64_t peak_of(const std::vector<std::int64_t>& x) noexcept;
void normalise(std::vector<std::int64_t>& x, std::int64_t level) noexcept;
void normalise_peak(std::vector<std::int64_t>& x, std::int64_t peak) noexcept;

// kRiseUs x `s_q16` in samples, at least one; and x from `from` on up from nothing over `up`
// samples, a smooth step (3 w^2 - 2 w^3), so it has no edge at either end.
[[nodiscard]] std::int64_t rise_samples(std::int64_t s_q16) noexcept;
void rise(std::vector<std::int64_t>& x, std::size_t from, std::int64_t up) noexcept;

// x's last `tail` samples down to nothing, a smooth step.
void fade_out(Samples& x, std::size_t tail) noexcept;
// x's peaks eased down under `most`: as they are up to half of it, then closing on it. The sound is
// turned down round each, for `reach` samples either side, and its wave never bent: bending it put
// a tick's highs in (#408, decided 47).
void ease(Samples& x, std::int64_t most, int reach);

// A gun blast's report (core/gun_model.hpp: the crack, its gas and its body) into `out` from `from`
// to its end, centred at `mhz` and time-scaled by `s_q16`, at a level of its own (normalise it).
void render_report(std::vector<std::int64_t>& out, std::size_t from, std::int32_t mhz,
                   std::int64_t s_q16, std::uint32_t seed);
// A gun's thump (a low knock at `knock_mhz`, the airframe's body and its panels' rattle)
// into `out` from `from` to its end, at a level of its own.
void render_thump(std::vector<std::int64_t>& out, std::size_t from, std::int32_t knock_mhz,
                  std::uint32_t seed);

} // namespace wof::shot
