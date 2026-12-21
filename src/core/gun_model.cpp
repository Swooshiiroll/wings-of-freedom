#include "core/gun_model.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <initializer_list>
#include <limits>

#include "core/engine_model.hpp"
#include "core/hash.hpp"

namespace wof {
namespace {

constexpr std::int64_t kQ30 = std::int64_t{1} << 30;
// The report is rendered this many times over the rate, and filtered down (design/sound_guns.md,
// The shot tables), so its sharp front doesn't alias.
constexpr int kOver = 4;
constexpr std::int64_t kOverRate = std::int64_t{kSampleRate} * kOver;
// A cycle at 1 rpm, in samples: 60 s.
constexpr std::int64_t kSamplesPerMinute = std::int64_t{60} * kSampleRate;

// The .303 Browning, the reference every gun's figures are over (design/sound_guns.md, The report,
// The mechanism's cycle and The calibre's weight).
constexpr std::int64_t kRefEnergyJ = 3000;
constexpr std::int64_t kRefCentreMhz = 1'600'000;
constexpr std::int64_t kRefWeightG = 10'000;
constexpr std::int64_t kRefRingMhz = 2'400'000;
constexpr std::int64_t kRefImpulseMns = 10'000;
constexpr std::int64_t kRefKnockMhz = 120'000;
constexpr std::int64_t kMinKnockMhz = 40'000;

// How loud and how shaped each part is: start values, set by ear (design/sound_guns.md, Still
// unconfirmed). Crack-led (GunLead::Crack), a part's level is its energy (a short sound is heard
// by its energy, not its peak): the RMS it would have over kLevelSamples (10 ms). The .303's
// report is at kReportLevel (sample units); the mix's dB set the mechanism and thump against it.
// kReportLevel puts a four-Hispano fit, the loudest of the step's guns together, at about -3 dBFS
// peak (The level budget in ARCADE).
constexpr std::int64_t kReportLevel = 2'131;
constexpr std::int64_t kLevelSamples = kSampleRate / 100;
// Thump-led (GunLead::Thump, the default since decided 37), the thump and the mechanism are brought
// to their peaks: the .303's mechanism peaks at kThumpLedPeak (sample units) and its thump
// kThumpLeadCdb over that (decided 30: by peak alone the long thump only drew level with the
// report's energy). kThumpLedPeak puts four Hispanos at about -3 dBFS peak, as kReportLevel does.
constexpr std::int64_t kThumpLedPeak = 3'683;
constexpr std::int32_t kThumpLeadCdb = 300;
// Thump-led's crack (decided 37: "add more crack", keeping the thump's weight): the report (its
// crack, gas and body) is brought to an energy kThumpCrackCdb over the thump's as the close mix
// hears it (and the level spread's: the report's muzzle energy against the thump's impulse). By
// energy, not peak, so it's the same balance for every gun: by peak, a big gun's long report
// carried far more energy for its peak than a .303's, and a lift of a set dB left the .303 level
// with its thump and the Hispano almost back at crack-led. The one line to change after a listen.
constexpr std::int32_t kThumpCrackCdb = 200;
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
// A mechanism event's transient: noise band-passed at its pitch (Q 1.4, A2: was 2.5, so it's a
// knock rather than a tick), rising over 0.1 ms and dying over its length / 2.5; the receiver's
// ring under it, three inharmonic modes (est.) at kRingShare of a full-scale tone's size at the
// event's level (A2: 0.05, was 0.15; pitched ringing was the plink).
constexpr std::int32_t kTransientQ = kUnity * 7 / 5;
constexpr int kAttackSamples = 5;
constexpr std::int64_t kRingShare = kUnity / 20;
constexpr int kRingRamp = 15; // 0.3 ms
struct RingMode {
    std::int64_t ratio_permille;
    std::int64_t amp; // Q16
    std::int64_t tau_permille;
};
constexpr std::array<RingMode, 3> kRingModes{
    {{1000, kUnity, 1000}, {1520, kUnity * 3 / 5, 750}, {2270, kUnity * 7 / 20, 500}}};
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
// Each table fades out over its last 3 ms, so a ring it cuts short doesn't click.
constexpr int kFadeSamples = 144;
// Each variant is within this of the gun's level (hundredths of a dB).
constexpr int kVariantCdb = 100;

// The kinds of mechanism event (design/sound_guns.md, The mechanism's cycle) for a 10 kg gun: the
// band its transient is at, its level and its length (est., set by ear).
struct EventKind {
    std::int32_t mhz;
    std::int32_t cdb;
    std::int32_t us;
};
// A2 lowered each about a quarter (they were bright ticks over a hollow middle).
constexpr EventKind kSlam{2'200'000, -200, 2000};    // a bolt home, forward and locking
constexpr EventKind kBolt{1'800'000, -100, 2500};    // a blowback's heavy bolt home
constexpr EventKind kUnlock{3'200'000, -1000, 1000}; // unlocking
constexpr EventKind kBack{1'900'000, -800, 1500};    // the bolt or breech going back
constexpr EventKind kBuffer{700'000, -500, 3000};    // the buffer, a thud
constexpr EventKind kFeed{3'800'000, -1200, 1200};   // the feed, the link's drop, a pan's step
constexpr EventKind kStep{1'500'000, -600, 2000};    // a big gun's run-out and clip step
constexpr EventKind kHeavy{500'000, -300, 4000};     // the MK 108's deep buffer
constexpr EventKind kClank{1'100'000, -200, 4000};   // the autoloader's heavy clank

struct CycleEvent {
    std::int32_t permille; // the phase, thousandths of the cycle
    EventKind kind;
};
struct ActionCycle {
    int count;
    std::array<CycleEvent, 5> events;
};
// The actions' cycles, as design/sound_guns.md has them (the shot itself, at 0, is the report).
constexpr std::array<ActionCycle, kGunActions> kCycles{{
    {4, {{{100, kUnlock}, {400, kBuffer}, {500, kFeed}, {850, kSlam}}}},              // closed
    {4, {{{-60, kSlam}, {100, kUnlock}, {420, kBuffer}, {550, kFeed}}}},              // open
    {2, {{{-20, kBolt}, {450, kHeavy}}}},                                             // blowback
    {4, {{{-60, kSlam}, {150, kBack}, {450, kBuffer}, {550, kFeed}}}},                // gas
    {5, {{{80, kUnlock}, {300, kBack}, {450, kBuffer}, {550, kFeed}, {850, kSlam}}}}, // delayed
    {3, {{{150, kBack}, {500, kStep}, {850, kSlam}}}},                                // recoil
    {2, {{{200, kBack}, {500, kClank}}}},                                             // loader
    {0, {}},                                                                          // rotary
}};

// e^-y of y in Q30 (0 to 1), as Q30: its series to y^7 (as core/engine_model.cpp's).
std::int64_t exp_neg_q30(std::int64_t y) noexcept {
    y = std::clamp<std::int64_t>(y, 0, kQ30);
    std::int64_t t = kQ30 - y / 7;
    for (const std::int64_t k : {6, 5, 4, 3, 2, 1}) {
        t = kQ30 - ((y * t) >> 30) / k;
    }
    return t;
}

// e^(-1 / tau) a sample for tau in samples (Q8, at least one sample), Q30.
std::int64_t decay_of(std::int64_t tau_q8) noexcept {
    return exp_neg_q30((kQ30 << 8) / std::max<std::int64_t>(tau_q8, 256));
}

// xorshift32: the next state, its top 16 bits the number (0..65535).
std::int32_t xorshift(std::uint32_t& s) noexcept {
    s ^= s << 13u;
    s ^= s >> 17u;
    s ^= s << 5u;
    return static_cast<std::int32_t>(s >> 16u);
}
std::int32_t noise(std::uint32_t& s) noexcept {
    return std::max(-32767, xorshift(s) - 32768);
}
std::uint32_t seed_of(std::uint64_t x) noexcept {
    const auto s = static_cast<std::uint32_t>(splitmix64(x));
    return s == 0 ? 1u : s;
}
std::uint64_t id_hash(std::string_view id) noexcept {
    Fnv1a h;
    for (const char c : id) {
        h.add_byte(static_cast<std::uint8_t>(c));
    }
    return h.value();
}

// A ratio (num / den, both above 0) to a power (Q16), Q16.
std::int64_t ratio_pow(std::int64_t num, std::int64_t den, std::int32_t p) noexcept {
    return pow_q16(std::max<std::int64_t>(1, num * kUnity / std::max<std::int64_t>(den, 1)), p);
}

// The whole-number square root (rounded down), bit by bit.
std::uint64_t isqrt(std::uint64_t x) noexcept {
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

// x scaled so its level (its energy as an RMS over kLevelSamples) is `level` (unless it's silent).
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

// The sum of the squares of x from `from` on (each clamped to 2^22, as normalise's).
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

// x scaled so its peak is `peak` (unless it's silent).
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

// x brought to `level` as `lead` reads a level: its energy, or its peak.
void bring_to(std::vector<std::int64_t>& x, std::int64_t level, GunLead lead) noexcept {
    if (lead == GunLead::Thump) {
        normalise_peak(x, level);
    } else {
        normalise(x, level);
    }
}

// The report from the shot on: `count` samples at 48 kHz into `out`.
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

// The mechanism's events into `mech` (the shot at `pre`).
void render_mechanism(std::vector<std::int64_t>& mech, std::int64_t pre,
                      const std::array<GunEvent, kMaxGunEvents>& events, int count,
                      std::int64_t cycle_q16, std::int32_t ring_mhz, std::int32_t ring_ms,
                      std::uint32_t seed) {
    const auto length = static_cast<std::int64_t>(mech.size());
    std::uint32_t rng = seed;
    for (int e = 0; e < count; ++e) {
        const GunEvent& ev = events[static_cast<std::size_t>(e)];
        const std::int64_t start =
            std::max<std::int64_t>(0, pre + ((std::int64_t{ev.phase} * cycle_q16) >> 32));
        if (start >= length - 1) {
            continue; // past the table's end (a slow gun's late events)
        }
        const std::int64_t a = gain_of_cdb(ev.level_cdb);
        // The transient.
        const std::int64_t n_t = std::max<std::int64_t>(1, std::int64_t{ev.us} * 48 / 1000);
        const std::int64_t dt = decay_of(n_t * 256 * 2 / 5);
        const std::int64_t dur = std::min(length - start, n_t * 2 + 96);
        Resonator r;
        r.set(ev.mhz, kTransientQ);
        std::int64_t env = kQ30;
        for (std::int64_t i = 0; i < dur; ++i) {
            std::int64_t in = 0;
            if (i < n_t * 2) {
                const std::int64_t shape = i < kAttackSamples ? env * i / kAttackSamples : env;
                in = (((noise(rng) * shape) >> 30) * a) >> 16;
                if (i >= kAttackSamples) {
                    env = (env * dt) >> 30;
                }
            }
            mech[static_cast<std::size_t>(start + i)] += r.band(static_cast<std::int32_t>(in));
        }
        // The receiver's ring.
        for (const RingMode& m : kRingModes) {
            const std::int64_t mhz = std::int64_t{ring_mhz} * m.ratio_permille / 1000;
            if (mhz >= kMaxToneMhz) {
                continue;
            }
            const std::int64_t tau_q8 = std::int64_t{ring_ms} * 48 * 256 * m.tau_permille / 1000;
            const std::int64_t dr = decay_of(tau_q8);
            const std::int64_t amp = (((a * kRingShare) >> 16) * m.amp) >> 16;
            auto phase = static_cast<std::uint32_t>(xorshift(rng)) << 16u;
            const auto step = static_cast<std::uint32_t>(phase_step(mhz));
            std::int64_t renv = kQ30;
            const std::int64_t n = std::min(length - start, 6 * (tau_q8 >> 8) + 1);
            for (std::int64_t i = 0; i < n; ++i) {
                const std::int64_t ramp = std::min<std::int64_t>(i, kRingRamp);
                const std::int64_t v = (((sine_q31(phase) >> 16) * renv) >> 30) * amp >> 16;
                mech[static_cast<std::size_t>(start + i)] += v * ramp / kRingRamp;
                phase += step;
                renv = (renv * dr) >> 30;
            }
        }
    }
}

// The thump from the shot (at `from`) on.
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

} // namespace

// ---- What the figures give ----

const char* lead_word(GunLead lead) noexcept {
    return lead == GunLead::Thump ? "thump" : "crack";
}

std::int64_t gun_scale_q16(const GunSoundSpec& spec) noexcept {
    return ratio_pow(std::max(1, spec.energy_j), kRefEnergyJ, kUnity / 3);
}

std::int32_t report_mhz_of(const GunSoundSpec& spec) noexcept {
    if (spec.report_mhz > 0) {
        return spec.report_mhz;
    }
    return static_cast<std::int32_t>(kRefCentreMhz * kUnity /
                                     std::max<std::int64_t>(1, gun_scale_q16(spec)));
}

std::int32_t ring_mhz_of(const GunSoundSpec& spec) noexcept {
    if (spec.ring_mhz > 0) {
        return spec.ring_mhz;
    }
    return static_cast<std::int32_t>(
        (kRefRingMhz * ratio_pow(kRefWeightG, std::max(1, spec.weight_g), kUnity / 3)) >> 16);
}

std::int32_t knock_mhz_of(const GunSoundSpec& spec) noexcept {
    const std::int64_t k =
        (kRefKnockMhz * ratio_pow(kRefImpulseMns, std::max(1, spec.impulse_mns), kUnity / 4)) >> 16;
    return static_cast<std::int32_t>(std::clamp(k, kMinKnockMhz, kRefKnockMhz));
}

int gun_events(const GunSoundSpec& spec, std::array<GunEvent, kMaxGunEvents>& out) noexcept {
    out = {};
    if (spec.custom_events) {
        out = spec.events;
        return std::clamp(spec.event_count, 0, kMaxGunEvents);
    }
    // The action's, their pitch scaled by the weight as the ring is.
    const std::int64_t by = ratio_pow(kRefWeightG, std::max(1, spec.weight_g), kUnity / 3);
    const ActionCycle& c = kCycles[static_cast<std::size_t>(spec.action)];
    for (int e = 0; e < c.count; ++e) {
        const CycleEvent& ce = c.events[static_cast<std::size_t>(e)];
        const std::int64_t p = std::int64_t{ce.permille} * kUnity;
        out[static_cast<std::size_t>(e)] = {
            static_cast<std::int32_t>(p >= 0 ? (p + 500) / 1000 : -((-p + 500) / 1000)),
            static_cast<std::int32_t>(
                std::clamp<std::int64_t>((ce.kind.mhz * by) >> 16, 100'000, 12'000'000)),
            ce.kind.cdb, ce.kind.us};
    }
    return c.count;
}

GunTables build_gun_tables(const GunSoundSpec& spec, std::string_view id, int rpm,
                           const GunSoundParams& p) {
    GunTables t;
    t.rpm = std::clamp(rpm, 20, 7000);
    t.variants = std::clamp(spec.variants, 1, kMaxGunVariants);
    t.jitter = std::clamp(spec.jitter, 0, kUnity / 10);
    t.report_mhz = report_mhz_of(spec);
    t.ring_mhz = ring_mhz_of(spec);
    t.knock_mhz = knock_mhz_of(spec);
    const std::int64_t cycle_q16 = (kSamplesPerMinute << 16) / t.rpm;
    std::array<GunEvent, kMaxGunEvents> events{};
    const int count = gun_events(spec, events);
    // The lead: the earliest event before the shot (an open bolt's going home), cut to fit.
    const int after = gun_table_ms(spec.calibre, spec.action) * (kSampleRate / 1000);
    std::int64_t lead = 0;
    for (int e = 0; e < count; ++e) {
        const std::int64_t at =
            (std::int64_t{events[static_cast<std::size_t>(e)].phase} * cycle_q16) >> 32;
        lead = std::max(lead, -at);
    }
    t.pre = static_cast<std::int32_t>(std::min<std::int64_t>(lead, kMaxGunTableSamples - after));
    t.length = t.pre + after;
    const auto length = static_cast<std::size_t>(t.length);
    const auto pre = static_cast<std::size_t>(t.pre);
    t.samples.assign(
        static_cast<std::size_t>(kGunMixes) * static_cast<std::size_t>(t.variants) * length, 0);

    t.lead = p.lead;
    const std::int64_t base = t.lead == GunLead::Thump ? kThumpLedPeak : kReportLevel;
    const std::int64_t thump_lead = t.lead == GunLead::Thump ? gain_of_cdb(kThumpLeadCdb) : kUnity;
    const std::int64_t s = gun_scale_q16(spec);
    const std::int32_t spread = std::clamp(p.level_spread, 0, 2 * kUnity) / 2;
    const std::int64_t report_level = ratio_pow(std::max(1, spec.energy_j), kRefEnergyJ, spread);
    const std::int64_t thump_level =
        ratio_pow(std::max(1, spec.impulse_mns), kRefImpulseMns, spread);
    // Thump-led's report against its thump (decided 37): the close mix's thump, the crack over it,
    // and the level spread's report over the thump (Q16 each).
    const std::int64_t close_thump = gain_of_cdb(kGunMixLevels[0].thump_cdb);
    const std::int64_t crack_over = gain_of_cdb(kThumpCrackCdb);
    const std::int64_t spread_ratio = ((report_level * gain_of_cdb(spec.blast_cdb)) >> 16) *
                                      kUnity / std::max<std::int64_t>(1, thump_level);
    const std::uint64_t idh = id_hash(id);
    std::array<std::int32_t, kGunMixes> g_report{};
    std::array<std::int32_t, kGunMixes> g_mech{};
    std::array<std::int32_t, kGunMixes> g_thump{};
    for (std::size_t m = 0; m < kGunMixLevels.size(); ++m) {
        const auto gain = [](std::int32_t cdb) { return cdb <= kGunMixOff ? 0 : gain_of_cdb(cdb); };
        g_report[m] = gain(kGunMixLevels[m].report_cdb);
        g_mech[m] = gain(kGunMixLevels[m].mechanism_cdb);
        g_thump[m] = gain(kGunMixLevels[m].thump_cdb);
    }

    std::vector<std::int64_t> report(length, 0);
    std::vector<std::int64_t> mech(length, 0);
    std::vector<std::int64_t> thump(length, 0);
    for (int v = 0; v < t.variants; ++v) {
        const auto vv = static_cast<std::uint64_t>(v);
        std::uint32_t level_rng = seed_of(idh ^ 0x6c6576656cull ^ (vv << 40u));
        const std::int32_t var_cdb = xorshift(level_rng) % (2 * kVariantCdb + 1) - kVariantCdb;
        const std::int64_t var = gain_of_cdb(var_cdb);
        const std::int64_t r_level =
            (((base * report_level) >> 16) * gain_of_cdb(spec.blast_cdb) >> 16) * var >> 16;
        const std::int64_t t_level =
            ((((base * thump_level) >> 16) * var >> 16) * thump_lead) >> 16;
        std::fill(report.begin(), report.end(), 0);
        std::fill(mech.begin(), mech.end(), 0);
        std::fill(thump.begin(), thump.end(), 0);
        // The mechanism at the report's level (the mix's dB set it against the report), the thump
        // at the impulse's.
        render_mechanism(mech, t.pre, events, count, cycle_q16, t.ring_mhz, spec.ring_ms,
                         seed_of(idh ^ 0x6d656368ull ^ (vv << 40u)));
        bring_to(mech, r_level, t.lead);
        render_thump(thump, pre, t.knock_mhz, seed_of(idh ^ 0x7468756d70ull ^ (vv << 40u)));
        bring_to(thump, t_level, t.lead);
        // The report's noise is every gun's same stream (time-scaled by its centre), so their
        // centres keep the energies' order whatever the noise.
        render_report(report, pre, t.report_mhz, s, seed_of(0x7265706f7274ull ^ (vv + 1)));
        if (t.lead == GunLead::Thump) {
            // By energy, kThumpCrackCdb over the thump's in the close mix (decided 37).
            const auto thump16 =
                static_cast<std::int64_t>(isqrt(energy_of(thump, 0) * 256u / kLevelSamples));
            std::int64_t level16 = (thump16 * close_thump) >> 16;
            level16 = (level16 * crack_over) >> 16;
            level16 = (level16 * spread_ratio) >> 16;
            normalise(report, (level16 + 8) / 16);
        } else {
            bring_to(report, r_level, t.lead);
        }
        if (v == 0) {
            t.report_peak = static_cast<std::int32_t>(peak_of(report));
        }
        for (int m = 0; m < kGunMixes; ++m) {
            const auto mi = static_cast<std::size_t>(m);
            std::int16_t* out =
                t.samples.data() + (mi * static_cast<std::size_t>(t.variants) + vv) * length;
            for (std::size_t i = 0; i < length; ++i) {
                std::int64_t x =
                    (report[i] * g_report[mi] + mech[i] * g_mech[mi] + thump[i] * g_thump[mi]) >>
                    16;
                const auto left = static_cast<std::int64_t>(length - 1 - i);
                if (left < kFadeSamples) {
                    x = x * left / kFadeSamples;
                }
                out[i] = saturate16(x);
            }
        }
    }
    return t;
}

// ---- The player ----

std::uint32_t gun_seed(std::string_view who, int slot) noexcept {
    Fnv1a h;
    for (const char c : who) {
        h.add_byte(static_cast<std::uint8_t>(c));
    }
    h.add_int(slot);
    return static_cast<std::uint32_t>(splitmix64(h.value()));
}

std::int32_t GunPlayer::next_random(int slot) noexcept {
    return xorshift(rng_[static_cast<std::size_t>(slot)]);
}

void GunPlayer::start(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int slot_count,
                      const std::array<std::uint32_t, kMaxGunSlots>& seeds,
                      const GunSoundParams& p) noexcept {
    slots_ = slots;
    slot_count_ = std::clamp(slot_count, 0, kMaxGunSlots);
    now_ = 0;
    release_ = std::numeric_limits<std::int64_t>::max();
    shots_ = 0;
    dropped_ = 0;
    head_count_ = 0;
    barrel_count_ = 0;
    const std::int64_t detune = std::clamp(p.detune, 0, kUnity / 4);
    const std::int64_t delay_most =
        std::int64_t{std::clamp(p.start_ms, 0, 500)} * kSampleRate / 1000;
    for (int s = 0; s < slot_count_; ++s) {
        const GunSlotPlay& sp = slots_[static_cast<std::size_t>(s)];
        rng_[static_cast<std::size_t>(s)] = seed_of(seeds[static_cast<std::size_t>(s)]);
        if (sp.tables == nullptr || sp.tables->samples.empty() || sp.rpm <= 0) {
            continue;
        }
        const int guns = std::clamp(sp.guns, 1, kMaxGunsPerSlot);
        const std::int64_t period_q16 = (kSamplesPerMinute << 16) / std::clamp(sp.rpm, 20, 7000);
        // Gun 0 at the game's rate. The others spread evenly from -detune to +detune, summing to
        // nothing, in an order the seed shuffles; a lone other is detune off, faster or slower by
        // the seed (design/sound_guns.md, Barrels out of step: two Brownings 2% apart).
        std::array<std::int64_t, kMaxGunsPerSlot> off{};
        const int others = guns - 1;
        if (others == 1) {
            off[0] = (next_random(s) & 1) != 0 ? detune : -detune;
        } else {
            for (int k = 0; k < others; ++k) {
                off[static_cast<std::size_t>(k)] = detune * (2 * k - (others - 1)) / (others - 1);
            }
            for (int k = others - 1; k > 0; --k) {
                const int j = next_random(s) % (k + 1);
                std::swap(off[static_cast<std::size_t>(k)], off[static_cast<std::size_t>(j)]);
            }
        }
        for (int g = 0; g < guns; ++g) {
            // The burst's first barrel fires the instant the trigger is pressed (decided 29).
            const bool first = barrel_count_ == 0;
            Barrel& b = barrels_[static_cast<std::size_t>(barrel_count_++)];
            b = Barrel{};
            b.slot = static_cast<std::uint8_t>(s);
            b.gun = static_cast<std::uint8_t>(g);
            b.detune = g == 0 ? 0 : static_cast<std::int32_t>(off[static_cast<std::size_t>(g - 1)]);
            b.period_q16 = period_q16 * kUnity / (kUnity + b.detune);
            b.jitter = sp.tables->jitter;
            const std::int64_t delay = first ? 0 : (next_random(s) * delay_most) >> 16;
            b.nominal_q16 = delay << 16;
            b.due = delay;
            b.first = delay + sp.tables->pre;
        }
    }
}

std::int32_t GunPlayer::detune(int slot, int gun) const noexcept {
    for (int i = 0; i < barrel_count_; ++i) {
        const Barrel& b = barrels_[static_cast<std::size_t>(i)];
        if (b.slot == slot && b.gun == gun) {
            return b.detune;
        }
    }
    return 0;
}

std::int64_t GunPlayer::first_shot(int slot, int gun) const noexcept {
    for (int i = 0; i < barrel_count_; ++i) {
        const Barrel& b = barrels_[static_cast<std::size_t>(i)];
        if (b.slot == slot && b.gun == gun) {
            return b.first;
        }
    }
    return 0;
}

void GunPlayer::fire(Barrel& b, std::int64_t block_start) noexcept {
    const GunSlotPlay& sp = slots_[b.slot];
    const GunTables& t = *sp.tables;
    const int variant = t.variants > 1 ? next_random(b.slot) % t.variants : 0;
    if (head_count_ == kMaxGunPlayheads) {
        // The oldest goes: its tail is the quietest.
        std::copy(heads_.begin() + 1, heads_.end(), heads_.begin());
        --head_count_;
        ++dropped_;
    }
    heads_[static_cast<std::size_t>(head_count_++)] = {
        t.table(sp.mix, variant), static_cast<std::int32_t>(block_start - b.due), t.length};
    ++shots_;
    // The next: a cycle on along its clock, jittered either way by up to `jitter` of it.
    b.nominal_q16 += b.period_q16;
    std::int64_t jit = 0;
    if (b.jitter > 0) {
        const std::int64_t u = std::int64_t{next_random(b.slot)} * 2 - 65535; // -1..1, Q16
        jit = (((u * b.jitter) >> 16) * b.period_q16) >> 32;
    }
    b.due = std::max(b.due + 1, (b.nominal_q16 >> 16) + jit);
}

void GunPlayer::render(std::int16_t* out, int count) noexcept {
    while (count > 0) {
        const int n = std::min(count, kGunBlock);
        const std::int64_t end = now_ + n;
        // The shots due in this block, in the order they come (a tie: the earlier barrel).
        for (;;) {
            Barrel* next = nullptr;
            for (int i = 0; i < barrel_count_; ++i) {
                Barrel& b = barrels_[static_cast<std::size_t>(i)];
                if (b.due < end && b.due < release_ && (next == nullptr || b.due < next->due)) {
                    next = &b;
                }
            }
            if (next == nullptr) {
                break;
            }
            fire(*next, now_);
        }
        std::fill(acc_.begin(), acc_.begin() + n, 0);
        int kept = 0;
        for (int h = 0; h < head_count_; ++h) {
            Playhead& ph = heads_[static_cast<std::size_t>(h)];
            const int from = std::max(0, -ph.pos);
            const int to = std::min(n, ph.length - ph.pos);
            for (int i = from; i < to; ++i) {
                acc_[static_cast<std::size_t>(i)] += ph.table[ph.pos + i];
            }
            ph.pos += n;
            if (ph.pos < ph.length) {
                heads_[static_cast<std::size_t>(kept++)] = ph;
            }
        }
        head_count_ = kept;
        for (int i = 0; i < n; ++i) {
            out[i] = saturate16(acc_[static_cast<std::size_t>(i)]);
        }
        now_ = end;
        out += n;
        count -= n;
    }
}

std::vector<std::int16_t> render_guns(const std::array<GunSlotPlay, kMaxGunSlots>& slots,
                                      int slot_count, std::string_view who, int held, int total,
                                      bool pad, const GunSoundParams& p, std::int64_t* shots,
                                      std::int64_t* dropped) {
    std::array<std::uint32_t, kMaxGunSlots> seeds{};
    for (int s = 0; s < kMaxGunSlots; ++s) {
        seeds[static_cast<std::size_t>(s)] = gun_seed(who, s);
    }
    GunPlayer player;
    player.start(slots, slot_count, seeds, p);
    player.release_at(held);
    std::vector<std::int16_t> out;
    out.reserve(static_cast<std::size_t>(std::max(0, total)));
    std::array<std::int16_t, kGunBlock> block{};
    while (static_cast<int>(out.size()) < total && (pad || !player.done())) {
        const int n = std::min(kGunBlock, total - static_cast<int>(out.size()));
        player.render(block.data(), n);
        out.insert(out.end(), block.begin(), block.begin() + n);
    }
    if (shots != nullptr) {
        *shots = player.shots();
    }
    if (dropped != nullptr) {
        *dropped = player.dropped();
    }
    return out;
}

std::array<GunSlotPlay, kMaxGunSlots>
sheet_slots(const GunSheetFit& fit, const std::array<const GunTables*, kMaxGunSlots>& tables,
            bool sim) noexcept {
    std::array<GunSlotPlay, kMaxGunSlots> slots{};
    for (int s = 0; s < std::clamp(fit.slots, 0, kMaxGunSlots); ++s) {
        const auto i = static_cast<std::size_t>(s);
        const GunSheetSlot& f = fit.slot[i];
        slots[i] = {tables[i], sim ? f.cockpit : GunMix::Close, f.rpm, f.guns};
    }
    return slots;
}

} // namespace wof
