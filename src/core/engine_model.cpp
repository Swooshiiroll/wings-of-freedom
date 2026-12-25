#include "core/engine_model.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <initializer_list>

#include "core/hash.hpp"

namespace wof {
namespace {

constexpr std::int64_t kQ28 = std::int64_t{1} << 28;
constexpr std::int64_t kQ30 = std::int64_t{1} << 30;
constexpr std::int64_t kCycle = std::int64_t{1} << 32; // the 720-degree cycle in phase
constexpr std::int64_t kSoundMmS = 340'000;            // the speed of sound, mm/s
constexpr std::int64_t kBlocksPerSecondX2 = 375;       // 48,000 / 256 = 187.5, doubled

// How loud each part is before the engine's own level: start values, fitted to the Merlin 66
// against N1's run-up (design/sound_engine_model.md, Validation) and then tuned by ear.
// The whole engine, Q16: 15,500 until the review of build plan B, 1 dB down since for headroom
// (each engine's peaks at -7 dBFS or under, so a twin's two together stay under full scale here,
// at the model's output; the mixer's own-engine gain above about 1.5 can take them past it:
// design/sound_engine_model.md, Headroom).
constexpr std::int64_t kEngineGain = 13'815;
constexpr std::int64_t kPropGain = 2'250;       // the prop's harmonics, sample units at Q16 1
constexpr std::int64_t kBladeNoiseGain = 1'400; // its blades' noise
constexpr std::int64_t kWhineGain = 9'000;      // a supercharger stage's whine at its level 1
// An afterfire pop's size at `afterfire` 1, Q16 of a full-load firing (each pop 0.6 to 1 of it):
// 3 until the review of build plan B, whose chops peaked at -1 dBFS; half that since, still 4 to 6
// times a closed throttle's firings at the Merlins' 0.5.
constexpr std::int64_t kPopGain = 3 * std::int64_t{kUnity} / 2;
// The flow noise: white noise through a 12 dB-an-octave low-pass here (milli-Hz), four times as
// loud again to keep its power.
constexpr std::int32_t kFlowCutMhz = 1'000'000;
constexpr std::int64_t kFlowDecay = 6;

// The integer square root, bit by bit.
constexpr std::uint64_t isqrt(std::uint64_t n) noexcept {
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

// e^(-1 / tau) for tau in samples (Q8), as Q30: 1 - 1/tau + 1/(2 tau^2), within 1e-6 for tau of
// 20 samples and more.
std::int64_t decay_per_sample(std::int64_t tau_q8) noexcept {
    const std::int64_t inv = (kQ30 << 8) / std::max<std::int64_t>(tau_q8, 256);
    return kQ30 - inv + ((inv * inv) >> 31);
}

// 2 to the power 2^-(i + 1) for i in 0..15 (the square root of 2, its square root, ...), Q30.
constexpr std::array<std::uint64_t, 16> make_roots() noexcept {
    std::array<std::uint64_t, 16> r{};
    std::uint64_t v = std::uint64_t{2} << 30u;
    for (std::size_t i = 0; i < r.size(); ++i) {
        v = isqrt(v << 30u);
        r[i] = v;
    }
    return r;
}
constexpr std::array<std::uint64_t, 16> kRoots = make_roots();

// 2^x of x in Q16 (clamped to -30..15), as Q16: the whole part a shift, the fraction the product
// of the roots its bits stand for.
std::int64_t exp2_fixed(std::int64_t x) noexcept {
    x = std::clamp<std::int64_t>(x, -30 * std::int64_t{kUnity}, 15 * std::int64_t{kUnity});
    const std::int64_t whole = x >= 0 ? x / kUnity : -((-x + kUnity - 1) / kUnity);
    const std::int64_t frac = x - whole * kUnity; // 0..65535
    std::uint64_t p = std::uint64_t{1} << 30u;
    for (int bit = 15; bit >= 0; --bit) {
        if (((frac >> bit) & 1) != 0) {
            p = (p * kRoots[static_cast<std::size_t>(15 - bit)]) >> 30u;
        }
    }
    const std::int64_t shift = whole - 14;
    return shift >= 0 ? static_cast<std::int64_t>(p << static_cast<unsigned>(shift))
                      : static_cast<std::int64_t>(p >> static_cast<unsigned>(-shift));
}

// e^x of x in Q16, as Q16: 2^(x log2 e), log2 e 1.442695 (94548 in Q16).
std::int64_t exp_fixed(std::int64_t x) noexcept {
    return exp2_fixed(x * 94548 / kUnity);
}

// e^-y of y in Q30 (0 to 1), as Q30: its series to y^7, within 3e-5 at y = 1 and 1e-10 below
// 0.11 (the steepest pulse's decay a sample, 0.2 ms).
std::int64_t exp_neg_q30(std::int64_t y) noexcept {
    std::int64_t t = kQ30 - y / 7;
    for (const std::int64_t k : {6, 5, 4, 3, 2, 1}) {
        t = kQ30 - ((y * t) >> 30) / k;
    }
    return t;
}

// The raised-cosine rise at `phase` (0 to 2^31 of it), 0 to 32767.
std::int64_t rise_at(std::uint32_t phase) noexcept {
    return (32767 - (sine_q31(phase + (1u << 30u)) >> 16)) / 2;
}

} // namespace

std::int32_t gain_of_cdb(std::int32_t cdb) noexcept {
    // log2(10) / 20 a dB, a hundredth of it a cdb: 0.00166096 (108.853 in Q16).
    const std::int64_t e = std::int64_t{std::clamp(cdb, -9600, 2400)} * 108853 / 1000;
    return static_cast<std::int32_t>(exp2_fixed(e));
}

// ---- The resonator ----

void Resonator::set(std::int32_t mhz, std::int32_t q) noexcept {
    mhz = std::clamp(mhz, kMinCutoffMhz, kMaxCutoffMhz);
    q = std::clamp(q, kUnity * 3 / 10, kUnity * 20);
    // g = tan(pi fc / fs), from the sine table as the synth's Svf has it.
    const auto phase = static_cast<std::uint32_t>((static_cast<std::uint64_t>(mhz) << 31u) /
                                                  (std::uint64_t{kSampleRate} * 1000u));
    const std::int64_t s = sine_q31(phase);
    const std::int64_t c = sine_q31(phase + (1u << 30u));
    const std::int64_t g = s * kQ28 / c;
    k_ = (kQ28 * kUnity) / q;
    const std::int64_t den = kQ28 + ((g * (g + k_)) >> 28);
    a1_ = (std::int64_t{1} << 56) / den;
    a2_ = (g * a1_) >> 28;
    a3_ = (g * a2_) >> 28;
}

std::int32_t Resonator::band(std::int32_t x) noexcept {
    const std::int64_t xi = std::int64_t{std::clamp(x, -(1 << 20), 1 << 20)} * 256;
    const std::int64_t v3 = xi - ic2_;
    const std::int64_t v1 = (a1_ * ic1_ + a2_ * v3) >> 28;
    const std::int64_t v2 = ic2_ + ((a2_ * ic1_ + a3_ * v3) >> 28);
    ic1_ = 2 * v1 - ic1_;
    ic2_ = 2 * v2 - ic2_;
    return static_cast<std::int32_t>(((k_ * v1) >> 28) >> 8);
}

// ---- The build ----

EngineBuild build_engine(const EngineSpec& spec, const EngineRow& row) noexcept {
    EngineBuild b;
    b.events = std::clamp(spec.events, 0, kMaxEngineEvents);
    // Each event's group: a vee's (or an h's) its cylinder's bank, a radial's its outlets' group;
    // the groups in use numbered in the order left, right, under.
    const bool banks = spec.layout != EngineLayout::Radial;
    const auto group_of = [&spec, banks](int event) {
        const int cyl = std::max<int>(0, spec.event_cylinders[static_cast<std::size_t>(event)][0]);
        const int g = banks ? spec.bank[static_cast<std::size_t>(cyl)]
                            : spec.outlet_group[static_cast<std::size_t>(cyl)];
        return std::clamp(g, 0, kEngineGroups - 1);
    };
    std::array<int, kEngineGroups> index{};
    std::array<bool, kEngineGroups> used{};
    for (int e = 0; e < b.events; ++e) {
        used[static_cast<std::size_t>(group_of(e))] = true;
    }
    b.groups = 0;
    std::array<int, kEngineGroups> of_index{}; // each group in use's own (left, right, under)
    for (int g = 0; g < kEngineGroups; ++g) {
        if (used[static_cast<std::size_t>(g)]) {
            of_index[static_cast<std::size_t>(b.groups)] = g;
            index[static_cast<std::size_t>(g)] = b.groups++;
        }
    }
    b.groups = std::max(1, b.groups);
    for (int e = 0; e < b.events; ++e) {
        const auto i = static_cast<std::size_t>(e);
        b.event_phase[i] =
            static_cast<std::uint32_t>((std::int64_t{spec.event_angle[i]} << 32) / 720'000);
        b.event_group[i] = static_cast<std::uint8_t>(index[static_cast<std::size_t>(group_of(e))]);
        b.event_gain[i] = gain_of_cdb(spec.trim_cdb[i]);
    }
    b.idle_rpm = spec.idle_rpm > 0 ? spec.idle_rpm : 600;
    b.rise_us = spec.rise_us;
    b.decay_us = spec.decay_us;
    b.dip = spec.dip;
    b.closed = std::clamp(spec.closed, 0, kUnity);
    // Each group's ring, its pipe's or the stub's: the quarter-wave of a pipe of hot gas (600 m/s),
    // 150,000 / mm Hz. Its pulses take as long again to come down it, so a group with a longer pipe
    // than the others' hears its firings later: (mm - the shortest) / 600 m/s.
    std::array<std::int32_t, kEngineGroups> length{};
    std::int32_t shortest = 1'000'000;
    for (int k = 0; k < b.groups; ++k) {
        const auto i = static_cast<std::size_t>(k);
        const OutletPipe& pipe = spec.pipes[static_cast<std::size_t>(of_index[i])];
        const OutletPipe own =
            pipe.mm > 0 ? pipe : OutletPipe{spec.stub_mm, spec.stub_q, spec.stub_level_cdb};
        length[i] = own.mm;
        shortest = std::min(shortest, own.mm);
        if (own.mm > 0) {
            b.ring[i] = {static_cast<std::int32_t>(std::int64_t{150'000'000} / own.mm), own.q,
                         gain_of_cdb(own.level_cdb)};
        }
    }
    for (int k = 0; k < b.groups; ++k) {
        const auto i = static_cast<std::size_t>(k);
        // 48,000 samples a second over 600,000 mm a second: 2 / 25 of a sample a millimetre.
        b.delay[i] = ((length[i] - shortest) * 2 + 12) / 25;
    }
    for (int f = 0; f < spec.formant_count; ++f) {
        const Formant& fm = spec.formants[static_cast<std::size_t>(f)];
        b.resonance[static_cast<std::size_t>(b.resonances++)] = {fm.mhz, fm.q,
                                                                 gain_of_cdb(fm.level_cdb)};
    }
    b.direct = gain_of_cdb(spec.direct_cdb);
    b.flow = spec.flow;
    b.jitter = spec.jitter;
    b.timing = spec.timing;
    b.wander = spec.wander;
    b.wander_mhz = spec.wander_mhz;
    b.afterfire = spec.afterfire;
    b.afterfire_mhz = spec.afterfire_mhz;
    b.afterfire_ms = spec.afterfire_ms;
    if (spec.stages > 0 && spec.gear_count > 0 && spec.vanes[0] > 0) {
        // Always the high gear (decided 25): tones a crank turn, vanes x gear.
        const std::int64_t gear = spec.gears[static_cast<std::size_t>(spec.gear_count - 1)];
        b.whines = spec.stages;
        for (int st = 0; st < spec.stages; ++st) {
            b.whine_per_turn[static_cast<std::size_t>(st)] =
                gear * spec.vanes[static_cast<std::size_t>(st)];
        }
        b.whine_level = gain_of_cdb(spec.super_level_cdb);
    }
    if (spec.fan_blades > 0 && spec.fan_ratio > 0) {
        b.fan_per_turn = std::int64_t{spec.fan_blades} * spec.fan_ratio;
        b.fan_level = gain_of_cdb(spec.fan_level_cdb);
    }
    if (spec.turbo_mhz > 0) {
        b.muffle_mhz = spec.turbo_mhz;
        b.muffle_level = gain_of_cdb(spec.turbo_level_cdb);
    }
    b.shroud_mhz = spec.shroud_mhz;
    b.shroud_level = gain_of_cdb(spec.shroud_level_cdb);
    b.highcut_mhz = spec.highcut_mhz;
    set_row(b, row);
    return b;
}

void set_row(EngineBuild& b, const EngineRow& row) noexcept {
    b.rated_rpm = row.rated_rpm > 0 ? row.rated_rpm : 3000;
    b.blades = std::max(0, row.blades);
    b.prop_mm = std::max(0, row.prop_mm);
    b.blade_pass_per_turn = std::int64_t{b.blades} * std::max(0, row.reduction) * kUnity / 10'000;
    b.shrouded = row.shroud;
}

// ---- The model ----

namespace {
// xorshift32: the next state, its top 16 bits the number (0..65535).
std::int32_t xorshift(std::uint32_t& s) noexcept {
    s ^= s << 13u;
    s ^= s >> 17u;
    s ^= s << 5u;
    return static_cast<std::int32_t>(s >> 16u);
}
std::uint32_t seed_of(std::uint64_t x) noexcept {
    const auto s = static_cast<std::uint32_t>(splitmix64(x));
    return s == 0 ? 1u : s;
}
} // namespace

std::int32_t EngineModel::next_random() noexcept {
    return xorshift(rng_);
}

std::int32_t EngineModel::noise() noexcept {
    return xorshift(noise_rng_) - 32768;
}

std::int32_t EngineModel::normal() noexcept {
    // Three uniforms' sum (Irwin-Hall), centred and scaled to a standard deviation of 1.
    const std::int32_t sum = next_random() + next_random() + next_random();
    return (sum - 98304) * 2;
}

void EngineModel::start(const EngineBuild& build, std::uint32_t seed,
                        const EngineInputs& in) noexcept {
    b_ = build;
    begin(seed, in);
}

void EngineModel::start(const EngineBuild& build, const EngineRow& row, std::uint32_t seed,
                        const EngineInputs& in) noexcept {
    b_ = build;
    set_row(b_, row);
    begin(seed, in);
}

void EngineModel::begin(std::uint32_t seed, const EngineInputs& in) noexcept {
    target_ = in;
    // Two streams: the events' (sizes, timing, wander, afterfire) and the noises' (flow, blades),
    // so a part that adds noise doesn't change when the cylinders fire.
    rng_ = seed_of(0x656e67696e65ull ^ seed);
    noise_rng_ = seed_of(0x6e6f697365ull ^ (std::uint64_t{seed} << 20u));
    now_ = 0;
    block_pos_ = 0;
    dropped_ = 0;
    fault_.start(seed);
    hurt_ = false;
    level_to_ = std::clamp(in.level, 0, kUnity);
    level_at_ = std::int64_t{level_to_} << 16u;
    level_step_ = 0;
    held_ = level_to_ != kUnity;
    over_ = 0;
    rpm_ = std::max(0, in.rpm);
    load_ = std::clamp(in.load, 0, kUnity);
    wander_from_ = 0;
    wander_to_ = 0;
    wander_t_ = 0;
    wander_len_ = 1;
    wander_now_ = 0;
    inc_ = (rpm_ * kUnity) / 5'760'000;
    inc_to_ = inc_;
    inc_step_ = 0;
    next_event_ = 0;
    to_next_ = b_.events > 0 ? kCycle / b_.events / 2 : 0;
    shift_ = 0;
    pulse_.length = 0;
    pulse_rpm_ = -1;
    pulse_load_ = -1;
    active_ = 0;
    flow_env_ = {};
    for (Svf& c : flow_cut_) {
        c.set_cutoff(kFlowCutMhz);
        c.settle(0);
    }
    flow_decay_ = 0;
    for (int g = 0; g < kEngineGroups; ++g) {
        const EngineResonance& rs = b_.ring[static_cast<std::size_t>(g)];
        ring_[static_cast<std::size_t>(g)].set(rs.mhz > 0 ? rs.mhz : kMinCutoffMhz, rs.q);
        ring_[static_cast<std::size_t>(g)].clear();
    }
    for (int r = 0; r < b_.resonances; ++r) {
        const EngineResonance& rs = b_.resonance[static_cast<std::size_t>(r)];
        res_[static_cast<std::size_t>(r)].set(rs.mhz, rs.q);
        res_[static_cast<std::size_t>(r)].clear();
    }
    load_hold_ = load_;
    after_left_ = 0;
    pop_count_ = 0;
    quiet_ = kPopsRest;
    muffle_.set_cutoff(b_.muffle_mhz > 0 ? b_.muffle_mhz : kMaxCutoffMhz);
    muffle_.settle(0);
    shroud_.set_cutoff(b_.shroud_mhz > 0 ? b_.shroud_mhz : kMaxCutoffMhz);
    shroud_.settle(0);
    whine_phase_ = {};
    whine_amp_ = 0;
    whine_fade_ = {};
    fan_phase_ = 0;
    fan_amp_ = 0;
    prop_phase_ = 0;
    prop_ = {};
    prop_rpm_ = -1;
    prop_load_ = -1;
    prop_air_ = -1;
    blade_noise_amp_ = 0;
    blade_noise_.clear();
    highcut_scale_.jump(std::clamp(in.highcut, kMinHighcutScale, kMaxHighcutScale));
    for (Svf& c : cut_) {
        c.set_cutoff(b_.highcut_mhz > 0 ? highcut_at(highcut_scale_.value()) : kMaxCutoffMhz);
        c.settle(0);
    }
}

std::int32_t EngineModel::highcut_at(std::int64_t scale) const noexcept {
    // A recipe's rule (core/synth.cpp, ContinuousVoice): its cutoff times the scale, from 10 Hz to
    // 20 kHz.
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(
        (std::int64_t{b_.highcut_mhz} * scale) >> 16, kMinCutoffMhz, kMaxCutoffMhz));
}

void engine_pulse(const EngineBuild& build, std::int64_t rpm_q16, std::int64_t load,
                  EnginePulse& out) noexcept {
    // Longer at low rpm (by rated over rpm to the power 3/4, that ratio taken as 9 at most: up to
    // about 5.2 times) and softer at low load (1.4 times at none).
    const std::int64_t rpm = std::max<std::int64_t>(1, rpm_q16 >> 16);
    const std::int64_t ratio =
        std::clamp<std::int64_t>(build.rated_rpm * kUnity / rpm, kUnity, 9 * std::int64_t{kUnity});
    const auto root = static_cast<std::int64_t>(isqrt(static_cast<std::uint64_t>(ratio) << 16u));
    const auto slow = static_cast<std::int64_t>(isqrt(static_cast<std::uint64_t>(ratio * root)));
    const std::int64_t soft = 91750 - ((26214 * std::clamp<std::int64_t>(load, 0, kUnity)) >> 16);
    const std::int64_t decay_q8 =
        (((std::int64_t{build.decay_us} * 48 * 256 / 1000) * slow >> 16) * soft) >> 16;
    std::int64_t rise = std::max<std::int64_t>(
        256, (((std::int64_t{build.rise_us} * 48 * 256 / 1000) * slow >> 16) * soft) >> 16);
    std::int64_t tau = std::max<std::int64_t>(256, decay_q8);
    const std::int64_t dip = std::max<std::int64_t>(build.dip, kUnity / 20);
    // The whole of it, dip and all, fits the table: a pulse stretched longer is the pulse that
    // fills it, its rise and decay in the spec's own proportion (the stretch is the same on both,
    // so that's the same pulse however far it's stretched), so it ends where its dip does, near
    // nothing, and is never cut off with a step (a click each firing). The parser refuses one too
    // long at rated rpm and full load. The flow noise isn't in the table, so it keeps the decay as
    // stretched (decay_q8).
    if (pulse_end_q8(rise, tau, dip) > kMaxPulseEndQ8) {
        const std::int64_t rise0 = pulse_q8_of_us(build.rise_us);
        const std::int64_t tau0 = pulse_q8_of_us(build.decay_us);
        const std::int64_t end0 = pulse_end_q8(rise0, tau0, dip);
        rise = std::max<std::int64_t>(256, rise0 * kMaxPulseEndQ8 / end0);
        tau = std::max<std::int64_t>(256, tau0 * kMaxPulseEndQ8 / end0);
    }
    out.decay_q8 = decay_q8;
    // The same shape as the table holds (below the fill point, every pulse): nothing to build.
    if (out.length > 0 && out.rise_q8 == rise && out.tau_q8 == tau && out.dip == dip) {
        return;
    }
    // The spike: a raised-cosine rise, then its decay, to e^-6 of it (0.25%). The dip: the spike
    // again, `dip` as deep and 1 / `dip` as long, from one decay after the spike's top, so its area
    // is the spike's and the flow comes back to nothing (the pulse's whole area 0, worked to the
    // sample below). Their spacing is what shapes the spectrum: a peak at about 1 / (2 x spacing),
    // a dip at 1 / spacing. Each decay is one multiply a sample (its first sample's e^-x worked
    // out, then e^-1/tau a sample: Q30).
    const std::int64_t spike_end = rise + 6 * tau;
    const std::int64_t gap = rise + tau;
    const std::int64_t dip_end = pulse_end_q8(rise, tau, dip);
    const std::int64_t len =
        std::min<std::int64_t>(kMaxPulseSamples, (std::max(spike_end, dip_end) >> 8) + 1);
    const std::int64_t spike_step = exp_neg_q30((std::int64_t{256} << 30) / tau);
    // The dip's own time runs `dip` as fast (24 fractional bits: 256ths of a sample x Q16).
    const std::int64_t dip_step = exp_neg_q30((dip << 22) / tau);
    const std::int64_t rise24 = rise << 16;
    const std::int64_t last24 = (6 * tau) << 16;
    std::int64_t spike_v = -1; // Q30, from the first sample of its decay
    std::int64_t dip_v = -1;
    std::int64_t up = 0;
    std::int64_t down = 0;
    std::array<std::int16_t, kMaxPulseSamples> under{};
    for (std::int64_t t = 0; t < len; ++t) {
        const std::int64_t at = t << 8;
        std::int64_t s = 0;
        if (at < rise) {
            s = rise_at(static_cast<std::uint32_t>((at << 31) / rise));
        } else if (at - rise <= 6 * tau) {
            spike_v =
                spike_v < 0 ? exp_neg_q30(((at - rise) << 30) / tau) : (spike_v * spike_step) >> 30;
            s = (32767 * spike_v) >> 30;
        }
        std::int64_t d = 0;
        if (const std::int64_t at24 = (at - gap) * dip; at24 >= 0) {
            if (at24 < rise24) {
                d = rise_at(static_cast<std::uint32_t>((at24 << 15) / rise));
            } else if (at24 - rise24 <= last24) {
                dip_v = dip_v < 0 ? exp_neg_q30(((at24 - rise24) << 14) / tau)
                                  : (dip_v * dip_step) >> 30;
                d = (32767 * dip_v) >> 30;
            }
            d = (dip * d) >> 16;
        }
        out.table[static_cast<std::size_t>(t)] = static_cast<std::int16_t>(s);
        under[static_cast<std::size_t>(t)] = static_cast<std::int16_t>(d);
        up += s;
        down += d;
    }
    // With the whole dip in the table its area is the spike's to within the sampling, so this only
    // trims it (about 1); held to 1/2 to 2 all the same.
    const std::int64_t scale =
        down > 0 ? std::clamp<std::int64_t>(up * kUnity / down, kUnity / 2, 2 * kUnity) : 0;
    for (std::int64_t t = 0; t < len; ++t) {
        const auto i = static_cast<std::size_t>(t);
        out.table[i] = static_cast<std::int16_t>(std::clamp<std::int64_t>(
            out.table[i] - ((std::int64_t{under[i]} * scale) >> 16), -32767, 32767));
    }
    for (std::int64_t t = len; t < out.length; ++t) {
        out.table[static_cast<std::size_t>(t)] = 0;
    }
    out.length = static_cast<std::int32_t>(len);
    out.rise_q8 = rise;
    out.tau_q8 = tau;
    out.dip = dip;
}

void EngineModel::build_pulse() noexcept {
    engine_pulse(b_, rpm_, load_, pulse_);
    // The flow noise lasts longer than the spike: kFlowDecay times its decay.
    flow_decay_ = decay_per_sample(kFlowDecay * pulse_.decay_q8);
    pulse_rpm_ = rpm_;
    pulse_load_ = load_;
}

void EngineModel::build_prop() noexcept {
    prop_.fill(0);
    blade_noise_amp_ = 0;
    if (b_.blades == 0 || b_.prop_mm == 0 || rpm_ <= 0) {
        return;
    }
    // The tips' speed: turning (pi x diameter x prop rpm / 60), and forward: the helical Mach.
    const std::int64_t prop_rpm_q16 = (rpm_ * b_.blade_pass_per_turn / b_.blades) >> 16;
    const std::int64_t turning = 355 * std::int64_t{b_.prop_mm} * prop_rpm_q16 / (113 * 60) >> 16;
    const std::int64_t forward = std::int64_t{std::max(0, target_.airspeed)} * 1000;
    const auto helical = static_cast<std::int64_t>(
        isqrt(static_cast<std::uint64_t>(turning * turning + forward * forward)));
    const std::int64_t mach = helical * kUnity / kSoundMmS;
    // Gutin's far field, abeam (the prop's plane: its torque term), in a simple fitted form: the
    // m-th harmonic of B blades is mB x torque x J_mB(mB x), x the Mach at 0.8 of the radius, and
    // J_n(n x) about (x e^s / (1 + s))^n / sqrt(2 pi n s), s = sqrt(1 - x^2) (Debye). The higher
    // harmonics grow fast as the tips near Mach 1: the rasp.
    const std::int64_t x = std::min<std::int64_t>((mach * 52429) >> 16, 63570);
    const auto s = static_cast<std::int64_t>(
        isqrt(static_cast<std::uint64_t>(std::int64_t{kUnity} * kUnity - x * x)));
    const std::int64_t rho = x * exp_fixed(s) / (kUnity + s);
    const std::int64_t torque = 13107 + ((52429 * load_) >> 16);
    std::array<std::int64_t, kPropHarmonics> amp{};
    std::int64_t power = kUnity;
    for (int m = 1; m <= kPropHarmonics; ++m) {
        for (int k = 0; k < b_.blades; ++k) {
            power = (power * rho) >> 16;
        }
        const std::int64_t n = std::int64_t{m} * b_.blades;
        const auto root = static_cast<std::int64_t>(
            isqrt(static_cast<std::uint64_t>((n << 48) / std::max<std::int64_t>(s, 1024))));
        amp[static_cast<std::size_t>(m - 1)] =
            (((kPropGain * torque >> 16) * root >> 16) * power) >> 16;
    }
    for (int i = 0; i <= kPropTable; ++i) {
        std::int64_t v = 0;
        for (int m = 1; m <= kPropHarmonics; ++m) {
            const std::int64_t a = amp[static_cast<std::size_t>(m - 1)];
            if (a != 0) {
                v += (a * sine_table()[static_cast<std::size_t>((i * m * (kSineSize / kPropTable)) %
                                                                kSineSize)]) >>
                     15;
            }
        }
        prop_[static_cast<std::size_t>(i)] = static_cast<std::int32_t>(v);
    }
    // The blades' noise: band-passed hiss about ten blade-passes up, swelling with each blade,
    // growing with the tips' speed.
    const std::int64_t bp_mhz = (rpm_ * b_.blade_pass_per_turn >> 16) * 1000 / 60 >> 16;
    blade_noise_.set(
        static_cast<std::int32_t>(std::clamp<std::int64_t>(bp_mhz * 10, 100'000, 8'000'000)),
        kUnity * 8 / 10);
    blade_noise_amp_ = (((kBladeNoiseGain * torque) >> 16) * ((mach * mach) >> 16)) >> 16;
}

void EngineModel::control() noexcept {
    // Load glides over a few blocks (about 40 ms), ending exactly on its target; rpm moves at once,
    // its phase step gliding over the block from exactly where the last block ended (so a stopped
    // crank's step is exactly 0, and it never creeps round to a lone firing).
    // A fault (#410): what it leaves of the crank's speed, the load and the firing.
    hurt_ = target_.faults.any() || fault_.on();
    std::int64_t load_to = std::clamp(target_.load, 0, kUnity);
    if (hurt_) {
        fault_.set(target_.faults, target_.firing);
        fault_.control();
        load_to = (load_to * fault_.work()) >> 16;
    }
    const std::int64_t load_step = (load_to - load_) / 8;
    load_ = load_step != 0 ? load_ + load_step : load_to;
    rpm_ = std::max(0, target_.rpm);
    if (hurt_) {
        rpm_ = (rpm_ * fault_.turns()) >> 16;
    }
    inc_ = inc_to_;
    // Its level, from exactly where the last block took it.
    level_at_ = std::int64_t{level_to_} << 16u;
    level_to_ = std::clamp(target_.level, 0, kUnity);
    level_step_ = ((std::int64_t{level_to_} << 16u) - level_at_) / kEngineBlock;
    held_ = level_to_ != kUnity || level_step_ != 0;
    // The wander: a new random target every 1 / rate seconds, an S-curve between. Each target
    // leans back against the last (half of it the other way), its spread kept at `wander` (the
    // new part sqrt(3) / 2 of it), so the rpm swings about its setting and stays on it over a few
    // seconds.
    if (b_.wander > 0 && b_.wander_mhz > 0) {
        if (++wander_t_ >= wander_len_) {
            wander_from_ = wander_to_;
            wander_to_ = static_cast<std::int32_t>(
                -wander_from_ / 2 + ((std::int64_t{b_.wander} * 56756 >> 16) * normal() >> 16));
            wander_t_ = 0;
            wander_len_ = static_cast<std::int32_t>(
                std::max<std::int64_t>(1, kBlocksPerSecondX2 * 500 / b_.wander_mhz));
        }
        const std::int64_t t = std::int64_t{wander_t_} * kUnity / wander_len_;
        const std::int64_t smooth = (t * t * (3 * std::int64_t{kUnity} - 2 * t)) >> 32;
        wander_now_ = static_cast<std::int32_t>(wander_from_ +
                                                (((wander_to_ - wander_from_) * smooth) >> 16));
    }
    const std::int64_t rpm_now = (rpm_ * (kUnity + wander_now_)) >> 16;
    inc_to_ = (rpm_now * kUnity) / 5'760'000;
    // The pulse's shape, again once the rpm has moved 3% or the load a sixteenth (kept as it is if
    // that comes to the same shape: below the table's fill point, every time). Not while nothing
    // fires (an engine spinning down): no new pulse needs it, and the last ones ring out on the
    // table they began on.
    if (firing() && (pulse_rpm_ < 0 || std::abs(rpm_ - pulse_rpm_) * 100 > 3 * pulse_rpm_ ||
                     std::abs(load_ - pulse_load_) > kUnity / 16)) {
        build_pulse();
    }
    // The high-cut's scale: a new one glides there.
    if (const std::int32_t scale = std::clamp(target_.highcut, kMinHighcutScale, kMaxHighcutScale);
        scale != highcut_scale_.to) {
        highcut_scale_.set(scale);
    }
    // The prop's harmonics, again when what they come from has moved.
    if (rpm_ != prop_rpm_ || load_ != prop_load_ || target_.airspeed != prop_air_) {
        build_prop();
        prop_rpm_ = rpm_;
        prop_load_ = load_;
        prop_air_ = target_.airspeed;
    }
    // The fan's hum: its level at rated rpm, falling with the rpm squared (to nothing stopped),
    // faded from 16 kHz to nothing at 20 kHz as the whine is.
    if (b_.fan_per_turn > 0) {
        const std::int64_t share =
            std::min<std::int64_t>(rpm_ / std::max(1, b_.rated_rpm), 2 * std::int64_t{kUnity});
        const std::int64_t mhz = (rpm_now * b_.fan_per_turn >> 16) * 1000 / 60 >> 16;
        const std::int64_t fade =
            std::clamp<std::int64_t>((20'000'000 - mhz) * kUnity / 4'000'000, 0, kUnity);
        fan_amp_ =
            (((((kWhineGain * b_.fan_level) >> 16) * ((share * share) >> 16)) >> 16) * fade) >> 16;
    }
    whine_amp_ =
        b_.whines > 0
            ? (((kWhineGain * b_.whine_level) >> 16) * (16384 + ((49152 * load_) >> 16))) >> 16
            : 0;
    // ... fading to nothing as the crank stops (below idle, by its share of idle: silent at 0, not
    // a frozen offset), and each stage's tone from 16 kHz to nothing at 20 kHz, so none reaches
    // 24 kHz and folds back down.
    if (whine_amp_ > 0) {
        const std::int64_t idle = std::int64_t{std::max(1, b_.idle_rpm)} * kUnity;
        whine_amp_ = rpm_ >= idle ? whine_amp_ : whine_amp_ * rpm_ / idle;
        for (int st = 0; st < b_.whines; ++st) {
            const auto i = static_cast<std::size_t>(st);
            const std::int64_t mhz = (rpm_now * b_.whine_per_turn[i] >> 16) * 1000 / 60 >> 16;
            whine_fade_[i] = static_cast<std::int32_t>(
                std::clamp<std::int64_t>((20'000'000 - mhz) * kUnity / 4'000'000, 0, kUnity));
        }
    }
    // Afterfire: a chop starts its time (the load falling 0.35 below where it was, that memory
    // sinking 0.7 a second, so a quick chop counts and a slow throttling back doesn't); a dive
    // with the throttle back (overrun) keeps it going.
    const std::int64_t rpm_whole = rpm_ >> 16;
    load_hold_ = std::max(load_, load_hold_ - kUnity * 7 / 1875);
    if (load_hold_ - load_ >= kUnity * 35 / 100 && rpm_whole * 10 >= b_.idle_rpm * 13) {
        after_left_ = b_.afterfire_ms * 3 / 16;
        load_hold_ = load_;
    }
    // At its rate for the first half of its time after a chop, fading to nothing over the rest,
    // not near idle; a dive's (overrun, decided 47) at its share of the rate at any rpm, a closed
    // throttle's idle too (the revs follow the throttle, decided 30, so a dive with it shut turns
    // at idle).
    const std::int64_t lasting = std::min<std::int64_t>(
        kUnity, 2 * std::int64_t{after_left_} * kUnity / std::max(1, b_.afterfire_ms * 3 / 16));
    const std::int64_t intensity = std::max<std::int64_t>(rpm_whole > b_.idle_rpm ? lasting : 0,
                                                          std::clamp(target_.overrun, 0, kUnity));
    after_left_ = std::max(0, after_left_ - 1);
    // A stopped engine has nothing left to pop: any due are let go.
    if (!firing()) {
        after_left_ = 0;
        pop_count_ = 0;
    }
    if (b_.afterfire > 0 && firing() && intensity > 0 && rpm_ > 0 && pop_count_ == 0) {
        const std::int64_t chance =
            (std::int64_t{b_.afterfire_mhz} * kEngineBlock * kUnity / 48'000'000 * intensity) >> 16;
        if (next_random() < chance) {
            const int pops = 1 + next_random() % 3;
            std::int64_t at = now_ + next_random() % kEngineBlock;
            const auto group = static_cast<std::uint8_t>(next_random() % b_.groups);
            for (int i = 0; i < pops && pop_count_ < static_cast<int>(pops_.size()); ++i) {
                const std::int64_t size = 39321 + ((26214 * next_random()) >> 16);
                pops_[static_cast<std::size_t>(pop_count_++)] = {
                    at,
                    static_cast<std::int32_t>(
                        (((kPopGain * std::int64_t{b_.afterfire}) >> 16) * size) >> 16),
                    group};
                at += 144 + next_random() % 432;
            }
        }
    }
    inc_step_ = (inc_to_ - inc_) / kEngineBlock;
}

void EngineModel::add_pulse(std::int32_t amp, std::int32_t flow, std::uint8_t group) noexcept {
    // It sounds once it has come down its group's pipe, and brings its turbulence then.
    if (amp <= 0 && flow <= 0) {
        return;
    }
    if (active_ < kMaxActivePulses) {
        pulses_[static_cast<std::size_t>(active_++)] = {-b_.delay[group], amp, flow, group};
    } else {
        ++dropped_;
    }
}

void EngineModel::fire(int event) noexcept {
    const auto e = static_cast<std::size_t>(event);
    // Its size: the load's (`closed` at none: the closed throttle's manifold pressure, rising in a
    // straight line to full at full load), the cylinder's trim, and a random jitter, half as large
    // again at no load; and at low load a rare misfire (2% at none, none from a quarter load),
    // barely a pulse. A stopped engine's cylinders don't fire at all as it spins down.
    if (firing()) {
        const std::int64_t by_load = b_.closed + (((kUnity - b_.closed) * load_) >> 16);
        const std::int64_t jitter =
            (std::int64_t{b_.jitter} * (kUnity + (kUnity - load_) / 2)) >> 16;
        const std::int64_t spread = (jitter * normal()) >> 16;
        std::int64_t amp = (((by_load * b_.event_gain[e]) >> 16) * (kUnity + spread)) >> 16;
        amp = std::max<std::int64_t>(amp, by_load / 20);
        if (load_ < kUnity / 4 && next_random() < ((kUnity / 4 - load_) * 4 * 1311) >> 16) {
            amp /= 8;
        }
        if (hurt_ && fault_.misses()) {
            amp /= 12; // a stroke with no fire in it: only what it pumps
        }
        add_pulse(static_cast<std::int32_t>(amp), static_cast<std::int32_t>((amp * b_.flow) >> 16),
                  b_.event_group[e]);
    }
    // When the next fires: its angle's gap, and its own random timing shift.
    const int next = (event + 1) % b_.events;
    std::int64_t gap = static_cast<std::uint32_t>(b_.event_phase[static_cast<std::size_t>(next)] -
                                                  b_.event_phase[e]);
    if (gap == 0) {
        gap = kCycle;
    }
    const std::int64_t interval = kCycle / b_.events;
    const std::int64_t most = interval * 2 / 5;
    const std::int64_t shift =
        std::clamp<std::int64_t>((((interval * b_.timing) >> 16) * normal()) >> 16, -most, most);
    to_next_ += gap + shift - shift_;
    shift_ = shift;
    next_event_ = next;
}

std::int32_t EngineModel::sample() noexcept {
    inc_ += inc_step_;
    to_next_ -= inc_;
    for (int guard = 0; to_next_ <= 0 && b_.events > 0 && guard < 4; ++guard) {
        fire(next_event_);
    }
    // Afterfire pops due: a pop carries more turbulence than a firing, its size x (1 + flow).
    for (int i = 0; i < pop_count_;) {
        Pop& p = pops_[static_cast<std::size_t>(i)];
        if (now_ >= p.at) {
            add_pulse(p.amp,
                      p.amp + static_cast<std::int32_t>((std::int64_t{p.amp} * b_.flow) >> 16),
                      p.group);
            p = pops_[static_cast<std::size_t>(--pop_count_)];
        } else {
            ++i;
        }
    }
    // The pulses into their groups, each once it has come down its pipe.
    std::array<std::int64_t, kEngineGroups> x{};
    for (int i = 0; i < active_;) {
        Pulse& p = pulses_[static_cast<std::size_t>(i)];
        if (p.t >= pulse_.length) {
            p = pulses_[static_cast<std::size_t>(--active_)];
            continue;
        }
        if (p.t >= 0) {
            if (p.t == 0) {
                flow_env_[p.group] =
                    std::min<std::int64_t>(4 * std::int64_t{kUnity}, flow_env_[p.group] + p.flow);
            }
            x[p.group] += (std::int64_t{pulse_.table[static_cast<std::size_t>(p.t)]} * p.amp) >> 16;
        }
        ++p.t;
        ++i;
    }
    // Each group: the pulse heard straight, and through its ring with its flow noise; then the
    // formants on all the groups' sound at once (a resonator is linear, so that's each group's
    // through them, summed).
    std::int64_t direct = 0;
    std::int64_t exhaust = 0;
    std::int64_t all = 0;
    for (int k = 0; k < b_.groups; ++k) {
        const auto g = static_cast<std::size_t>(k);
        // The flow noise: turbulence, its spectrum falling 12 dB an octave above kFlowCutMhz, the
        // pulses' envelope on it.
        flow_env_[g] = (flow_env_[g] * flow_decay_) >> 30;
        const std::int64_t turbulence = 4 * std::int64_t{flow_cut_[g].low(noise())};
        const std::int64_t in = x[g] + ((turbulence * flow_env_[g]) >> 16);
        // Held to the resonators' range (only a pile of pulses at the spec's extremes gets near
        // it).
        const auto in32 =
            static_cast<std::int32_t>(std::clamp<std::int64_t>(in, -(1 << 20), 1 << 20));
        direct += x[g];
        all += in;
        if (b_.ring[g].mhz > 0) {
            exhaust += (std::int64_t{ring_[g].band(in32)} * b_.ring[g].gain) >> 16;
        }
    }
    exhaust += (std::clamp<std::int64_t>(direct, -(1 << 20), 1 << 20) * b_.direct) >> 16;
    const auto all32 =
        static_cast<std::int32_t>(std::clamp<std::int64_t>(all, -(1 << 20), 1 << 20));
    for (int r = 0; r < b_.resonances; ++r) {
        exhaust += (std::int64_t{res_[static_cast<std::size_t>(r)].band(all32)} *
                    b_.resonance[static_cast<std::size_t>(r)].gain) >>
                   16;
    }
    // A turbo's muffle: the exhaust through the turbine, darker and quieter (12 dB an octave).
    if (b_.muffle_mhz > 0) {
        const auto e =
            static_cast<std::int32_t>(std::clamp<std::int64_t>(exhaust, -(1 << 24), 1 << 24));
        exhaust = (std::int64_t{muffle_.low(e)} * b_.muffle_level) >> 16;
    }
    // Flame-damping shrouds (the Mosquito's, decided 44): the exhaust through them, duller and its
    // bark softer, the same way.
    if (b_.shrouded && b_.shroud_mhz > 0) {
        const auto e =
            static_cast<std::int32_t>(std::clamp<std::int64_t>(exhaust, -(1 << 24), 1 << 24));
        exhaust = (std::int64_t{shroud_.low(e)} * b_.shroud_level) >> 16;
    }
    std::int64_t out = exhaust;
    // The cooling fan's hum.
    if (b_.fan_per_turn > 0) {
        fan_phase_ += static_cast<std::uint32_t>((inc_ * 2 * b_.fan_per_turn) >> 16);
        out += (fan_amp_ * (sine_q31(fan_phase_) >> 16)) >> 15;
    }
    // The supercharger's whine, a tone a stage.
    for (int st = 0; st < b_.whines; ++st) {
        const auto i = static_cast<std::size_t>(st);
        whine_phase_[i] += static_cast<std::uint32_t>((inc_ * 2 * b_.whine_per_turn[i]) >> 16);
        out += (((whine_amp_ * whine_fade_[i]) >> 16) * (sine_q31(whine_phase_[i]) >> 16)) >> 15;
    }
    // The prop: its harmonics' table at the blade-pass, and its blades' noise swelling with each.
    prop_phase_ += static_cast<std::uint32_t>((inc_ * 2 * b_.blade_pass_per_turn) >> 16);
    {
        const std::size_t i = prop_phase_ >> 24u;
        const std::int64_t frac = (prop_phase_ >> 8u) & 0xffffu;
        const std::int64_t a = prop_[i];
        out += a + (((prop_[i + 1] - a) * frac) >> 16);
    }
    if (blade_noise_amp_ > 0) {
        const std::int32_t hiss = noise();
        const std::int64_t swell = 32768 + (sine_q31(prop_phase_) >> 17);
        out += (((std::int64_t{blade_noise_.band(hiss)} * blade_noise_amp_) >> 16) * swell) >> 16;
    }
    out = (out * kEngineGain) >> 16;
    if (b_.highcut_mhz > 0) {
        // The high-cut, at the spec's cutoff times the tuning's scale as it glides (decided 50).
        if (const std::int32_t c = highcut_at(highcut_scale_.next()); c != cut_[0].cutoff()) {
            cut_[0].set_cutoff(c);
            cut_[1].set_cutoff(c);
        }
        const auto o =
            static_cast<std::int32_t>(std::clamp<std::int64_t>(out, -(1 << 24), 1 << 24));
        out = cut_[1].low(cut_[0].low(o));
    }
    if (hurt_) {
        out += fault_.next(inc_); // its knock, its grinding and its blows: the engine's own metal
    }
    if (held_) {
        level_at_ += level_step_;
        out = (out * (level_at_ >> 16u)) >> 16u;
    }
    if (hurt_) {
        out = under_ceiling(out);
    }
    ++now_;
    return static_cast<std::int32_t>(out);
}

void EngineModel::rest_after(std::int32_t x) noexcept {
    // (a filter at rest may hold its last bit or two)
    const bool over = active_ == 0 && pop_count_ == 0;
    quiet_ = over && x >= -2 && x <= 2 ? quiet_ + 1 : 0;
    gone_ = over ? gone_ + 1 : 0;
    if (gone_ >= kPopsGone && x >= -kPopsHeld && x <= kPopsHeld) {
        quiet_ = kPopsRest;
    }
    if (quiet_ < kPopsRest) {
        return;
    }
    // Rung out: every filter emptied, so the next pop sounds as the first did.
    flow_env_ = {};
    for (Svf& c : flow_cut_) {
        c.settle(0);
    }
    for (Resonator& r : ring_) {
        r.clear();
    }
    for (Resonator& r : res_) {
        r.clear();
    }
    muffle_.settle(0);
    for (Svf& c : cut_) {
        c.settle(0);
    }
}

void EngineModel::render(std::int16_t* out, int count) noexcept {
    for (int i = 0; i < count; ++i) {
        if (block_pos_ == 0) {
            control();
        }
        if (resting()) {
            const int n = std::min(count - i, kEngineBlock - block_pos_);
            std::fill_n(out + i, n, std::int16_t{0});
            now_ += n;
            block_pos_ = (block_pos_ + n) % kEngineBlock;
            i += n - 1;
            continue;
        }
        block_pos_ = (block_pos_ + 1) % kEngineBlock;
        const std::int32_t x = sample();
        over_ += x > 32'767 || x < -32'768 ? 1 : 0;
        out[i] = saturate16(x);
        if (b_.events == 0) {
            rest_after(x);
        }
    }
}

std::uint32_t engine_seed(std::string_view variant, int engine, int voice) noexcept {
    Fnv1a h;
    for (const char c : variant) {
        h.add_byte(static_cast<std::uint8_t>(c));
    }
    h.add_int(engine);
    h.add_int(voice);
    return static_cast<std::uint32_t>(splitmix64(h.value()));
}

std::vector<std::int16_t> render_engine(const EngineBuild& build, std::uint32_t seed,
                                        const EngineInputs& in, int count, int settle,
                                        int change_at, const EngineInputs& then,
                                        std::int64_t* dropped) {
    EngineModel m;
    m.start(build, seed, in);
    std::array<std::int16_t, kEngineBlock> skip{};
    for (int left = std::max(0, settle); left > 0; left -= kEngineBlock) {
        m.render(skip.data(), std::min(left, kEngineBlock));
    }
    std::vector<std::int16_t> out(static_cast<std::size_t>(std::max(0, count)));
    int at = 0;
    while (at < count) {
        int n = std::min(kEngineBlock, count - at);
        if (change_at > at && change_at < at + n) {
            n = change_at - at;
        }
        if (at == change_at) {
            m.set(then);
        }
        m.render(out.data() + at, n);
        at += n;
    }
    if (dropped != nullptr) {
        *dropped = m.dropped();
    }
    return out;
}

} // namespace wof
