#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <vector>

#include "core/sound_recipe.hpp"

namespace wof {

// The synth (design/sound.md, Everything is synthesized): turns a recipe (core/sound_recipe.hpp)
// into 48 kHz mono 16-bit samples. Integer maths only: phase accumulators, a sine table worked out
// with integers, shift-register noise, envelopes, slides and filters in fixed point. No sin, exp,
// pow or float anywhere in it, so a recipe gives exactly the same samples on every run and every
// compiler, and tests/test_synth.cpp pins them with a golden hash. If you change the synth on
// purpose, update the hash in the same change and say why.
//
// One-shots are rendered whole as they load (render). Continuous sounds (a loop: engines, wind)
// are synthesized as they play, block by block, by a ContinuousVoice, whose pitch and gain follow
// the game live (the throttle, Doppler). It allocates nothing as it plays, so the audio thread can
// run it (src/game/CLAUDE.md).

// The sine table: a whole cycle in kSineSize steps plus the first again (so a lookup can always
// read the next entry), round(32767 sin(2 pi i / kSineSize)).
inline constexpr int kSineSize = 1024;
[[nodiscard]] const std::array<std::int16_t, kSineSize + 1>& sine_table() noexcept;

// sin of a phase (a whole cycle is 2^32), read from the table between its entries: 32767 << 16 at
// the top (Q31, nearly).
[[nodiscard]] std::int64_t sine_q31(std::uint32_t phase) noexcept;

// How far a phase accumulator moves each sample (a whole cycle is 2^32) for a frequency in
// milli-Hz: 2^32 at 48 kHz.
[[nodiscard]] constexpr std::int64_t phase_step(std::int64_t mhz) noexcept {
    return mhz <= 0 ? 0 : (mhz << 32) / (std::int64_t{kSampleRate} * 1000);
}

// Past full scale, a sample is held at full scale: never wrapped round to the other side.
[[nodiscard]] constexpr std::int16_t saturate16(std::int64_t v) noexcept {
    return static_cast<std::int16_t>(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

// A continuous voice's pitch and gain glide to a new value over this long (10 ms), so a change
// never clicks.
inline constexpr std::int32_t kGlideSamples = 480;

// A glide from one value (Q16) to another over kGlideSamples, sample by sample, in a straight line:
// a continuous voice's pitch, gain, rpm and high-cut scale, and the engine model's high-cut scale
// (core/engine_model.hpp).
struct Glide {
    std::int32_t from = kUnity;
    std::int32_t to = kUnity;
    std::int32_t t = kGlideSamples;

    [[nodiscard]] std::int32_t value() const noexcept;
    // From where it is now to `target`.
    void set(std::int32_t target) noexcept;
    // At `target` at once.
    void jump(std::int32_t target) noexcept;
    // Its value, then a sample on.
    std::int32_t next() noexcept;
};
// The live pitch ratio's range (Q16): an eighth to eight times.
inline constexpr std::int32_t kMinPitchRatio = kUnity / 8;
inline constexpr std::int32_t kMaxPitchRatio = kUnity * 8;
// The live gain's top (Q16).
inline constexpr std::int32_t kMaxLiveGain = kUnity * 2;

// x to the power p, both Q16 (x above 0, p from 0 to kMaxCurvePower), with integer maths only: by
// log2 and exp2 worked out bit by bit (16 bits each), so every compiler gives the same answer.
// Kept within 1 to kMaxPowQ16 (64 times).
inline constexpr std::int64_t kMaxPowQ16 = std::int64_t{kUnity} * 64;
[[nodiscard]] std::int64_t pow_q16(std::int64_t x, std::int32_t p) noexcept;

// How an engine recipe plays for one plane's engine (core/engine_sound.hpp; design/sound.md, Engine
// lines). The defaults play a recipe as written, as every sound but an engine plays.
struct EngineTune {
    // The engine's rated rpm over the recipe's own (its `rpm` line), Q16: every voice's pitch, and
    // a bark's rate, times it; but a `prop` voice's, which the plane's prop sets.
    std::int32_t rpm_factor = kUnity;
    // The plane's prop blade-pass at full throttle, milli-Hz (blades x reduction x rated rpm / 60):
    // a `prop` voice plays it times its multiple, in place of its own pitch. 0: its own pitch,
    // times rpm_factor, as any voice.
    std::int32_t prop_mhz = 0;
    // A twin (2): the recipe plays twice, the second engine `detune` (Q16) higher, so the two beat;
    // each at kTwinGain, so the pair is about as loud as one. Read when it starts.
    int engines = 1;
    std::int32_t detune = 0;
    // The recipe's high-cut (its `highcut` line) times this (Q16, kMinHighcutScale..
    // kMaxHighcutScale): the tuning's sound.engine_highcut, moving every engine's together. A new
    // one glides there over kGlideSamples. No `highcut` line: nothing to move.
    std::int32_t highcut = kUnity;
    // How loud the engine plays (Q16, up to kUnity), as it's throttled back (#455,
    // core/balance.hpp, recipe_level): its own sound alone, so a knock or a backfire over it is as
    // loud as ever. It glides as the high-cut does.
    std::int32_t level = kUnity;

    friend constexpr bool operator==(const EngineTune&, const EngineTune&) = default;
};
inline constexpr std::int32_t kMinHighcutScale = kUnity / 8;
inline constexpr std::int32_t kMaxHighcutScale = kUnity * 8;
inline constexpr int kMaxEngines = 2;
// Each of a twin's two engines plays at this (1 / sqrt 2, Q16): two unrelated sounds add in power.
inline constexpr std::int32_t kTwinGain = 46341;

// A two-pole state-variable filter (the trapezoidal kind), Butterworth (Q 0.707, 12 dB an octave),
// in fixed point. It's stable at every cutoff from kMinCutoffMhz to kMaxCutoffMhz, and can sweep
// sample by sample. Each one is used as a low-pass or as a high-pass.
class Svf {
  public:
    // The cutoff in milli-Hz, clamped to kMinCutoffMhz..kMaxCutoffMhz.
    void set_cutoff(std::int32_t mhz) noexcept;
    [[nodiscard]] std::int32_t cutoff() const noexcept { return mhz_; }

    // One sample in (16-bit scale) and out (not clamped).
    [[nodiscard]] std::int32_t low(std::int32_t x) noexcept;
    [[nodiscard]] std::int32_t high(std::int32_t x) noexcept;

    // As if `x` had been coming in for ever, so a low-pass switched on mid-sound starts without a
    // jump.
    void settle(std::int32_t x) noexcept;

  private:
    void tick(std::int64_t x, std::int64_t& v1, std::int64_t& v2) noexcept;

    std::int64_t a1_ = 0; // the coefficients, Q28
    std::int64_t a2_ = 0;
    std::int64_t a3_ = 0;
    std::int64_t ic1_ = 0; // the two integrators' states, 16-bit scale << 8
    std::int64_t ic2_ = 0;
    std::int32_t mhz_ = 0;
};

class EngineFault; // core/engine_fault.hpp

// Plays a recipe block by block: a continuous sound as the game plays it, or a one-shot as render
// makes it. It copies the recipe's voices (the first kMaxRecipeVoices), so the recipe needn't
// outlive it, and nothing it does allocates or locks.
class ContinuousVoice {
  public:
    // Starts `recipe` from its beginning. `seed` varies its noise and roughness (two planes with
    // the same engine shouldn't hiss in step); `pitch`, `gain` and `rpm` (Q16) are where it starts,
    // with no glide. `tune` plays an engine recipe for a plane's engine (EngineTune).
    void start(const Recipe& recipe, std::uint32_t seed = 0, std::int32_t pitch = kUnity,
               std::int32_t gain = kUnity, const EngineTune& tune = {},
               std::int32_t rpm = kUnity) noexcept;

    // The live pitch ratio (Q16, kMinPitchRatio..kMaxPitchRatio: every voice's pitch times it)
    // and gain (Q16, 0..kMaxLiveGain). Each glides there over kGlideSamples.
    void set_pitch(std::int32_t ratio) noexcept;
    void set_gain(std::int32_t gain) noexcept;
    // The engine's rpm as a share of its full throttle (Q16, kMinPitchRatio..kMaxPitchRatio): 1 at
    // full, a sixth at a piston's idle (core/sound_space.hpp, engine_share). Every voice's pitch
    // times it (and a bark's rate), but a `follow` voice's times its power of it; a `swell` voice's
    // loudness times its power of it (1 at most). Glides there over kGlideSamples. The live pitch
    // is the rest of what moves it (Doppler), and multiplies with it.
    void set_rpm(std::int32_t share) noexcept;
    // A new rpm factor, prop and detune (the number of engines is fixed when it starts): at once,
    // each wave going on unbroken from where it is. A new high-cut scale glides there over
    // kGlideSamples.
    void set_tune(const EngineTune& tune) noexcept;
    // Where its high-cut is now (milli-Hz, kMaxCutoffMhz at most): the recipe's `highcut` times the
    // tune's scale; 0 with no `highcut` line.
    [[nodiscard]] std::int32_t highcut() const noexcept;

    // Lets every voice go now: each falls silent over its release.
    void release() noexcept;
    // Lets each voice go its own release before sample `end` (from the start), so the sound ends
    // there: how a one-shot ends, and a loop's preview. A voice whose release doesn't fit between
    // its start and `end` fades over its second half instead (a loop's preview shorter than its
    // release; in a one-shot that's a recipe mistake, core/sound_recipe.hpp).
    void finish_by(std::int64_t end) noexcept;

    // Whether it has been let go, and whether every voice has gone silent since.
    [[nodiscard]] bool releasing() const noexcept { return released_; }
    [[nodiscard]] bool finished() const noexcept;
    // Samples played since the start.
    [[nodiscard]] std::int64_t position() const noexcept { return now_; }
    // Samples since the start cut flat at full scale (saturate16): no level after shows it.
    [[nodiscard]] std::int64_t cut_flat() const noexcept { return over_; }

    // The next `count` samples into `out`.
    void render(std::int16_t* out, int count) noexcept;
    // The same with its engines hurt (#410): `faults` a fault for each (kMaxEngines), `turns` how
    // far each one's crank turns in a sample (of its cycle, 2^32: two turns). A recipe has no
    // single firings, so its engines drop out for a moment and waver, each on its own, and what
    // their faults add goes on top. `dead` (a bit for each) is silent: a twin's that has gone.
    // Counted into blocks by `at`, which it moves on (kFaultBlock).
    void render_hurt(std::int16_t* out, int count, std::array<EngineFault, kMaxEngines>& faults,
                     const std::array<std::int64_t, kMaxEngines>& turns, std::uint32_t dead,
                     int& at) noexcept;

  private:
    static constexpr std::int64_t kNever = std::numeric_limits<std::int64_t>::max();

    struct VoiceState {
        RecipeVoice v;
        std::int64_t step_from = 0; // phase steps a sample at the pitch slide's ends
        std::int64_t step_to = 0;
        std::uint32_t edge = 0; // square: where in the cycle it goes low
        std::int32_t high = 0;  // square: its two levels, centred (no offset at any duty)
        std::int32_t low = 0;
        std::uint32_t phase = 0;
        std::uint64_t noise_clock = 0;
        std::uint32_t noise = 1;      // the shift register
        std::int32_t held = 0;        // the noise's value until it next changes
        std::int64_t off_at = kNever; // the sample it's let go at
        std::int32_t release = kMinReleaseSamples;
        std::int32_t off_level = 0; // its envelope's level when let go (Q16)
        bool letting_go = false;
        bool begun = false;
        bool done = false;
        Svf lowpass;
        Svf highpass;
        // The engine lines' state (design/sound.md, Engine lines).
        int engine = 0;               // which of a twin's engines it plays: the second is detuned
        std::uint32_t bark_phase = 0; // where in its bark's cycle
        std::uint32_t rough_rng = 1;  // its roughness's own shift register
        std::int32_t rough_level = kUnity; // this cycle's level (Q16)
        std::int64_t prop_scale = kUnity; // a prop voice's pitch times this: the plane's beat (Q16)
        std::int64_t curve_rpm = -1;      // the rpm share its follow and swell were last worked at
        std::int64_t follow_by = kUnity;  // what they gave (Q16)
        std::int64_t swell_by = kUnity;
        // Its tracked filters' (low-pass, high-pass): the pitch ratio each was last worked at, on
        // its grid, and its track power of it (Q16).
        std::array<std::int64_t, 2> track_at{-1, -1};
        std::array<std::int64_t, 2> track_by{kUnity, kUnity};
    };

    std::int32_t sample(VoiceState& s, std::int64_t ratio, std::int64_t rpm) noexcept;
    // The high-cut on the engines' sum, if the recipe has one.
    [[nodiscard]] std::int64_t cut(std::int64_t sum) noexcept;
    void tune_voices() noexcept;
    // saturate16, counting what it cuts.
    [[nodiscard]] std::int16_t to16(std::int64_t v) noexcept {
        over_ += v > 32767 || v < -32768 ? 1 : 0;
        return saturate16(v);
    }

    std::array<VoiceState, kMaxRecipeVoices * kMaxEngines> voices_{};
    int count_ = 0;
    std::int64_t now_ = 0;
    std::int64_t over_ = 0; // cut_flat
    Glide pitch_;
    Glide gain_;
    Glide rpm_;
    EngineTune tune_;
    bool released_ = false;
    // The high-cut (a recipe's `highcut` line; design/sound.md, Engine high-cut): the whole sound,
    // a twin's two engines added, through two low-passes in a row at the recipe's cutoff (milli-Hz;
    // 0: none) times the tune's scale, which glides.
    std::int32_t highcut_ = 0;
    Glide highcut_scale_;
    Glide level_; // EngineTune::level
    std::array<Svf, 2> cut_{};
};

// A recipe's samples: `length` of them, each voice let go its release before the end (finish_by),
// so it ends there without a click. For a one-shot that's the sound; for a loop it's its preview
// (--sound-sheet's WAV and picture, the sound board's picture): its first `length` samples as it
// starts playing, fading out at the end as if the game stopped it.
[[nodiscard]] std::vector<std::int16_t> render(const Recipe& recipe);

} // namespace wof
