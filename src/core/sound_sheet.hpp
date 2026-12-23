#pragma once

#include <array>
#include <cstddef>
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

// A band's share of a sound's power (#408 step A2: how hollow a gun is between its thump and its
// crack): the power from lo_hz up to hi_hz over the whole above 20 Hz, in dB (0: all of it), from
// the whole sound's spectrum (as sound_numbers' centre).
[[nodiscard]] double band_share_db(const std::vector<std::int16_t>& samples, double lo_hz,
                                   double hi_hz);

// One shot's centre (#408; design/sound_guns.md, Validation: the report centres in the energies'
// order): its spectrum's power-weighted middle above 20 Hz, as sound_numbers' centre, over one
// 4,096-sample frame placed so the shot, starting at sample `at`, sits where the window is near 1.
[[nodiscard]] double shot_centre_hz(const std::vector<std::int16_t>& samples, std::size_t at);

// How much a sound rings (#408 build plan D; design/sound_guns.md, Hits: metal rings where fabric
// rips), over one 4,096-sample frame (85 ms) from `from_s` on, past its impact: how far its lines
// stand over the rest of its spectrum from 300 Hz to 4 kHz (the mean of its bins' power over their
// geometric mean, dB: about 2.5 for noise, 10 and more for a ring), and the strongest line above
// 300 Hz (0 Hz when it's silent).
struct Ringing {
    double db = 0.0;
    double hz = 0.0;
};
[[nodiscard]] Ringing ringing(const std::vector<std::int16_t>& samples, double from_s);

// How few notes a sound is made of (#408, decided 47): the share of its power from 300 Hz to 10 kHz
// that its five strongest lines hold (59 Hz each), over the same kind of frame: about 0.1 for
// noise, 0.16-0.41 for recordings of struck sheet metal, 0.9 for a plate of five clean modes, which
// is a cartoon's clang. 0 when it's silent.
[[nodiscard]] double lines_share(const std::vector<std::int16_t>& samples, double from_s);

// Whether a sound holds a note as it dies away (#409; design/sound_blasts.md, Recordings), dB: its
// 4,096-sample frames from `from_s` on, each counted alike until one is 50 dB under the first, and
// how far their mean's strongest line, 80 Hz to 5 kHz, stands over the middle one of the third
// octave either side: 2.5 to 5 for recorded explosions, 7 for as short a burst of noise as a small
// bomb's, 15 and more once a note is held under one. (lines_share, over one frame above 300 Hz,
// can't tell: a real explosion's five strongest lines hold 0.43 to 0.67 there, being so low.) 0
// when it's silent.
[[nodiscard]] double held_note_db(const std::vector<std::int16_t>& samples, double from_s);

// The furthest apart two samples running are from the `from`th on, as a share of the whole sound's
// peak: near 1 and over it's heard as a tick, and less does it where the sound has died away (#408,
// decided 47). 0 when it's silent.
[[nodiscard]] double biggest_step(const std::vector<std::int16_t>& samples, std::size_t from = 0);

// A burst's shot rate (#408; design/sound_guns.md, Validation): the shots a second its loudness
// comes at, a gun's rate of fire, which the pulse spectrum can't give (a gun's 10-20 shots a second
// are below its 20 Hz, and a train of shots has every harmonic). The envelope (the RMS of each
// half millisecond, its mean taken off) is correlated with itself; the first lag, from 1 / hi_hz
// to 1 / lo_hz, whose peak is within 85% of the strongest is its period, refined between its steps
// and along its multiples. 0 when none stands out (no peak at 0.3 of the envelope's own power).
[[nodiscard]] double shot_rate_hz(const std::vector<std::int16_t>& samples, double lo_hz = 1.0,
                                  double hi_hz = 60.0);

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

// The engine measures (#419; design/sound_engine_model.md, What the recordings show, and
// Validation): what tells a real engine from a machine-perfect drone, worked out the same way for
// a recording (--ref-sheet) and a render (--sound-sheet), so the two are compared by one piece of
// code. The firing line is looked for within 15% of a guess (an rpm's firing frequency, rpm x
// cylinders / 120 on a four-stroke, or the pulse line); the comb and r(half cycle) and r(cycle)
// need the number of firing events in a cycle (a V12's 12). Not a number: not measured (shown as
// "-").
inline constexpr int kThirdOctaves = 31; // 20 Hz to 20 kHz: 1 kHz x 2^(i/3), i = -17..13
struct EngineMeasures {
    double guess_hz = 0.0;  // the firing frequency looked near (0: none, no envelope measures)
    int cylinders = 0;      // firing events a cycle (0: no comb, no r(half) or r(cycle))
    double firing_hz = 0.0; // the strongest envelope line within 15% of the guess
    // Pulse: how far the firing line stands above its neighbours (dB) in the envelope's spectrum,
    // the envelope being the 100-4,000 Hz band's loudness (its analytic signal's size).
    double pulse_db = 0.0;
    // How alike the envelope is one firing (r(T)), two, half a cycle and a cycle later (1 alike).
    double r_firing = 0.0;
    double r_two = 0.0;
    double r_half = 0.0;
    double r_cycle = 0.0;
    double wander = 0.0; // the firing line's spread over half-second frames, a share of it
    // Each firing's height (the smoothed envelope's peak in each period): its spread over its mean
    // (pulse_cv), split into the part fixed per cylinder and the random rest; and how much each
    // interval between peaks differs, a share of one firing interval (interval_sd).
    double pulse_cv = 0.0;
    double cv_fixed = 0.0;
    double cv_random = 0.0;
    double interval_sd = 0.0;
    // The comb: the envelope's lines at k x firing / cylinders, k = 1 to 2 x cylinders (index
    // k - 1), each in dB above its neighbours; the same in the sound's own spectrum; each line
    // against the firing line (dB). comb_mean and comb_max: over the orders that aren't the
    // firing's multiples.
    std::vector<double> comb;
    std::vector<double> comb_signal;
    std::vector<double> comb_re_firing;
    double comb_mean = 0.0;
    double comb_max = 0.0;
    // The spectrum (8,192-point frames): its centre, the shares above 2 and 4 kHz, from 2 to 5 kHz
    // and below 150 Hz (dB of the whole above 20 Hz); its fall per octave from max(2 x firing,
    // 250 Hz) to 4 kHz (a fit to the third octaves); how noise-like it is from 100 Hz to 1 kHz and
    // 1 to 4 kHz (flatness, 0 dB is noise).
    double rms_db = 0.0;
    double centre_hz = 0.0;
    double above_2k_db = 0.0;
    double above_4k_db = 0.0;
    double from_2k_to_5k_db = 0.0;
    double below_150_db = 0.0;
    double slope_db = 0.0;
    double flat_low_db = 0.0;
    double flat_high_db = 0.0;
    // How spiky it is, the 100-5,000 Hz band's: its crest (dB) and kurtosis (3 is noise-like).
    double crest_db = 0.0;
    double kurtosis = 0.0;
    // Roughness: how deeply the third octaves at 500 Hz, 1, 2 and 4 kHz are chopped at 20-300 Hz
    // (weighted towards 70 Hz), a rasp or buzz.
    std::array<double, 4> roughness{};
    // Each third octave's share of the whole (dB), 1 kHz x 2^(i/3) for i = -17..13.
    std::array<double, kThirdOctaves> bands_db{};
};
[[nodiscard]] double third_octave_hz(int band) noexcept; // band 0..30: 20 Hz to 20 kHz

// The measures of `samples` (at least a tenth of a second for any; half-second steps for wander).
// `guess_hz` 0: no envelope measures; `cylinders` 0: no comb.
[[nodiscard]] EngineMeasures engine_measures(const std::vector<std::int16_t>& samples,
                                             double guess_hz, int cylinders);

// Their lines in numbers.txt, each indented under the sound's own line and ending in a newline:
// "  measures: ...", "  spectrum: ...", "  comb ...: ..." (with cylinders) and "  bands: ...".
[[nodiscard]] std::string measures_lines(const EngineMeasures& m);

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
