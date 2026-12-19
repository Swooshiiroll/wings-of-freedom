#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/canvas.hpp"

namespace wof {

// --sound-sheet (design/sound.md, The sound board): what a sound is checked by, since nobody who
// makes one can hear it. For each sound a WAV to listen to, a picture (its waveform, its spectrum
// over time and its spectrum as a whole) and its numbers. Pure, and floats are fine: nothing here
// is hashed or plays; the front end writes the files.

// A WAV file of 48 kHz mono 16-bit samples: the 44-byte RIFF header, then the samples, low byte
// first.
[[nodiscard]] std::vector<std::uint8_t> wav_bytes(const std::vector<std::int16_t>& samples);

// The level of silence, in dB below full scale, so nothing is minus infinity.
inline constexpr double kSilentDb = -120.0;

struct SoundNumbers {
    double seconds = 0.0;
    int peak = 0;               // the largest sample, either way (32768 is full scale)
    int at_full = 0;            // samples at full scale (32767 or -32767 and past), either way
    double peak_db = kSilentDb; // the peak, dBFS
    // The loudness: the RMS over the whole sound, dBFS (a full-scale square is 0, a sine -3).
    double rms_db = kSilentDb;
    double pitch_hz = 0.0;  // the main pitch: the strongest frequency of its spectrum (0: silent)
    double centre_hz = 0.0; // where its energy sits: its spectrum's power-weighted middle
    double loudest_s = 0.0; // when it's loudest (in 5 ms blocks)
    double fallen_s = -1.0; // when, after that, it has fallen 40 dB below it (-1: it never does)
};

[[nodiscard]] SoundNumbers sound_numbers(const std::vector<std::int16_t>& samples);

// Its line in numbers.txt: the name, then each number with its unit.
[[nodiscard]] std::string numbers_line(std::string_view name, const SoundNumbers& n, bool loop);

// The waveform squeezed into `columns`: each column's lowest and highest sample.
struct WaveColumn {
    std::int16_t low = 0;
    std::int16_t high = 0;
};
[[nodiscard]] std::vector<WaveColumn> wave_columns(const std::vector<std::int16_t>& samples,
                                                   int columns);

// The picture: the title and the numbers; the waveform (time across, full scale marked); the
// spectrum over time (pitch up on a log scale, 20 Hz to 24 kHz; brighter is louder, -90 dB to
// full scale); and the spectrum as a whole (log pitch across, -100 to 0 dB up), the main pitch
// marked.
inline constexpr int kSheetW = 1080;
inline constexpr int kSheetH = 800;
[[nodiscard]] Canvas sound_picture(std::string_view title, const std::vector<std::int16_t>& samples,
                                   const SoundNumbers& n);

} // namespace wof
