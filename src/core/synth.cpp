#include "core/synth.hpp"

#include <algorithm>
#include <cstddef>

#include "core/engine_fault.hpp"
#include "core/hash.hpp"

namespace wof {
namespace {

// sin(pi/2 x) by its Taylor series up to x^13, the coefficients (pi/2)^n / n! in Q30 with their
// signs: within 1e-9 over the quarter cycle, far finer than the table's 16 bits.
constexpr std::array<std::int64_t, 7> kTaylorQ30{1686629713, -693598668, 85569306, -5026995,
                                                 172272,     -3864,      61};

// sin(pi/2 i / q) for i in 0..q, in Q30, with integer maths only.
constexpr std::int64_t quarter_sine_q30(int i, int q) noexcept {
    const std::int64_t x = (std::int64_t{i} << 30) / q;
    const std::int64_t x2 = (x * x) >> 30;
    std::int64_t p = kTaylorQ30[6];
    for (int k = 5; k >= 0; --k) {
        p = kTaylorQ30[static_cast<std::size_t>(k)] + ((p * x2) >> 30);
    }
    return (p * x) >> 30;
}

constexpr std::array<std::int16_t, kSineSize + 1> make_sine() noexcept {
    constexpr int kQuarter = kSineSize / 4;
    std::array<std::int16_t, kSineSize + 1> t{};
    for (int i = 0; i <= kSineSize; ++i) {
        const int in_half = i % (2 * kQuarter);
        const int k = in_half <= kQuarter ? in_half : 2 * kQuarter - in_half;
        const std::int64_t y =
            (quarter_sine_q30(k, kQuarter) * 32767 + (std::int64_t{1} << 29)) >> 30;
        t[static_cast<std::size_t>(i)] =
            static_cast<std::int16_t>(i % kSineSize < 2 * kQuarter ? y : -y);
    }
    return t;
}

constexpr std::array<std::int16_t, kSineSize + 1> kSine = make_sine();

constexpr std::int64_t kOneQ28 = std::int64_t{1} << 28;
constexpr std::int64_t kRoot2Q28 = 379625062; // sqrt(2): the Butterworth damping, 1 / Q

// A slide's value `t` samples into its voice.
constexpr std::int64_t slide_at(std::int64_t from, std::int64_t to, std::int64_t over,
                                std::int64_t t) noexcept {
    if (over <= 0 || t >= over) {
        return to;
    }
    return from + (to - from) * t / over;
}

// The envelope's level `t` samples into its voice (before it's let go), Q16.
constexpr std::int64_t envelope_at(const Envelope& e, std::int64_t t) noexcept {
    if (t < e.attack) {
        return std::int64_t{kUnity} * t / e.attack;
    }
    t -= e.attack;
    if (t < e.decay) {
        return kUnity - (std::int64_t{kUnity} - e.sustain) * t / e.decay;
    }
    return e.sustain;
}

// The shift-register noise: xorshift32, a new 16-bit value each step.
std::int32_t next_noise(std::uint32_t& s) noexcept {
    s ^= s << 13u;
    s ^= s >> 17u;
    s ^= s << 5u;
    return std::max(-32767, static_cast<std::int32_t>(s >> 16u) - 32768);
}

// A seed for a voice's own shift register (never 0, which would stay 0).
std::uint32_t seed_of(std::uint64_t key) noexcept {
    const auto s = static_cast<std::uint32_t>(splitmix64(key));
    return s == 0 ? 1u : s;
}

// The integer square root of n, bit by bit.
constexpr std::uint64_t isqrt64(std::uint64_t n) noexcept {
    std::uint64_t x = 0;
    std::uint64_t bit = std::uint64_t{1} << 62u;
    while (bit > n) {
        bit >>= 2u;
    }
    while (bit != 0) {
        if (n >= x + bit) {
            n -= x + bit;
            x = (x >> 1u) + bit;
        } else {
            x >>= 1u;
        }
        bit >>= 2u;
    }
    return x;
}

// 2 to the power 2^-(i + 1) for i in 0..15 (the square root of 2, its square root, ...), Q30, each
// the integer square root of the one before.
constexpr std::array<std::uint64_t, 16> make_roots() noexcept {
    std::array<std::uint64_t, 16> r{};
    std::uint64_t v = std::uint64_t{2} << 30u; // 2 in Q30
    for (std::size_t i = 0; i < r.size(); ++i) {
        v = isqrt64(v << 30u);
        r[i] = v;
    }
    return r;
}
constexpr std::array<std::uint64_t, 16> kRoots = make_roots();

// log2 of x (Q16, above 0) in Q16: x = 2^n m with m from 1 to 2, then m squared again and again,
// each square past 2 a bit of the fraction.
std::int64_t log2_q16(std::int64_t x) noexcept {
    int top = 0;
    for (std::int64_t v = x; v > 1; v >>= 1) {
        ++top;
    }
    std::int64_t result = std::int64_t{top - 16} * 65536;
    std::uint64_t m = top <= 30 ? static_cast<std::uint64_t>(x) << static_cast<unsigned>(30 - top)
                                : static_cast<std::uint64_t>(x) >> static_cast<unsigned>(top - 30);
    for (int bit = 15; bit >= 0; --bit) {
        m = (m * m) >> 30u;
        if (m >= (std::uint64_t{2} << 30u)) {
            m >>= 1u;
            result += std::int64_t{1} << static_cast<unsigned>(bit);
        }
    }
    return result;
}

// 2 to the power y (Q16, either sign) in Q16: its whole part a shift, its fraction the product of
// the roots its bits stand for.
std::int64_t exp2_q16(std::int64_t y) noexcept {
    const std::int64_t whole = y >= 0 ? y / 65536 : -((-y + 65535) / 65536); // rounded down
    const std::int64_t frac = y - whole * 65536;                             // 0..65535
    std::uint64_t p = std::uint64_t{1} << 30u;
    for (int bit = 15; bit >= 0; --bit) {
        if ((frac >> static_cast<unsigned>(bit)) & 1) {
            p = (p * kRoots[static_cast<std::size_t>(15 - bit)]) >> 30u;
        }
    }
    // p is 2^frac in Q30: Q16 is p >> 14, then times 2^whole.
    const std::int64_t shift = whole - 14;
    if (shift >= 0) {
        return shift > 20 ? kMaxPowQ16
                          : static_cast<std::int64_t>(p << static_cast<unsigned>(shift));
    }
    return shift < -62 ? 0 : static_cast<std::int64_t>(p >> static_cast<unsigned>(-shift));
}

// The S-curve 3t^2 - 2t^3 of t (Q16, 0 to 1), Q16: flat at both ends, so a swell made of it has no
// corner where it starts, peaks or ends.
constexpr std::int64_t smooth_q16(std::int64_t t) noexcept {
    return (t * t * (3 * std::int64_t{kUnity} - 2 * t)) >> 32;
}

// The grid a tracked filter reads the voice's pitch ratio on (Q16: 1/1024), so a glide works its
// power and sets the filter again only once the ratio has moved.
constexpr std::int64_t kTrackGrid = 64;

// A centred wave's value at `phase` (the square's is the voice's own, with its duty).
std::int32_t wave_at(Wave w, std::uint32_t phase) noexcept {
    switch (w) {
    case Wave::Square:
    case Wave::Noise:
        break;
    case Wave::Saw:
        return std::max(-32767, static_cast<std::int32_t>(phase >> 16u) - 32768);
    case Wave::Triangle: {
        const auto x = static_cast<std::int32_t>(phase >> 15u); // 0..131071
        return std::max(-32767, x < 65536 ? x - 32768 : 98303 - x);
    }
    case Wave::Sine:
        return static_cast<std::int32_t>(sine_q31(phase) >> 16);
    }
    return 0;
}

} // namespace

const std::array<std::int16_t, kSineSize + 1>& sine_table() noexcept {
    return kSine;
}

std::int64_t sine_q31(std::uint32_t phase) noexcept {
    const std::size_t i = phase >> 22u; // 10 bits: the entry
    const std::int64_t frac = (phase >> 6u) & 0xffffu;
    const std::int64_t a = kSine[i];
    const std::int64_t b = kSine[i + 1];
    return a * 65536 + (b - a) * frac;
}

std::int64_t pow_q16(std::int64_t x, std::int32_t p) noexcept {
    if (x <= 0) {
        return 1;
    }
    if (p == 0) {
        return kUnity;
    }
    if (p == kUnity) {
        return std::clamp<std::int64_t>(x, 1, kMaxPowQ16);
    }
    const std::int64_t y = log2_q16(x) * std::clamp(p, 0, kMaxCurvePower);
    // Rounded down either way, as a shift would: the same on every compiler.
    const std::int64_t y16 = y >= 0 ? y / 65536 : -((-y + 65535) / 65536);
    return std::clamp<std::int64_t>(exp2_q16(y16), 1, kMaxPowQ16);
}

// ---- The filter ----

void Svf::set_cutoff(std::int32_t mhz) noexcept {
    mhz_ = std::clamp(mhz, kMinCutoffMhz, kMaxCutoffMhz);
    // g = tan(pi fc / fs), from the table: pi fc / fs is fc / (2 fs) of a whole cycle.
    const auto phase = static_cast<std::uint32_t>((static_cast<std::uint64_t>(mhz_) << 31u) /
                                                  (std::uint64_t{kSampleRate} * 1000u));
    const std::int64_t s = sine_q31(phase);
    const std::int64_t c = sine_q31(phase + (1u << 30u));
    const std::int64_t g = s * kOneQ28 / c;
    const std::int64_t den = kOneQ28 + ((g * (g + kRoot2Q28)) >> 28);
    a1_ = (std::int64_t{1} << 56) / den;
    a2_ = (g * a1_) >> 28;
    a3_ = (g * a2_) >> 28;
}

void Svf::tick(std::int64_t x, std::int64_t& v1, std::int64_t& v2) noexcept {
    const std::int64_t v3 = x - ic2_;
    v1 = (a1_ * ic1_ + a2_ * v3) >> 28;
    v2 = ic2_ + ((a2_ * ic1_ + a3_ * v3) >> 28);
    ic1_ = 2 * v1 - ic1_;
    ic2_ = 2 * v2 - ic2_;
}

std::int32_t Svf::low(std::int32_t x) noexcept {
    std::int64_t v1 = 0;
    std::int64_t v2 = 0;
    tick(std::int64_t{x} * 256, v1, v2);
    return static_cast<std::int32_t>(v2 >> 8);
}

std::int32_t Svf::high(std::int32_t x) noexcept {
    const std::int64_t xi = std::int64_t{x} * 256;
    std::int64_t v1 = 0;
    std::int64_t v2 = 0;
    tick(xi, v1, v2);
    return static_cast<std::int32_t>((xi - ((kRoot2Q28 * v1) >> 28) - v2) >> 8);
}

void Svf::settle(std::int32_t x) noexcept {
    ic1_ = 0;
    ic2_ = std::int64_t{x} * 256;
}

// ---- The continuous voice ----

std::int32_t Glide::value() const noexcept {
    if (t >= kGlideSamples) {
        return to;
    }
    return static_cast<std::int32_t>(from + (std::int64_t{to} - from) * t / kGlideSamples);
}

void Glide::set(std::int32_t target) noexcept {
    from = value();
    to = target;
    t = 0;
}

void Glide::jump(std::int32_t target) noexcept {
    from = target;
    to = target;
    t = kGlideSamples;
}

std::int32_t Glide::next() noexcept {
    const std::int32_t v = value();
    if (t < kGlideSamples) {
        ++t;
    }
    return v;
}

void ContinuousVoice::start(const Recipe& recipe, std::uint32_t seed, std::int32_t pitch,
                            std::int32_t gain, const EngineTune& tune, std::int32_t rpm) noexcept {
    // A twin plays the recipe's voices twice, the second engine's after the first's.
    const int per_engine =
        static_cast<int>(std::min<std::size_t>(recipe.voices.size(), kMaxRecipeVoices));
    tune_ = tune;
    tune_.engines = std::clamp(tune.engines, 1, kMaxEngines);
    count_ = per_engine * tune_.engines;
    for (int k = 0; k < count_; ++k) {
        VoiceState& s = voices_[static_cast<std::size_t>(k)];
        s = VoiceState{};
        s.v = recipe.voices[static_cast<std::size_t>(k % per_engine)];
        s.engine = k / per_engine;
        s.step_from = phase_step(s.v.pitch.from);
        s.step_to = phase_step(s.v.pitch.to);
        s.edge = static_cast<std::uint32_t>(static_cast<std::uint64_t>(s.v.duty) << 16u);
        // Centred (owner, 2026-12-19): full scale twice from low to high, as at half duty, moved
        // down by its mean, so a pulse at any duty has no offset: its high part times the duty
        // equals its low part times the rest.
        const auto down =
            static_cast<std::int32_t>((std::int64_t{2 * 32767} * s.v.duty + 32768) >> 16);
        s.high = 2 * 32767 - down;
        s.low = -down;
        s.release = std::max(s.v.envelope.release, kMinReleaseSamples);
        // Each voice's own noise, the same every time for the same seed.
        s.noise = static_cast<std::uint32_t>(
            splitmix64((std::uint64_t{seed} << 8u) + static_cast<std::uint64_t>(k)));
        if (s.noise == 0) {
            s.noise = 1;
        }
        // And its own roughness, apart from its noise.
        s.rough_rng = seed_of((std::uint64_t{seed} << 8u) + 0x80u + static_cast<std::uint64_t>(k));
    }
    now_ = 0;
    over_ = 0;
    released_ = false;
    pitch_.jump(std::clamp(pitch, kMinPitchRatio, kMaxPitchRatio));
    gain_.jump(std::clamp(gain, 0, kMaxLiveGain));
    rpm_.jump(std::clamp(rpm, kMinPitchRatio, kMaxPitchRatio));
    highcut_ = recipe.highcut > 0 ? std::clamp(recipe.highcut, kMinCutoffMhz, kMaxCutoffMhz) : 0;
    highcut_scale_.jump(std::clamp(tune.highcut, kMinHighcutScale, kMaxHighcutScale));
    level_.jump(std::clamp(tune.level, 0, kUnity));
    cut_ = {};
    tune_voices();
}

std::int32_t ContinuousVoice::highcut() const noexcept {
    if (highcut_ == 0) {
        return 0;
    }
    const std::int64_t c = (std::int64_t{highcut_} * highcut_scale_.value()) >> 16;
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(c, kMinCutoffMhz, kMaxCutoffMhz));
}

void ContinuousVoice::tune_voices() noexcept {
    for (int k = 0; k < count_; ++k) {
        VoiceState& s = voices_[static_cast<std::size_t>(k)];
        s.prop_scale = kUnity;
        if (s.v.prop != 0 && tune_.prop_mhz > 0 && s.v.pitch.from > 0) {
            // The plane's blade-pass times the voice's multiple, over its own pitch.
            s.prop_scale = std::int64_t{tune_.prop_mhz} * s.v.prop / s.v.pitch.from;
        }
    }
}

void ContinuousVoice::set_pitch(std::int32_t ratio) noexcept {
    pitch_.set(std::clamp(ratio, kMinPitchRatio, kMaxPitchRatio));
}

void ContinuousVoice::set_gain(std::int32_t gain) noexcept {
    gain_.set(std::clamp(gain, 0, kMaxLiveGain));
}

void ContinuousVoice::set_rpm(std::int32_t share) noexcept {
    rpm_.set(std::clamp(share, kMinPitchRatio, kMaxPitchRatio));
}

void ContinuousVoice::set_tune(const EngineTune& tune) noexcept {
    const int engines = tune_.engines;
    tune_ = tune;
    tune_.engines = engines;
    tune_voices();
    const std::int32_t scale = std::clamp(tune.highcut, kMinHighcutScale, kMaxHighcutScale);
    if (scale != highcut_scale_.to) {
        highcut_scale_.set(scale); // the tuning's sound.engine_highcut moved: glide there
    }
    if (const std::int32_t level = std::clamp(tune.level, 0, kUnity); level != level_.to) {
        level_.set(level);
    }
}

void ContinuousVoice::release() noexcept {
    for (int k = 0; k < count_; ++k) {
        VoiceState& s = voices_[static_cast<std::size_t>(k)];
        s.off_at = std::min(s.off_at, now_);
    }
    released_ = true;
}

void ContinuousVoice::finish_by(std::int64_t end) noexcept {
    for (int k = 0; k < count_; ++k) {
        VoiceState& s = voices_[static_cast<std::size_t>(k)];
        const std::int64_t room = end - s.v.start; // the voice's time before the end
        std::int64_t at = end - s.release;
        if (at <= s.v.start && room > 1) {
            // Its release doesn't fit after its start: it fades over its second half instead, so
            // it's still heard and still ends by `end` (a loop's preview shorter than its release;
            // a one-shot like that is a recipe mistake).
            at = s.v.start + room / 2;
            s.release = static_cast<std::int32_t>(end - at);
        }
        s.off_at = std::min(s.off_at, at);
    }
}

bool ContinuousVoice::finished() const noexcept {
    for (int k = 0; k < count_; ++k) {
        if (!voices_[static_cast<std::size_t>(k)].done) {
            return false;
        }
    }
    return true;
}

std::int32_t ContinuousVoice::sample(VoiceState& s, std::int64_t pitch, std::int64_t rpm) noexcept {
    if (s.done) {
        return 0;
    }
    const RecipeVoice& v = s.v;
    const std::int64_t t = now_ - v.start; // samples into the voice
    std::int64_t level = 0;
    if (now_ >= s.off_at) {
        if (!s.letting_go) {
            s.letting_go = true;
            const std::int64_t at = s.off_at - v.start;
            s.off_level = at >= 0 ? static_cast<std::int32_t>(envelope_at(v.envelope, at)) : 0;
        }
        const std::int64_t gone = now_ - s.off_at;
        if (s.off_level == 0 || gone >= s.release) {
            s.done = true; // let go before it began, at silence, or its release is over
            return 0;
        }
        level = std::int64_t{s.off_level} * (s.release - gone) / s.release;
    } else {
        if (t < 0) {
            return 0; // not begun yet
        }
        level = envelope_at(v.envelope, t);
    }

    // The engine (design/sound.md, Engine lines): its speed, the second of a twin a little higher;
    // the rpm factor (or the plane's prop, for a prop voice); and a whine's own curve. Each step is
    // skipped when it would change nothing, so a sound with none of them plays exactly as before.
    if (s.engine != 0 && tune_.detune != 0) {
        rpm = (rpm * (kUnity + tune_.detune)) >> 16;
    }
    if ((v.follow != kUnity || v.swell != 0) && rpm != s.curve_rpm) {
        s.curve_rpm = rpm;
        s.follow_by = pow_q16(rpm, v.follow);
        s.swell_by = std::min<std::int64_t>(kUnity, pow_q16(rpm, v.swell));
    }
    std::int64_t ratio = pitch;
    const bool plane_prop = v.prop != 0 && tune_.prop_mhz > 0;
    if (plane_prop) {
        ratio = (ratio * s.prop_scale) >> 16;
    } else if (tune_.rpm_factor != kUnity) {
        ratio = (ratio * tune_.rpm_factor) >> 16;
    }
    if (v.follow != kUnity) {
        ratio = (ratio * s.follow_by) >> 16;
    } else if (rpm != kUnity) {
        ratio = (ratio * rpm) >> 16;
    }

    // The wave: the pitch slide's phase step, times the live ratio.
    const std::int64_t step = (slide_at(s.step_from, s.step_to, v.pitch.over, t) * ratio) >> 16;
    std::int32_t x = 0;
    if (v.wave == Wave::Noise) {
        if (!s.begun || v.pitch.from == 0) {
            s.held = next_noise(s.noise);
        } else {
            s.noise_clock += static_cast<std::uint64_t>(step);
            if (s.noise_clock >> 32u != 0) {
                s.noise_clock &= 0xffffffffu; // it changes at most once a sample
                s.held = next_noise(s.noise);
            }
        }
        x = s.held;
    } else {
        x = v.wave == Wave::Square ? (s.phase < s.edge ? s.high : s.low) : wave_at(v.wave, s.phase);
        const std::uint32_t was = s.phase;
        s.phase += static_cast<std::uint32_t>(std::clamp<std::int64_t>(step, 0, 0x7fffffff));
        if (v.rough != 0 && v.bark == 0 && s.phase < was) {
            // A new cycle of the tone: its own level.
            s.rough_level =
                kUnity - static_cast<std::int32_t>(
                             (std::int64_t{v.rough} * (next_noise(s.rough_rng) + 32767)) / 65534);
        }
    }
    s.begun = true;

    // A tracked filter's cutoff follows the voice's own pitch ratio to its power, so a tone keeps
    // its colour as the rpm moves (owner, 2026-12-20); an untracked one is as written.
    const auto cutoff_at = [&](const RecipeFilter& f, int which) {
        const std::int64_t written = slide_at(f.cutoff.from, f.cutoff.to, f.cutoff.over, t);
        if (f.track == 0) {
            return static_cast<std::int32_t>(written);
        }
        const std::int64_t on_grid = ratio - ratio % kTrackGrid;
        auto& at = s.track_at[static_cast<std::size_t>(which)];
        auto& by = s.track_by[static_cast<std::size_t>(which)];
        if (on_grid != at) {
            at = on_grid;
            by = pow_q16(on_grid, f.track);
        }
        return static_cast<std::int32_t>(
            std::clamp<std::int64_t>((written * by) >> 16, kMinCutoffMhz, kMaxCutoffMhz));
    };
    if (v.lowpass.on) {
        const std::int32_t c = cutoff_at(v.lowpass, 0);
        if (c != s.lowpass.cutoff()) {
            s.lowpass.set_cutoff(c);
        }
        x = s.lowpass.low(x);
    }
    if (v.highpass.on) {
        const std::int32_t c = cutoff_at(v.highpass, 1);
        if (c != s.highpass.cutoff()) {
            s.highpass.set_cutoff(c);
        }
        x = s.highpass.high(x);
    }
    std::int64_t shaped = (std::int64_t{x} * level) >> 16;
    const bool soft_bark = v.bark != 0 && v.bark_rise != 0;
    if (v.bark != 0) {
        // The exhaust bark: a swell each cycle, full at its start and falling away (squared) over
        // its width, down by its depth. Its rate follows the engine's speed as the crank does.
        std::int64_t crank = pitch;
        if (tune_.rpm_factor != kUnity) {
            crank = (crank * tune_.rpm_factor) >> 16;
        }
        if (rpm != kUnity) {
            crank = (crank * rpm) >> 16;
        }
        const std::int64_t into = s.bark_phase >> 16u; // 0..65535
        std::int64_t swell = 0;
        if (!soft_bark) {
            if (into < v.bark_width) {
                const std::int64_t left = ((v.bark_width - into) << 16) / v.bark_width; // 1 to 0
                swell = (left * left) >> 16;
            }
        } else {
            // A soft bark (owner, 2026-12-20): an S-curve up over its rise, another down over its
            // width, so it thumps rather than sizzles. Its roughness sets each swell's height, and
            // the level between swells stays steady: a new stroke's level brings no edge either.
            if (into < v.bark_rise) {
                swell = smooth_q16((into << 16) / v.bark_rise);
            } else if (into < v.bark_rise + v.bark_width) {
                swell = smooth_q16(kUnity - (((into - v.bark_rise) << 16) / v.bark_width));
            }
            if (v.rough != 0) {
                swell = (swell * s.rough_level) >> 16;
            }
        }
        const std::int64_t bark = kUnity - v.bark_depth + ((v.bark_depth * swell) >> 16);
        shaped = (shaped * bark) >> 16;
        const std::uint32_t was = s.bark_phase;
        s.bark_phase += static_cast<std::uint32_t>(
            std::clamp<std::int64_t>((phase_step(v.bark) * crank) >> 16, 0, 0x7fffffff));
        if (v.rough != 0 && s.bark_phase < was) {
            // A new firing stroke: its own strength.
            s.rough_level =
                kUnity - static_cast<std::int32_t>(
                             (std::int64_t{v.rough} * (next_noise(s.rough_rng) + 32767)) / 65534);
        }
    }
    if (v.rough != 0 && !soft_bark) {
        shaped = (shaped * s.rough_level) >> 16;
    }
    if (v.swell != 0) {
        shaped = (shaped * s.swell_by) >> 16;
    }
    return static_cast<std::int32_t>((shaped * v.gain) >> 16);
}

std::int64_t ContinuousVoice::cut(std::int64_t sum) noexcept {
    if (highcut_ <= 0) {
        return sum;
    }
    // The high-cut: two low-passes in a row, 24 dB an octave (skipped with no `highcut` line, so
    // every other sound plays exactly as before).
    const std::int64_t scaled = (std::int64_t{highcut_} * highcut_scale_.next()) >> 16;
    const auto c =
        static_cast<std::int32_t>(std::clamp<std::int64_t>(scaled, kMinCutoffMhz, kMaxCutoffMhz));
    if (c != cut_[0].cutoff()) {
        cut_[0].set_cutoff(c);
        cut_[1].set_cutoff(c);
    }
    return cut_[1].low(cut_[0].low(static_cast<std::int32_t>(sum)));
}

void ContinuousVoice::render_hurt(std::int16_t* out, int count,
                                  std::array<EngineFault, kMaxEngines>& faults,
                                  const std::array<std::int64_t, kMaxEngines>& turns,
                                  std::uint32_t dead, int& at) noexcept {
    const auto engines = static_cast<std::size_t>(tune_.engines);
    for (int i = 0; i < count; ++i) {
        if (at == 0) {
            for (std::size_t e = 0; e < engines; ++e) {
                faults[e].control();
            }
        }
        at = (at + 1) % kFaultBlock;
        const std::int64_t ratio = pitch_.next();
        const std::int64_t rpm = rpm_.next();
        const std::int64_t gain = gain_.next();
        std::array<std::int64_t, kMaxEngines> level{};
        std::array<std::int64_t, kMaxEngines> speed{};
        std::int64_t extra = 0;
        for (std::size_t e = 0; e < engines; ++e) {
            EngineFault& f = faults[e];
            level[e] = f.level(((dead >> e) & 1u) != 0);
            // (its slowest: a stopped one is silent by then)
            speed[e] = std::max<std::int64_t>(kUnity / 32, (rpm * f.turns()) >> 16);
            if (f.on()) {
                extra += f.next((turns[e] * f.turns()) >> 16);
            }
        }
        std::int64_t sum = 0;
        for (int k = 0; k < count_; ++k) {
            VoiceState& s = voices_[static_cast<std::size_t>(k)];
            const auto e = static_cast<std::size_t>(s.engine);
            sum += (sample(s, ratio, speed[e]) * level[e]) >> 16;
        }
        if (tune_.engines > 1) {
            sum = (sum * kTwinGain) >> 16;
        }
        // (the recipes play about 3 dB over the model, so what goes on them does too)
        const std::int64_t loud = level_.next();
        sum = cut(sum);
        sum = loud == kUnity ? sum : (sum * loud) >> 16;
        out[i] = to16((under_ceiling(sum + extra * 5 / 4) * gain) >> 16);
        ++now_;
    }
}

void ContinuousVoice::render(std::int16_t* out, int count) noexcept {
    for (int i = 0; i < count; ++i) {
        const std::int64_t ratio = pitch_.next();
        const std::int64_t rpm = rpm_.next();
        const std::int64_t gain = gain_.next();
        std::int64_t sum = 0;
        for (int k = 0; k < count_; ++k) {
            sum += sample(voices_[static_cast<std::size_t>(k)], ratio, rpm);
        }
        if (tune_.engines > 1) {
            sum = (sum * kTwinGain) >> 16; // two engines about as loud as one
        }
        sum = cut(sum);
        if (const std::int64_t level = level_.next(); level != kUnity) {
            sum = (sum * level) >> 16;
        }
        out[i] = to16((sum * gain) >> 16);
        ++now_;
    }
}

std::vector<std::int16_t> render(const Recipe& recipe) {
    std::vector<std::int16_t> out(static_cast<std::size_t>(std::max(0, recipe.length)));
    ContinuousVoice voice;
    voice.start(recipe);
    // A one-shot ends there; a loop's preview fades out there as if the game stopped it, so its
    // WAV and picture end without a click (owner, 2026-12-19).
    voice.finish_by(recipe.length);
    voice.render(out.data(), static_cast<int>(out.size()));
    return out;
}

} // namespace wof
