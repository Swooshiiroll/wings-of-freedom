#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/canvas.hpp"

namespace wof {

// --sound-sheet (design/sound.md, The sound board): what a sound is checked by, since nobody who
// makes one can hear it. For each sound a WAV to listen to, a picture (its waveform, its spectrum
// over time, its spectrum as a whole and its pulse spectrum) and its numbers. --ref-sheet
// (design/sound.md, The sound board, its --ref-sheet item) pictures a real recording the same way,
// so a recipe can be matched against it side by side. Pure, and floats are fine: nothing here is
// hashed or plays; the front end reads and writes the files.

// A WAV file of 48 kHz mono 16-bit samples: the 44-byte RIFF header, then the samples, low byte
// first.
[[nodiscard]] std::vector<std::uint8_t> wav_bytes(const std::vector<std::int16_t>& samples);

// A WAV file's bytes read back: a RIFF/WAVE file with a `fmt ` chunk saying PCM (plain, or
// WAVE_FORMAT_EXTENSIBLE's PCM), one channel, 48,000 samples a second and 16 bits, and a `data`
// chunk. Other chunks (ffmpeg's LIST) are skipped. Anything else is refused with a message saying
// what the file is and how to convert it (ffmpeg's -ac 1 -ar 48000 -sample_fmt s16).
struct WavRead {
    std::vector<std::int16_t> samples;
    std::string error; // empty: read
    [[nodiscard]] bool ok() const noexcept { return error.empty(); }
};
[[nodiscard]] WavRead read_wav(std::span<const std::uint8_t> bytes);

// The level of silence, in dB below full scale, so nothing is minus infinity.
inline constexpr double kSilentDb = -120.0;

// The pulse rate is looked for from 20 Hz to 1,500 Hz (an engine's firing frequency: a Wasp's
// 169 Hz to a Sabre's 770), and a line must stand this far above its neighbourhood to count.
inline constexpr double kPulseLowHz = 20.0;
inline constexpr double kPulseHighHz = 1500.0;
inline constexpr double kPulseLineDb = 12.0;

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
    // The pulse rate: the strongest periodicity of its envelope, an engine's firing frequency
    // (pulse_spectrum below); 0 when no line stands kPulseLineDb above its neighbourhood. pulse_db
    // is how far it stands above it.
    double pulse_hz = 0.0;
    double pulse_db = 0.0;
};

[[nodiscard]] SoundNumbers sound_numbers(const std::vector<std::int16_t>& samples);

// The pulse spectrum: the periodicities of the sound's envelope, power by frequency in steps of
// pulse_bin_hz() (48,000 / 65,536, 0.73 Hz), from 0 to 24 kHz. The envelope is the half-wave
// rectified sound (its samples above zero), so a noise that swells and falls at a rate shows that
// rate, and a plain tone its own pitch (a full-wave one would read a sine's or a square's pitch
// doubled, or not at all). Frames of 65,536 samples (1.37 s), each with its own mean taken off and
// through a Hann window, are averaged.
[[nodiscard]] std::vector<double> pulse_spectrum(const std::vector<std::int16_t>& samples);
[[nodiscard]] double pulse_bin_hz() noexcept;

// The pulse rate in a pulse spectrum: the clearest line from kPulseLowHz to kPulseHighHz. Each
// local peak is measured against its neighbourhood (the median within an eighth of its frequency,
// 16 bins at least); among the peaks within 3 dB of the clearest (counting 30 dB as the most, so
// a synthesized tone's harmonics tie), the strongest. 0 Hz when none stands kPulseLineDb clear.
struct PulseLine {
    double hz = 0.0;
    double db = 0.0; // above its neighbourhood
};
[[nodiscard]] PulseLine pulse_line(const std::vector<double>& pulse);

// Its line in numbers.txt: the name, what it is ("loop (preview)", "one-shot", or a recording's
// window), then each number with its unit.
[[nodiscard]] std::string numbers_line(std::string_view name, const SoundNumbers& n,
                                       std::string_view kind);
[[nodiscard]] std::string numbers_line(std::string_view name, const SoundNumbers& n, bool loop);
// A kind given as a literal (which would otherwise be taken for the bool).
[[nodiscard]] inline std::string numbers_line(std::string_view name, const SoundNumbers& n,
                                              const char* kind) {
    return numbers_line(name, n, std::string_view(kind));
}

// The waveform squeezed into `columns`: each column's lowest and highest sample.
struct WaveColumn {
    std::int16_t low = 0;
    std::int16_t high = 0;
};
[[nodiscard]] std::vector<WaveColumn> wave_columns(const std::vector<std::int16_t>& samples,
                                                   int columns);

// The picture: the title and the numbers; the waveform (time across, full scale marked); the
// spectrum over time (pitch up on a log scale, 20 Hz to 24 kHz; brighter is louder, -90 dB to
// full scale); the spectrum as a whole (log pitch across, -100 to 0 dB up), the main pitch
// marked; and the pulse spectrum (0 to 1,600 Hz across, evenly, so a firing note's harmonics
// stand evenly spaced; -60 to 0 dB up, 0 its strongest line), the pulse rate marked. `mark_hz`
// (0: none) marks a frequency and its multiples, a firing frequency worked out from an engine's
// rpm, on the spectrum and the pulse spectrum.
inline constexpr int kSheetW = 1080;
inline constexpr int kSheetH = 1000;
[[nodiscard]] Canvas sound_picture(std::string_view title, const std::vector<std::int16_t>& samples,
                                   const SoundNumbers& n, double mark_hz = 0.0);

} // namespace wof
