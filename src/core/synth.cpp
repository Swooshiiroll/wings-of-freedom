#include "core/synth.hpp"

#include <algorithm>
#include <cstddef>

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

std::int32_t ContinuousVoice::Glide::value() const noexcept {
    if (t >= kGlideSamples) {
        return to;
    }
    return static_cast<std::int32_t>(from + (std::int64_t{to} - from) * t / kGlideSamples);
}

void ContinuousVoice::Glide::set(std::int32_t target) noexcept {
    from = value();
    to = target;
    t = 0;
}

void ContinuousVoice::Glide::jump(std::int32_t target) noexcept {
    from = target;
    to = target;
    t = kGlideSamples;
}

std::int32_t ContinuousVoice::Glide::next() noexcept {
    const std::int32_t v = value();
    if (t < kGlideSamples) {
        ++t;
    }
    return v;
}

void ContinuousVoice::start(const Recipe& recipe, std::uint32_t seed, std::int32_t pitch,
                            std::int32_t gain) noexcept {
    count_ = static_cast<int>(std::min<std::size_t>(recipe.voices.size(), kMaxRecipeVoices));
    for (int k = 0; k < count_; ++k) {
        VoiceState& s = voices_[static_cast<std::size_t>(k)];
        s = VoiceState{};
        s.v = recipe.voices[static_cast<std::size_t>(k)];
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
    }
    now_ = 0;
    released_ = false;
    pitch_.jump(std::clamp(pitch, kMinPitchRatio, kMaxPitchRatio));
    gain_.jump(std::clamp(gain, 0, kMaxLiveGain));
}

void ContinuousVoice::set_pitch(std::int32_t ratio) noexcept {
    pitch_.set(std::clamp(ratio, kMinPitchRatio, kMaxPitchRatio));
}

void ContinuousVoice::set_gain(std::int32_t gain) noexcept {
    gain_.set(std::clamp(gain, 0, kMaxLiveGain));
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

std::int32_t ContinuousVoice::sample(VoiceState& s, std::int64_t ratio) noexcept {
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
        s.phase += static_cast<std::uint32_t>(std::clamp<std::int64_t>(step, 0, 0x7fffffff));
    }
    s.begun = true;

    if (v.lowpass.on) {
        const auto c = static_cast<std::int32_t>(
            slide_at(v.lowpass.cutoff.from, v.lowpass.cutoff.to, v.lowpass.cutoff.over, t));
        if (c != s.lowpass.cutoff()) {
            s.lowpass.set_cutoff(c);
        }
        x = s.lowpass.low(x);
    }
    if (v.highpass.on) {
        const auto c = static_cast<std::int32_t>(
            slide_at(v.highpass.cutoff.from, v.highpass.cutoff.to, v.highpass.cutoff.over, t));
        if (c != s.highpass.cutoff()) {
            s.highpass.set_cutoff(c);
        }
        x = s.highpass.high(x);
    }
    const std::int64_t shaped = (std::int64_t{x} * level) >> 16;
    return static_cast<std::int32_t>((shaped * v.gain) >> 16);
}

void ContinuousVoice::render(std::int16_t* out, int count) noexcept {
    for (int i = 0; i < count; ++i) {
        const std::int64_t ratio = pitch_.next();
        const std::int64_t gain = gain_.next();
        std::int64_t sum = 0;
        for (int k = 0; k < count_; ++k) {
            sum += sample(voices_[static_cast<std::size_t>(k)], ratio);
        }
        out[i] = saturate16((sum * gain) >> 16);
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
