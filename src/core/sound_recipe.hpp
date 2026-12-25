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
//   kind engines               its type (#407; design/sound.md, Type volumes): which of Options >
//                              Audio's type volumes it follows on top of Effects, wherever it
//                              plays (the game, the sound board): engines, guns, explosions or
//                              wind-cues. Without it, Effects alone (the test sounds). The synth
//                              never reads it, so it changes no sample
//   highcut 5500               Hz (10-20000): the whole sound, its voices added, through two
//                              12 dB low-passes in a row there (owner, 2026-12-19; design/sound.md,
//                              Engine high-cut): 6 dB down at it, 24 dB an octave above, so an
//                              engine's scratchy top goes and its body stays. A plane's engine
//                              plays it times the tuning's sound.engine_highcut (core/synth.hpp,
//                              EngineTune::highcut), up to 20000. Without it, nothing is cut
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
//     filter lowpass 600 track 0.5   "track [POWER]" last (owner, 2026-12-20, the warm engines):
//                              the cutoff moves with the voice's own pitch ratio (the rpm share,
//                              an engine's factor or prop, a follow curve, Doppler) to this power
//                              (0.01-2; 1 without it: as the pitch moves), as written where the
//                              voice plays as written. So a tone keeps its colour as the rpm
//                              falls, where a fixed cutoff would let six times the harmonics
//                              through at idle; 0.5 falls halfway (in octaves), keeping some
//                              brightness at idle
//     gain 0.8                 the voice's loudness, 0-1 (1)
//     start 0.05               seconds after the sound's start the voice begins (0)
//
// A voice is made in this order: its wave, the low-pass, the high-pass, the envelope, the gain.
// The voices are added together, and anything past full scale is held there (never wrapped).
//
// The engine lines (#211, #407; design/sound.md, Engine lines): an engine recipe is a loop played
// for a plane's engine (core/engine_sound.hpp). None of them changes a recipe that doesn't use
// them.
//
//   rpm 3000                   the rpm the recipe is written at, its full throttle: the game plays
//                              it at (the throttle's 500-3000 line, engine_rpm, / 3000) x (the
//                              engine's rated rpm / this), so one recipe serves a family's
//                              engines at their own rpm (100-10000; without it, 3000)
//   idle 0.6                   a jet: at idle it plays at this share of its full pitch, rising in
//                              a straight line to full at full throttle (0.01-1); without it (a
//                              piston engine) the throttle's 500-3000 line (engine_rpm), a sixth
//                              at idle
//   afterfire 0.3 rate 4 for 1.5   it pops after a throttle chop and in a dive with the throttle
//                              back, as the engine specs' line of the same name says it
//                              (core/engine_spec.hpp): their size (0-1), how often (1-20 a second;
//                              4) and how long after a chop (0.2-5 s; 1.5); and `muffle 720`, a
//                              low-pass they sound through (Hz, 100-4000), a turbo's turbine. Heard
//                              only as a plane's engine, over the recipe and never in it
//                              (core/engine_pops.hpp). Without it (every family but those that have
//                              it), no pops
//   voice noise
//     bark 300 width 0.4 depth 0.9   the exhaust bark: the voice swells 300 times a second (at the
//                              reference rpm, following the engine's speed like a pitch), each
//                              swell a firing stroke's pulse: full at its start, falling away
//                              (squared) over `width` of the cycle (0.05-1; 0.5), down by `depth`
//                              (0-1; 1: to silence between). Any voice; made for noise
//     bark 300 width 0.4 depth 0.8 rise 0.1   a soft bark (owner, 2026-12-20): each swell rises
//                              over `rise` of the cycle (0.01-1; rise and width a whole cycle at
//                              most), then falls over `width`, both S-curves, with no edge or
//                              corner anywhere, so it thumps rather than sizzles. Its `rough` sets
//                              each swell's height, the level between them steady
//     rough 0.3                each cycle (a bark's, or a tone's own) at a random level from
//                              1 - 0.3 to 1, drawn from the sound's seed: uneven firing (0-1; not
//                              on noise without a bark)
//     follow 2                 a whine apart from the crank: its pitch follows the throttle's rpm
//                              share to this power (0-4; 1, with the crank): 2 is two octaves for
//                              each octave the engine rises. At full throttle it's as written
//     swell 1                  its loudness follows the throttle's rpm share to this power (0-4; 0,
//                              steady): 1 is half as loud at half the rpm
//     prop 1                   the prop's beat (tone voices): played for a plane, its pitch is the
//                              plane's blade-pass (blades x reduction x rated rpm / 60) times this
//                              (0.25-8), following the throttle; its own pitch line is the default,
//                              heard with no plane (the sound sheet's preview)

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
// A recipe's rpm without an `rpm` line: the top of the throttle's 500-3000 line (engine_rpm;
// core/sound_space.hpp, kRecipeRpm).
inline constexpr std::int32_t kDefaultRecipeRpm = 3000;
inline constexpr std::int32_t kMinRecipeRpm = 100;
inline constexpr std::int32_t kMaxRecipeRpm = 10000;
// The most a `follow` or `swell` power can be (Q16).
inline constexpr std::int32_t kMaxCurvePower = 4 * kUnity;
// A tracked filter's power (`filter ... track POWER`, Q16): 0.01 to 2.
inline constexpr std::int32_t kMinTrackPower = 655;
inline constexpr std::int32_t kMaxTrackPower = 2 * kUnity;

enum class Wave : std::uint8_t { Square, Triangle, Saw, Sine, Noise };
inline constexpr int kWaves = 5;

// The word each wave is written with in a recipe.
[[nodiscard]] const char* wave_word(Wave w) noexcept;

// A sound's type (#407; design/sound.md, Type volumes): the type volume it plays at, on top of
// Effects (core/mixer.hpp). None: Effects alone. In this order, the type volumes' (Volume).
enum class SoundKind : std::uint8_t { None, Engines, Guns, Explosions, WindCues };
inline constexpr int kSoundKinds = 5; // None too

// The word each type is written with on a recipe's `kind` line ("engines", ..., "wind-cues");
// None's is "none", which a recipe never writes (it leaves the line out).
[[nodiscard]] const char* kind_word(SoundKind k) noexcept;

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
    // Its cutoff times the voice's pitch ratio to this power as it plays (`track`, Q16); 0: as
    // written.
    std::int32_t track = 0;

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
    // The engine lines (0 or their defaults: not used).
    std::int32_t bark = 0;                // the bark's rate, milli-Hz; 0: no bark
    std::int32_t bark_width = kUnity / 2; // the share of each cycle a swell lasts (Q16)
    std::int32_t bark_depth = kUnity;     // how far it falls between swells (Q16)
    std::int32_t bark_rise = 0;   // a soft bark's rise, a share of the cycle (Q16); 0: a sharp one
    std::int32_t rough = 0;       // each cycle's level from 1 - rough to 1 (Q16)
    std::int32_t follow = kUnity; // its pitch follows the rpm share to this power (Q16)
    std::int32_t swell = 0;       // its loudness follows the rpm share to this (Q16)
    std::int32_t prop = 0;        // the prop's beat times this (Q16); 0: not the prop

    friend constexpr bool operator==(const RecipeVoice&, const RecipeVoice&) = default;
};

// An engine recipe's pops (its `afterfire` line; core/engine_pops.hpp).
struct RecipeAfterfire {
    std::int32_t size = 0; // Q16 of a full-load pulse x 1.5, as EngineSpec::afterfire; 0: none
    std::int32_t rate_mhz = 4000;
    std::int32_t ms = 1500;
    std::int32_t muffle_mhz = 0; // 0: none

    friend constexpr bool operator==(const RecipeAfterfire&, const RecipeAfterfire&) = default;
};

struct Recipe {
    std::int32_t length = 0; // samples
    bool loop = false;
    std::int32_t rpm = 0;  // the rpm it's written at; 0: none given (kDefaultRecipeRpm)
    std::int32_t idle = 0; // a jet's idle share of its full pitch (Q16); 0: a piston's 500-3000
    SoundKind kind = SoundKind::None; // its type volume; None: Effects alone
    std::int32_t highcut = 0;         // milli-Hz: the whole sound's 24 dB high-cut; 0: none
    RecipeAfterfire afterfire;        // its pops as a plane's engine; none without the line
    std::vector<RecipeVoice> voices;  // at most kMaxRecipeVoices

    friend bool operator==(const Recipe&, const Recipe&) = default;
};

// The rpm a recipe is written at: its `rpm` line, else kDefaultRecipeRpm.
[[nodiscard]] constexpr std::int32_t recipe_rpm(const Recipe& r) noexcept {
    return r.rpm > 0 ? r.rpm : kDefaultRecipeRpm;
}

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
