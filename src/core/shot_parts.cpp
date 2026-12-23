#include "core/shot_parts.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>

#include "core/engine_model.hpp"

namespace wof::shot {
namespace {

// The report is rendered this many times over the rate, and filtered down (design/sound_guns.md,
// The shot tables), so its sharp front doesn't alias.
constexpr int kOver = 4;
constexpr std::int64_t kOverRate = std::int64_t{kSampleRate} * kOver;
// The crack: the Friedlander pulse and the blast's turbulent gas, noise moving at 4 x the centre,
// band-passed there (Q 0.8, A2: was 1.2), dying over 5 ms x s (A2: was 3), at this share of the
// pulse before the two are normalised together; the whole through a low-pass at 3 x its centre.
constexpr std::int64_t kNoiseTauUs = 5'000;
constexpr std::int64_t kNoiseMix = kUnity * 3 / 4;
constexpr std::int32_t kNoiseQ = kUnity * 4 / 5;
constexpr std::int64_t kNoiseRate = 4;
constexpr std::int64_t kToneTimes = 3;
// 20 kHz at the report's 192 kHz, in the 48 kHz terms the Svf is set in.
constexpr std::int32_t kAliasCutMhz = 20'000'000 / kOver;
// The blast's body (A2: the owner heard step A's guns as hollow plinks, with a deep scoop between
// the thump and the crack): the gas's lower roar, noise moving at the centre, low-passed at half of
// it and high-passed at a tenth, rising over 0.5 ms x s and dying over 10 ms x s, kBoomCdb under
// the crack by energy. Every gun's is the same stream time-scaled by its centre, as the gas is.
constexpr std::int64_t kBoomRiseUs = 500;
constexpr std::int64_t kBoomTauUs = 10'000;
constexpr std::int64_t kBoomLowDiv = 2;
constexpr std::int64_t kBoomHighDiv = 10;
constexpr std::int32_t kBoomCdb = -200;
// The thump (A2: a thud, not a tone): the knock, a sine falling from 1.6 x its pitch to it (a
// glide dying over 3 ms), rising over 1 ms and dying over 25 ms; under it the airframe's body,
// noise from half the knock to 2.5 x it, rising over 1 ms and dying over 20 ms; and a broad panel
// rattle, noise band-passed at 380 Hz (Q 1) dying over 25 ms. Each at its share by energy: the
// body 2 dB and the rattle 4 dB under the knock.
constexpr int kKnockRise = 48;
constexpr std::int64_t kKnockTau = 1'200;
constexpr std::int64_t kGlideTau = 144;
constexpr std::int64_t kGlideStart = kUnity * 3 / 5; // over the knock's pitch, Q16
constexpr std::int64_t kThumpBodyTau = 960;
constexpr std::int64_t kThumpBodyLow = 5; // x the knock / 2: 2.5 x
constexpr std::int32_t kThumpBodyCdb = -200;
constexpr std::int32_t kRattleMhz = 380'000;
constexpr std::int32_t kRattleQ = kUnity;
constexpr std::int64_t kRattleTau = 1'200;
constexpr std::int32_t kRattleCdb = -400;
// The level each of the thump's parts is brought to before they're summed (any will do: the whole
// is brought to its level after).
constexpr std::int64_t kPartLevel = 4'096;
// e^-y of y in Q30 (0 to 1), as Q30: its series to y^7 (as core/engine_model.cpp's).
std::int64_t exp_neg_q30(std::int64_t y) noexcept {
    y = std::clamp<std::int64_t>(y, 0, kQ30);
    std::int64_t t = kQ30 - y / 7;
    for (const std::int64_t k : {6, 5, 4, 3, 2, 1}) {
        t = kQ30 - ((y * t) >> 30) / k;
    }
    return t;
}

} // namespace

std::int64_t decay_of(std::int64_t tau_q8) noexcept {
    return exp_neg_q30((kQ30 << 8) / std::max<std::int64_t>(tau_q8, 256));
}

std::uint64_t id_hash(std::string_view id) noexcept {
    Fnv1a h;
    for (const char c : id) {
        h.add_byte(static_cast<std::uint8_t>(c));
    }
    return h.value();
}

std::int64_t ratio_pow(std::int64_t num, std::int64_t den, std::int32_t p) noexcept {
    return pow_q16(std::max<std::int64_t>(1, num * kUnity / std::max<std::int64_t>(den, 1)), p);
}

std::int64_t scale_of(std::int64_t energy_j) noexcept {
    return ratio_pow(std::max<std::int64_t>(1, energy_j), kRefEnergyJ, kUnity / 3);
}

std::uint64_t isqrt(std::uint64_t x) noexcept {
    // Bit by bit.
    std::uint64_t r = 0;
    std::uint64_t bit = std::uint64_t{1} << 62u;
    while (bit > x) {
        bit >>= 2u;
    }
    while (bit != 0) {
        if (x >= r + bit) {
            x -= r + bit;
            r = (r >> 1u) + bit;
        } else {
            r >>= 1u;
        }
        bit >>= 2u;
    }
    return r;
}

void normalise(std::vector<std::int64_t>& x, std::int64_t level) noexcept {
    std::uint64_t sum = 0;
    for (const std::int64_t v : x) {
        const auto a = static_cast<std::uint64_t>(std::min<std::int64_t>(v < 0 ? -v : v, 1 << 22));
        sum += a * a;
    }
    // 16 times the RMS, for its last bits.
    const auto rms16 = static_cast<std::int64_t>(isqrt(sum * 256u / kLevelSamples));
    if (rms16 == 0) {
        return;
    }
    const std::int64_t scale = level * 16 * kUnity / rms16;
    for (std::int64_t& v : x) {
        v = (v * scale) / kUnity;
    }
}

std::uint64_t energy_of(const std::vector<std::int64_t>& x, std::size_t from) noexcept {
    std::uint64_t sum = 0;
    for (std::size_t i = from; i < x.size(); ++i) {
        const auto a =
            static_cast<std::uint64_t>(std::min<std::int64_t>(x[i] < 0 ? -x[i] : x[i], 1 << 22));
        sum += a * a;
    }
    return sum;
}

std::int64_t peak_of(const std::vector<std::int64_t>& x) noexcept {
    std::int64_t top = 0;
    for (const std::int64_t v : x) {
        top = std::max(top, v < 0 ? -v : v);
    }
    return top;
}

void normalise_peak(std::vector<std::int64_t>& x, std::int64_t peak) noexcept {
    const std::int64_t top = peak_of(x);
    if (top == 0) {
        return;
    }
    const std::int64_t scale = peak * kUnity / top;
    for (std::int64_t& v : x) {
        v = (v * scale) / kUnity;
    }
}

std::int64_t rise_samples(std::int64_t s_q16) noexcept {
    return std::max<std::int64_t>(1, kRiseUs * s_q16 * kSampleRate / (kUnity * 1'000'000LL));
}

void rise(std::vector<std::int64_t>& x, std::size_t from, std::int64_t up) noexcept {
    const auto count = static_cast<std::int64_t>(x.size() - std::min(from, x.size()));
    for (std::int64_t i = 0; i < std::min(up, count); ++i) {
        const std::int64_t w = i * kUnity / up;
        const std::int64_t step = (((w * w) >> 16) * (3 * kUnity - 2 * w)) >> 16;
        std::int64_t& v = x[from + static_cast<std::size_t>(i)];
        v = (v * step) >> 16;
    }
}

Svf cut_at(std::int64_t mhz) noexcept {
    Svf f;
    f.set_cutoff(static_cast<std::int32_t>(mhz));
    return f;
}

void fade_out(Samples& x, std::size_t tail) noexcept {
    for (std::size_t i = 0; i < tail; ++i) {
        std::int64_t& v = x[x.size() - 1 - i];
        v = (v * smooth(static_cast<std::int64_t>(i) * kUnity / static_cast<std::int64_t>(tail))) >>
            16;
    }
}

void ease(Samples& x, std::int64_t most, int reach) {
    const std::int64_t knee = std::max<std::int64_t>(1, most / 2);
    const std::size_t n = x.size();
    const auto r = static_cast<std::size_t>(std::max(1, reach));
    // The least gain any sample within reach needs, least[i + r] for x[i] on (Q16); then each
    // sample's is the mean of those within reach of it, so never more than its own needs.
    std::vector<std::int64_t> least(n + r, kUnity);
    for (std::size_t i = 0; i < n; ++i) {
        const std::int64_t a = x[i] < 0 ? -x[i] : x[i];
        if (a > knee) {
            const std::int64_t over = a - knee;
            const std::int64_t need = (knee + over * knee / (over + knee)) * kUnity / a;
            for (std::size_t k = i; k <= i + r && k < least.size(); ++k) {
                least[k] = std::min(least[k], need);
            }
        }
    }
    std::int64_t sum = 0;
    for (std::size_t k = 0; k < r; ++k) {
        sum += least[k];
    }
    for (std::size_t i = 0; i < n; ++i) {
        sum += least[i + r];
        x[i] = (x[i] * (sum / static_cast<std::int64_t>(r + 1))) >> 16;
        sum -= least[i];
    }
}

void render_report(std::vector<std::int64_t>& out, std::size_t from, std::int32_t mhz,
                   std::int64_t s_q16, std::uint32_t seed) {
    const std::size_t count = out.size() - from;
    // The Friedlander pulse: T = 1 / (2 pi centre) at 192 kHz, Q8; done by 14 T.
    const std::int64_t t_q8 =
        std::max<std::int64_t>(256, 49'152'000'000'000'000LL / (6'283'185LL * mhz));
    const std::int64_t d = decay_of(t_q8);
    const std::int64_t end_q8 = 14 * t_q8;
    // The gas noise: its values kNoiseRate x the centre apart, a straight line between them.
    const std::int64_t tau_n_q8 = kNoiseTauUs * s_q16 * kOverRate * 256 / (kUnity * 1'000'000LL);
    const std::int64_t dn = decay_of(tau_n_q8);
    const std::int64_t inc = (std::int64_t{mhz} * kNoiseRate << 32) / (kOverRate * 1000);
    Resonator band;
    band.set(mhz / kOver, kNoiseQ);
    Svf tone;
    tone.set_cutoff(static_cast<std::int32_t>(
        std::min<std::int64_t>(std::int64_t{mhz} * kToneTimes / kOver, kMaxCutoffMhz)));
    std::array<Svf, 2> alias{};
    for (Svf& a : alias) {
        a.set_cutoff(kAliasCutMhz);
    }
    std::uint32_t rng = seed;
    std::int32_t prev = 0;
    std::int32_t next = noise(rng);
    std::int64_t phase = 0;
    std::int64_t env = kQ30;
    std::int64_t env_n = kQ30;
    std::int64_t sum = 0;
    const std::int64_t n4 = static_cast<std::int64_t>(count) * kOver;
    for (std::int64_t i = 0; i < n4; ++i) {
        std::int64_t f = 0;
        if (i * 256 < end_q8) {
            const std::int64_t x = kQ30 - (i * 256 * kQ30) / t_q8;
            f = ((x * env) >> 30) >> 15; // +-32768 at the pulse's top
            env = (env * d) >> 30;
        }
        phase += inc;
        if (phase >= (std::int64_t{1} << 32)) {
            phase -= std::int64_t{1} << 32;
            prev = next;
            next = noise(rng);
        }
        const std::int64_t frac = phase >> 16;
        const std::int64_t nz = prev + (((std::int64_t{next} - prev) * frac) >> 16);
        const auto gas =
            static_cast<std::int32_t>(std::clamp<std::int64_t>((nz * env_n) >> 30, -32768, 32767));
        env_n = (env_n * dn) >> 30;
        const std::int64_t b = band.band(gas);
        const auto x = static_cast<std::int32_t>(
            std::clamp<std::int64_t>(f + ((b * kNoiseMix) >> 16), -(1 << 20), 1 << 20));
        sum += alias[1].low(alias[0].low(tone.low(x)));
        if (i % kOver == kOver - 1) {
            out[from + static_cast<std::size_t>(i / kOver)] = sum / kOver;
            sum = 0;
        }
    }

    // The crack's start (decided 45): up from nothing over kRiseUs x s, before it's brought to its
    // level.
    rise(out, from, rise_samples(s_q16));

    // The body (at 48 kHz: it's all well under 20 kHz), set against the crack by energy.
    std::vector<std::int64_t> boom(count, 0);
    const std::int64_t rise =
        std::max<std::int64_t>(1, kBoomRiseUs * s_q16 * kSampleRate / (kUnity * 1'000'000LL));
    const std::int64_t db =
        decay_of(kBoomTauUs * s_q16 * kSampleRate * 256 / (kUnity * 1'000'000LL));
    const std::int64_t binc = (std::int64_t{mhz} << 32) / (std::int64_t{kSampleRate} * 1000);
    Svf low;
    low.set_cutoff(static_cast<std::int32_t>(mhz / kBoomLowDiv));
    Svf high;
    high.set_cutoff(static_cast<std::int32_t>(mhz / kBoomHighDiv));
    std::uint32_t brng = seed_of(std::uint64_t{seed} ^ 0x626f6f6dull);
    std::int32_t bprev = 0;
    std::int32_t bnext = noise(brng);
    std::int64_t bphase = 0;
    std::int64_t benv = kQ30;
    for (std::size_t i = 0; i < count; ++i) {
        bphase += binc;
        if (bphase >= (std::int64_t{1} << 32)) {
            bphase -= std::int64_t{1} << 32;
            bprev = bnext;
            bnext = noise(brng);
        }
        const std::int64_t nz = bprev + (((std::int64_t{bnext} - bprev) * (bphase >> 16)) >> 16);
        const auto ii = static_cast<std::int64_t>(i);
        const std::int64_t shape = ii < rise ? benv * ii / rise : benv;
        if (ii >= rise) {
            benv = (benv * db) >> 30;
        }
        boom[i] = high.high(low.low(static_cast<std::int32_t>((nz * shape) >> 30)));
    }
    const std::uint64_t crack_rms = isqrt(energy_of(out, from));
    const std::uint64_t boom_rms = isqrt(energy_of(boom, 0));
    if (boom_rms == 0) {
        return;
    }
    const auto scale = static_cast<std::int64_t>(static_cast<std::uint64_t>(gain_of_cdb(kBoomCdb)) *
                                                 crack_rms / boom_rms);
    for (std::size_t i = 0; i < count; ++i) {
        out[from + i] += (boom[i] * scale) >> 16;
    }
}

void render_thump(std::vector<std::int64_t>& out, std::size_t from, std::int32_t knock_mhz,
                  std::uint32_t seed) {
    const std::size_t count = out.size() - from;
    std::vector<std::int64_t> knock(count, 0);
    std::vector<std::int64_t> body(count, 0);
    std::vector<std::int64_t> rattle(count, 0);
    const std::int64_t step = phase_step(knock_mhz);
    const std::int64_t dk = decay_of(kKnockTau * 256);
    const std::int64_t dg = decay_of(kGlideTau * 256);
    const std::int64_t db = decay_of(kThumpBodyTau * 256);
    const std::int64_t dr = decay_of(kRattleTau * 256);
    Svf body_low;
    body_low.set_cutoff(static_cast<std::int32_t>(std::int64_t{knock_mhz} * kThumpBodyLow / 2));
    Svf body_high;
    body_high.set_cutoff(knock_mhz / 2);
    Resonator panel;
    panel.set(kRattleMhz, kRattleQ);
    std::uint32_t rng = seed;
    std::uint32_t phase = 0;
    std::int64_t env = kQ30;
    std::int64_t glide = kQ30;
    std::int64_t benv = kQ30;
    std::int64_t renv = kQ30;
    for (std::size_t i = 0; i < count; ++i) {
        const auto ii = static_cast<std::int64_t>(i);
        // The knock, gliding down onto its pitch.
        const std::int64_t shape = ii < kKnockRise ? env * ii / kKnockRise : env;
        knock[i] = ((sine_q31(phase) >> 16) * shape) >> 30;
        phase += static_cast<std::uint32_t>(step + ((((step * kGlideStart) >> 16) * glide) >> 30));
        glide = (glide * dg) >> 30;
        if (ii >= kKnockRise) {
            env = (env * dk) >> 30;
        }
        // The airframe's body.
        const std::int64_t bshape = ii < kKnockRise ? benv * ii / kKnockRise : benv;
        body[i] =
            body_high.high(body_low.low(static_cast<std::int32_t>((noise(rng) * bshape) >> 30)));
        if (ii >= kKnockRise) {
            benv = (benv * db) >> 30;
        }
        // The panels' rattle.
        rattle[i] = panel.band(static_cast<std::int32_t>((noise(rng) * renv) >> 30));
        renv = (renv * dr) >> 30;
    }
    normalise(knock, kPartLevel);
    normalise(body, (kPartLevel * gain_of_cdb(kThumpBodyCdb)) >> 16);
    normalise(rattle, (kPartLevel * gain_of_cdb(kRattleCdb)) >> 16);
    for (std::size_t i = 0; i < count; ++i) {
        out[from + i] = knock[i] + body[i] + rattle[i];
    }
}

} // namespace wof::shot
