#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace wof {

// Sound recipes (design/sound.md, Recipe format): every sound effect is a text file of waveforms,
// noise, envelopes, pitch slides and filters (assets/sound/*.txt), which the synth (core/synth.hpp)
// turns into samples. No I/O here: the front end reads the file and hands its text to
// parse_recipe. Numbers are read with integer maths only, so every compiler reads a recipe the
// same way and the synth's golden hash holds.
//
// The file: one setting a line; '#' starts a comment; blank lines and indentation don't matter.
// Numbers are plain decimals (no minus signs): seconds, Hz, or shares from 0 to 1.
//
//   sound 1                    the format's version: the first line, always
//   length 0.40                seconds: a one-shot's whole length, or how long a loop's preview
//                              lasts (--sound-sheet's WAV, the sound board's picture; the board
//                              plays the loop itself until it's stopped)
//   loop                       a continuous sound (an engine, the wind), synthesized as it plays
//                              for as long as the game wants it; without it, a one-shot
//
//   voice square               a voice: square, triangle, saw, sine or noise. The lines after it,
//                              up to the next voice, set it (at most kMaxRecipeVoices voices)
//     pitch 440                Hz (square, triangle, saw and sine need one); a slide moves in a
//     pitch 440 -> 220 over 0.3  straight line in Hz, then holds; without "over" it takes until
//                              the sound's end. Noise: how often it changes (Hz, up to 48000);
//                              without it, every sample (a plain hiss)
//     duty 0.25                square only: the share of each cycle it's high (0.01-0.99; 0.5).
//                              The synth centres it, so it has no offset at any duty: it still
//                              swings full scale twice from low to high, so off 0.5 its short
//                              part reaches past full scale at gain 1 (1.5 times at 0.25)
//     envelope attack 0.005 decay 0.1 sustain 0.6 release 0.2
//                              seconds to rise to full, to fall to the sustain level (0-1), and
//                              to fall silent once let go (any of the four, in any order; the
//                              defaults are 0, 0, 1 and 0). A one-shot's voices are let go their
//                              release before its end, so each ends with it (a voice whose start
//                              and release reach the end is a mistake: it would be silent); a
//                              loop's are let go when the game stops it, and its preview's their
//                              release before the preview's end. A release is never under 2 ms,
//                              so nothing ends with a click.
//     filter lowpass 2000      Hz (10-20000): cut what's above it, 12 dB an octave; "highpass"
//     filter lowpass 2000 -> 400 over 0.3   cuts what's below. A sweep moves like a slide. One
//                              of each a voice.
//     gain 0.8                 the voice's loudness, 0-1 (1)
//     start 0.05               seconds after the sound's start the voice begins (0)
//
// A voice is made in this order: its wave, the low-pass, the high-pass, the envelope, the gain.
// The voices are added together, and anything past full scale is held there (never wrapped).

inline constexpr int kRecipeFormat = 1;
inline constexpr int kSampleRate = 48000;     // the synth's samples a second (mono, 16-bit)
inline constexpr std::int32_t kUnity = 65536; // 1.0 in the synth's fixed point (Q16)
inline constexpr int kMaxRecipeVoices = 8;
inline constexpr int kMaxSoundSeconds = 60; // the longest length, start, slide or envelope stage
inline constexpr std::int32_t kMinToneMhz = 1'000;       // 1 Hz, in milli-Hz
inline constexpr std::int32_t kMaxToneMhz = 20'000'000;  // 20 kHz
inline constexpr std::int32_t kMaxNoiseMhz = 48'000'000; // a new value every sample
inline constexpr std::int32_t kMinCutoffMhz = 10'000;    // 10 Hz
inline constexpr std::int32_t kMaxCutoffMhz = 20'000'000;
// Every voice's release lasts at least this long (2 ms), so nothing ends with a click.
inline constexpr std::int32_t kMinReleaseSamples = 96;

enum class Wave : std::uint8_t { Square, Triangle, Saw, Sine, Noise };
inline constexpr int kWaves = 5;

// The word each wave is written with in a recipe.
[[nodiscard]] const char* wave_word(Wave w) noexcept;

// A value that moves in a straight line from `from` to `to` over `over` samples from its voice's
// start, then holds `to`. A value that doesn't move has `to` equal to `from` and `over` 0.
struct Slide {
    std::int32_t from = 0;
    std::int32_t to = 0;
    std::int32_t over = 0; // samples

    friend constexpr bool operator==(const Slide&, const Slide&) = default;
};

// Times in samples, the sustain level in Q16 (kUnity is full).
struct Envelope {
    std::int32_t attack = 0;
    std::int32_t decay = 0;
    std::int32_t sustain = kUnity;
    std::int32_t release = 0;

    friend constexpr bool operator==(const Envelope&, const Envelope&) = default;
};

struct RecipeFilter {
    bool on = false;
    Slide cutoff; // milli-Hz

    friend constexpr bool operator==(const RecipeFilter&, const RecipeFilter&) = default;
};

// One voice of a recipe. Plain numbers only, so the synth copies it without allocating.
struct RecipeVoice {
    Wave wave = Wave::Square;
    Slide pitch;                    // milli-Hz; noise with no pitch line: 0, every sample
    std::int32_t duty = kUnity / 2; // square: the share of each cycle it's high (Q16)
    Envelope envelope;
    RecipeFilter lowpass;
    RecipeFilter highpass;
    std::int32_t gain = kUnity; // Q16
    std::int32_t start = 0;     // samples after the sound's start

    friend constexpr bool operator==(const RecipeVoice&, const RecipeVoice&) = default;
};

struct Recipe {
    std::int32_t length = 0; // samples
    bool loop = false;
    std::vector<RecipeVoice> voices; // at most kMaxRecipeVoices

    friend bool operator==(const Recipe&, const Recipe&) = default;
};

struct RecipeError {
    int line = 0; // 1-based
    std::string message;
};

struct RecipeParse {
    Recipe recipe;
    std::vector<RecipeError> errors; // every mistake found, in line order

    [[nodiscard]] bool ok() const noexcept { return errors.empty(); }
};

// Reads a recipe file's text. Every mistake is listed with its line, and the good lines are still
// read; the game leaves a sound with mistakes silent rather than guessing (design/sound.md, Edge
// cases).
[[nodiscard]] RecipeParse parse_recipe(std::string_view text);

// The units a recipe's numbers become, worked out the parser's way (integer maths, rounded half
// up): seconds and Hz given in millionths.
[[nodiscard]] constexpr std::int32_t samples_of_micros(std::int64_t micro_s) noexcept {
    return static_cast<std::int32_t>((micro_s * (kSampleRate / 1000) + 500) / 1000);
}
[[nodiscard]] constexpr std::int32_t mhz_of_micros(std::int64_t micro_hz) noexcept {
    return static_cast<std::int32_t>((micro_hz + 500) / 1000);
}
[[nodiscard]] constexpr std::int32_t q16_of_micros(std::int64_t micro) noexcept {
    return static_cast<std::int32_t>((micro * kUnity + 500'000) / 1'000'000);
}

} // namespace wof
