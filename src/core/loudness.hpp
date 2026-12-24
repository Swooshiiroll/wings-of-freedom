#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace wof {

// How loud a sound seems (#455, design/sound.md, Balance): ITU-R BS.1770's K-weighted loudness, in
// LUFS, of 48 kHz mono samples (as loud as they are on each side of a sound in the middle of a
// stereo mix, less the 3 dB two sides would add). A person hears the low end less and the top a
// little more than a plain level says, so two engines at one RMS can be far from as loud. For the
// sound sheet and the tests, never on the audio thread.
inline constexpr double kSilentLufs = -120.0;

// Of all of it, nothing left out: for an engine's steady sound, or a burst. The two filters start
// at rest, so the first 0.2 s from `from` settle them and aren't counted, where there's more.
[[nodiscard]] double loudness_lufs(std::span<const std::int16_t> samples);
// The loudest `window_s` of it, looked for every 25 ms (0.4 s: BS.1770's "momentary"): what
// startles.
[[nodiscard]] double loudest_lufs(std::span<const std::int16_t> samples, double window_s = 0.4);

// The same of a stereo mix, its two sides interleaved, as the device is fed them.
[[nodiscard]] double loudness_stereo_lufs(std::span<const std::int16_t> interleaved);
// How loud a burst of shots seems: the loudest 125 ms of each whole second of it (about as short as
// the ear sums), averaged. A slow cannon's plain average is mostly the silence between its shots,
// so levelled by that each shot would startle.
[[nodiscard]] double shots_lufs(std::span<const std::int16_t> samples);

} // namespace wof
