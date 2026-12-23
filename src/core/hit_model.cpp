#include "core/hit_model.hpp"

#include <algorithm>
#include <span>

#include "core/engine_model.hpp"
#include "core/shot_parts.hpp"

namespace wof {
namespace {

using namespace shot;

// The rounds (design/sound_guns.md, The calibres' numbers), by Calibre.
constexpr std::array<HitRound, kCalibres> kRounds{{
    {108, 760, 0, false, 30},      // Rifle
    {400, 800, 0, false, 45},      // Heavy: armour-piercing incendiary
    {1'200, 800, 120, false, 160}, // Cannon20
    {13'610, 570, 0, true, 330},   // Cannon40: the Vickers S's solid shot
    {1'750, 730, 100, false, 170}, // Cannon23
    {3'300, 505, 850, false, 280}, // Cannon30: the MK 108's mine shell
    {3'300, 920, 200, false, 230}, // Cannon30L: the MK 101
    {6'600, 810, 200, false, 260}, // Cannon37
    {28'600, 892, 0, true, 390},   // Cannon57: the 6-pounder's solid shot
}};

// How long each table is, ms, by Calibre and HitSurface: past where the sound has died away.
constexpr std::array<std::array<std::int16_t, kHitSurfaces>, kCalibres> kTableMs{{
    // fabric, metal, engine, armour, wood
    {130, 200, 140, 480, 130}, // Rifle
    {150, 230, 160, 510, 150}, // Heavy
    {240, 290, 240, 560, 260}, // Cannon20
    {400, 480, 420, 620, 400}, // Cannon40
    {250, 290, 240, 560, 270}, // Cannon23
    {360, 360, 330, 600, 370}, // Cannon30
    {310, 330, 290, 590, 330}, // Cannon30L
    {340, 350, 310, 600, 360}, // Cannon37
    {480, 580, 520, 640, 480}, // Cannon57
}};

// A rifle round's hit: its energy as an RMS over 10 ms, sample units. 3 dB under the .303
// Browning's own shot, close (2,370), so that a cannon's hit on its own, 7 to 13 dB over it, is
// hardly held back by the stream's limiter, and a bigger round stays the louder.
constexpr std::int64_t kHitLevel = 1'680;
// Each variant's level (hundredths of a dB) and pitch.
constexpr std::array<std::int32_t, kHitVariants> kVariantCdb{0, 70, -70};
constexpr std::array<std::int64_t, kHitVariants> kVariantPitch{kUnity, kUnity * 106 / 100,
                                                               kUnity * 94 / 100};
// No hit peaks past this over its own level (8 dB): its sharpest samples are eased down to it, so a
// spiky hit isn't turned down by the stream's limiter where a smooth one of the same energy isn't,
// and a bigger round is always the louder.
constexpr std::int64_t kCrest = kUnity * 5 / 2;
// Each part's level before the surface's dB (any will do: the whole is brought to its level after).
constexpr std::int64_t kPart = 4'096;
// A fragment, a splinter or a torn thread rises over this (0.4 ms), as a rifle round's hit does.
constexpr int kGrainRise = 19;

// How slowly the slowest of a thud and of a burst x its scale die (core/shot_parts.hpp), us.
constexpr std::int64_t kThudUs = 25'000;
constexpr std::int64_t kBurstUs = 10'000;

// One mode of a ring: its pitch over the first's (thousandths), its level and how fast it dies (to
// 1/e, for a rifle round).
struct Mode {
    std::int32_t ratio_permille;
    std::int32_t cdb;
    std::int32_t tau_us;
};

// What a surface answers with.
struct Surface {
    // The impact: noise round this pitch (over s^(2/3)), dying over this x s^(2/3).
    std::int32_t impact_mhz;
    std::int32_t impact_us;
    std::int32_t impact_cdb;
    // The thud under it: its knock (over s^(1/2)), its panels' rattle under that.
    std::int32_t thud_mhz;
    std::int32_t rattle_cdb;
    std::int32_t thud_cdb;        // for a machine gun's round
    std::int32_t cannon_thud_cdb; // and a cannon's
    // The ring: the first mode's pitch, falling with the size of the hit (its total energy's s) to
    // this power (Q16), its modes dying as much slower.
    std::int32_t ring_mhz;
    std::int32_t ring_power;
    std::int32_t ring_cdb;
    std::span<const Mode> modes;
};

// The simply-supported plate's (1, 2.5, 4, 5, 6.5): the highest gone in 70 ms, the lowest in 200.
constexpr std::array<Mode, 5> kPlate{{{1000, 0, 28'000},
                                      {2500, -100, 22'000},
                                      {4000, -300, 16'000},
                                      {5000, -400, 13'000},
                                      {6500, -600, 10'000}}};
// A cast block's: close together, dead in 40-100 ms.
constexpr std::array<Mode, 5> kBlock{{{1000, 0, 14'000},
                                      {1700, -200, 12'000},
                                      {2600, -300, 9'000},
                                      {3900, -600, 7'000},
                                      {5300, -900, 5'000}}};
// An armour plate's ping, 2.1-3.98 kHz over every calibre and variant.
constexpr std::array<Mode, 4> kPing{
    {{1000, 0, 75'000}, {1210, -100, 60'000}, {1390, -300, 50'000}, {1500, -400, 42'000}}};
// A drum-tight skin's (a membrane's 1, 1.59, 2.14).
constexpr std::array<Mode, 3> kDrum{{{1000, 0, 4'000}, {1590, -100, 3'000}, {2140, -300, 2'400}}};
// Plywood's.
constexpr std::array<Mode, 3> kPly{{{1000, 0, 9'000}, {1550, -100, 7'000}, {2300, -300, 5'500}}};
// The tubes of a fabric plane's frame, a little, under its pop.
constexpr std::array<Mode, 2> kTubes{{{1000, 0, 12'000}, {2390, -200, 9'000}}};
constexpr std::int32_t kTubeMhz = 620'000;
constexpr std::int32_t kTubeCdb = -1200;

constexpr std::array<Surface, kHitSurfaces> kSurface{{
    {900'000, 2'400, -200, 125'000, -500, -200, -200, 1'150'000, kUnity / 5, -100, kDrum},
    {2'400'000, 2'200, 0, 150'000, -400, -100, 0, 460'000, kUnity / 4, 0, kPlate},
    {1'100'000, 2'600, -200, 100'000, -700, 0, 0, 230'000, kUnity / 5, -200, kBlock},
    {2'600'000, 1'800, -400, 110'000, -700, -900, -300, 2'500'000, kUnity / 12, 0, kPing},
    {1'300'000, 2'200, -300, 175'000, -900, -200, -200, 330'000, kUnity / 5, 0, kPly},
}};

// Fabric's tear: noise band-passed (Q 1.2) sweeping from this pitch down to that, torn in snaps
// this many a second at its start and its end, each dying over 1.5 ms, over a floor of this share
// of them. Its level, a machine gun's snap and a cannon's rip.
constexpr std::int32_t kTearQ = kUnity * 6 / 5;
constexpr std::int64_t kTearFromMhz = 3'200'000;
constexpr std::int64_t kTearToMhz = 700'000;
constexpr std::int64_t kTearFast = 420;
constexpr std::int64_t kTearSlow = 110;
constexpr std::int64_t kTearFloor = kUnity / 3;
constexpr std::int64_t kTearTauUs = 1'500;
constexpr std::int32_t kTearCdb = -300;
constexpr std::int32_t kCannonTearCdb = 100;
// A shell's burst: over the impact by the half spread of its energy against the blow's, and this;
// its fragments' rattle against the burst.
constexpr std::int32_t kBurstCdb = 200;
constexpr std::int32_t kFragmentCdb = -900;
// Solid shot's crash: structure torn through, noise from 120 Hz to 1.8 kHz dying over this x
// s^(1/3) (75 ms on the 57 mm), its debris, and how much more it rings.
constexpr std::int64_t kCrashTauUs = 40'000;
constexpr std::int32_t kCrashLowMhz = 1'800'000;
constexpr std::int32_t kCrashHighMhz = 120'000;
constexpr std::int32_t kCrashCdb = 100;
constexpr std::int32_t kDebrisCdb = -600;
constexpr std::int32_t kSolidRingCdb = 500;
constexpr std::int64_t kSolidRingTau = kUnity * 3 / 2;
// Wood's splinters, against its knock.
constexpr std::int32_t kSplinterCdb = -500;

using Samples = std::vector<std::int64_t>;

std::int64_t samples_of(std::int64_t us) noexcept {
    return us * kSampleRate / 1'000'000;
}

// x's last `tail` samples down to nothing, a smooth step.
void fade_out(Samples& x, std::size_t tail) noexcept {
    for (std::size_t i = 0; i < tail; ++i) {
        const std::int64_t w =
            static_cast<std::int64_t>(i) * kUnity / static_cast<std::int64_t>(tail);
        std::int64_t& v = x[x.size() - 1 - i];
        v = (v * ((((w * w) >> 16) * (3 * kUnity - 2 * w)) >> 16)) >> 16;
    }
}

// `part` (which may end sooner, faded out) into `out` at `gain` (Q16) of a full part, by energy.
void add_at(Samples& out, Samples& part, std::int64_t gain) {
    if (part.size() < out.size()) {
        fade_out(part, part.size() / 8);
    }
    normalise(part, (kPart * gain) >> 16);
    for (std::size_t i = 0; i < part.size(); ++i) {
        out[i] += part[i];
    }
}
void add(Samples& out, Samples& part, std::int32_t cdb) {
    add_at(out, part, gain_of_cdb(std::clamp(cdb, -6000, 2400)));
}

// x's peaks eased down under `most`: as they are up to half of it, then closing on it.
void ease(Samples& x, std::int64_t most) noexcept {
    const std::int64_t knee = std::max<std::int64_t>(1, most / 2);
    for (std::int64_t& v : x) {
        const std::int64_t a = v < 0 ? -v : v;
        if (a > knee) {
            const std::int64_t over = a - knee;
            const std::int64_t eased = knee + over * knee / (over + knee);
            v = v < 0 ? -eased : eased;
        }
    }
}

// The impact: noise low-passed at 2.2 x `mhz` and high-passed at a third of it, dying over
// `tau_us`.
void render_impact(Samples& out, std::int64_t mhz, std::int64_t tau_us, std::uint32_t seed) {
    std::uint32_t rng = seed;
    Svf low;
    low.set_cutoff(static_cast<std::int32_t>(std::min<std::int64_t>(mhz * 11 / 5, 18'000'000)));
    Svf high;
    high.set_cutoff(static_cast<std::int32_t>(mhz / 3));
    const std::int64_t d = decay_of(tau_us * kSampleRate * 256 / 1'000'000);
    std::int64_t env = kQ30;
    for (std::int64_t& x : out) {
        x = high.high(low.low(static_cast<std::int32_t>((noise(rng) * env) >> 30)));
        env = (env * d) >> 30;
    }
}

// A ring: `modes` over `mhz`, their dying times x `tau_q16`, each at a level of where the plate was
// struck (`rng`: down to 9 dB under its own). A plate struck hard starts a little sharp and settles
// (3%, over 4 ms).
void render_ring(Samples& out, std::span<const Mode> modes, std::int64_t mhz, std::int64_t tau_q16,
                 std::uint32_t& rng) {
    const std::int64_t dg = decay_of(samples_of(4'000) * 256);
    for (const Mode& m : modes) {
        const std::int64_t at = mhz * m.ratio_permille / 1000;
        const std::int32_t struck = -(xorshift(rng) % 900);
        auto phase = static_cast<std::uint32_t>(xorshift(rng)) << 16u;
        if (at >= kMaxToneMhz) {
            continue;
        }
        const std::int64_t amp = gain_of_cdb(m.cdb + struck);
        const std::int64_t step = phase_step(at);
        const std::int64_t d =
            decay_of(((m.tau_us * tau_q16) >> 16) * kSampleRate * 256 / 1'000'000);
        std::int64_t env = kQ30;
        std::int64_t sharp = kQ30;
        for (std::int64_t& x : out) {
            x += (((sine_q31(phase) >> 16) * env) >> 30) * amp >> 16;
            phase += static_cast<std::uint32_t>(step + (((step * 3 / 100) * sharp) >> 30));
            env = (env * d) >> 30;
            sharp = (sharp * dg) >> 30;
        }
    }
}

// One fragment, splinter or bit of debris: noise band-passed at `mhz` (Q `q`), rising smoothly over
// kGrainRise and dying over `tau` samples, `amp` high (Q16).
void add_grain(Samples& out, std::int64_t at, std::int32_t mhz, std::int32_t q, std::int64_t tau,
               std::int64_t amp, std::uint32_t& rng) {
    Resonator band;
    band.set(mhz, q);
    const std::int64_t d = decay_of(tau * 256);
    std::int64_t env = kQ30;
    const auto count = static_cast<std::int64_t>(out.size()) - at;
    // (the first samples low, so the band-pass's own start is under the rise too)
    for (std::int64_t i = 0; i < std::min<std::int64_t>(count, tau * 7 + kGrainRise); ++i) {
        const std::int64_t w = std::min<std::int64_t>(kUnity, i * kUnity / kGrainRise);
        const std::int64_t up = (((w * w) >> 16) * (3 * kUnity - 2 * w)) >> 16;
        const std::int64_t y = band.band(noise(rng));
        out[static_cast<std::size_t>(at + i)] += (((y * env) >> 30) * ((up * amp) >> 16)) >> 16;
        env = (env * d) >> 30;
    }
}

// `count` grains from `from` to `to` samples in, thinning out as they come, each at a pitch between
// `low_mhz` and `high_mhz`, 0.6-2.6 ms long, most of them small.
void render_grains(Samples& out, int count, std::int64_t from, std::int64_t to,
                   std::int32_t low_mhz, std::int32_t high_mhz, std::int32_t q,
                   std::uint32_t& rng) {
    for (int g = 0; g < count; ++g) {
        const std::int64_t u = xorshift(rng); // 0..65535
        const std::int64_t late = (u * u) >> 16;
        const std::int64_t at = from + (((to - from) * late) >> 16);
        const std::int64_t mhz =
            low_mhz + ((std::int64_t{high_mhz} - low_mhz) * xorshift(rng) >> 16);
        const std::int64_t tau = samples_of(600) + ((samples_of(2'000) * xorshift(rng)) >> 16);
        // Smaller the later, and by chance: from 1 down to a tenth.
        const std::int64_t size = xorshift(rng);
        const std::int64_t amp =
            (kUnity / 10 + ((size * size >> 16) * 9 / 10)) * (kUnity - late * 3 / 4) >> 16;
        if (at < static_cast<std::int64_t>(out.size())) {
            add_grain(out, at, static_cast<std::int32_t>(mhz), q, tau, amp, rng);
        }
    }
}

// Fabric tearing for `ms`.
void render_tear(Samples& out, std::int64_t ms, std::int64_t pitch, std::uint32_t& rng) {
    const std::int64_t length =
        std::min<std::int64_t>(static_cast<std::int64_t>(out.size()), ms * kSampleRate / 1000);
    const std::int64_t d = decay_of(samples_of(kTearTauUs) * 256);
    Resonator band;
    std::int64_t next = 0;   // the next thread's going
    std::int64_t since = 0;  // since the last went
    std::int64_t height = 0; // its height, and where it rose from
    std::int64_t from = 0;   //
    std::int64_t snap = 0;   // the snaps as they stand, Q16
    std::int64_t dying = 0;  // Q30: the last one's fall
    for (std::int64_t i = 0; i < length; ++i) {
        const std::int64_t w = i * kUnity / length;
        if (i % 32 == 0) {
            // Down evenly by octaves: from x (to / from)^w.
            const std::int64_t fall =
                pow_q16(kTearToMhz * kUnity / kTearFromMhz, static_cast<std::int32_t>(w));
            band.set(static_cast<std::int32_t>(((kTearFromMhz * fall) >> 16) * pitch >> 16),
                     kTearQ);
        }
        if (i >= next) {
            const std::int64_t rate = kTearFast + (((kTearSlow - kTearFast) * w) >> 16);
            const std::int64_t gap = kSampleRate / rate;
            // From a third of the usual gap to nearly twice it.
            next = i + std::max<std::int64_t>(kGrainRise,
                                              gap / 3 + ((gap * 4 / 3 * xorshift(rng)) >> 16));
            from = snap;
            height = kUnity / 4 + xorshift(rng) * 3 / 4;
            since = 0;
            dying = kQ30;
        }
        if (since < kGrainRise) {
            const std::int64_t r = since * kUnity / kGrainRise;
            const std::int64_t up = (((r * r) >> 16) * (3 * kUnity - 2 * r)) >> 16;
            snap = from + (((std::max(height, from) - from) * up) >> 16);
        } else {
            dying = (dying * d) >> 30;
            snap = (std::max(height, from) * dying) >> 30;
        }
        ++since;
        // The whole dies away: held for its first third, then down to nothing, no edge at its end.
        const std::int64_t left = std::min<std::int64_t>(kUnity, (kUnity - w) * 3 / 2);
        const std::int64_t env = (((left * left) >> 16) * (kTearFloor + snap)) >> 16;
        out[static_cast<std::size_t>(i)] = (std::int64_t{band.band(noise(rng))} * env) >> 16;
    }
}

// Solid shot's crash.
void render_crash(Samples& out, std::int64_t tau_us, std::uint32_t& rng) {
    Svf low;
    low.set_cutoff(kCrashLowMhz);
    Svf high;
    high.set_cutoff(kCrashHighMhz);
    const std::int64_t d = decay_of(tau_us * kSampleRate * 256 / 1'000'000);
    std::int64_t env = kQ30;
    // Lumpy, as structure goes a piece at a time: each piece 6-20 ms, at its own height.
    std::int64_t piece = 0;
    std::int64_t height = kUnity;
    std::int64_t now = kUnity;
    for (std::int64_t& x : out) {
        if (piece-- == 0) {
            piece = samples_of(6'000) + ((samples_of(14'000) * xorshift(rng)) >> 16);
            height = kUnity / 3 + xorshift(rng) * 2 / 3;
        }
        now += (height - now) >> 6; // (glides there over about 1.3 ms)
        const std::int64_t n = (noise(rng) * env) >> 30;
        x = high.high(low.low(static_cast<std::int32_t>((n * now) >> 16)));
        env = (env * d) >> 30;
    }
}

// A shell's burst (core/shot_parts.hpp's report, sized by its charge), the same whatever it
// strikes: it's most of what the bank costs to build, so it's made once for each calibre's variant.
Samples burst_of(Calibre c, int variant) {
    const HitRound& round = hit_round(c);
    if (round.filler_dg == 0) {
        return {};
    }
    const std::int64_t charge = scale_of(round.burst_j());
    Samples burst(static_cast<std::size_t>(samples_of((kBurstUs * charge * 7) >> 16)) + 1, 0);
    render_report(burst, 0, static_cast<std::int32_t>(kRefCentreMhz * kUnity / charge), charge,
                  seed_of(0x6275727374ull ^ (static_cast<std::uint64_t>(c) << 40u) ^
                          (static_cast<std::uint64_t>(variant) << 48u)));
    return burst;
}

// One hit, `burst` its shell's (burst_of; empty for a round with no explosive).
std::vector<std::int16_t> hit_of(Calibre c, HitSurface surface, int variant,
                                 std::int32_t level_spread, const Samples& burst) {
    const HitRound& round = hit_round(c);
    const auto si = static_cast<std::size_t>(surface);
    if (si >= kSurface.size()) {
        return {};
    }
    const Surface& s = kSurface[si];
    const auto v = static_cast<std::size_t>(variant);
    const auto count = static_cast<std::size_t>(hit_table_ms(c, surface)) *
                       static_cast<std::size_t>(kSampleRate / 1000);
    const bool cannon = c != Calibre::Rifle && c != Calibre::Heavy;
    const std::int64_t pitch = kVariantPitch[v];
    // Each part's noise its own: by the calibre, the surface, the variant and the part.
    const auto seed = [&](std::uint64_t part) {
        return seed_of(0x68697473ull ^ (static_cast<std::uint64_t>(c) << 16u) ^
                       (static_cast<std::uint64_t>(si) << 24u) ^ (std::uint64_t{v} << 32u) ^
                       (part << 40u));
    };
    // The blow's scale, the burst's, and both's: how big the whole is.
    const std::int64_t blow = scale_of(round.blow_j());
    const std::int64_t size = scale_of(round.energy_j());
    const std::int64_t blow_23 = pow_q16(blow, kUnity * 2 / 3);
    Samples out(count, 0);
    // One part at a time, silent, long enough for what dies over `tau_us` to be gone (60 dB down).
    Samples part;
    const auto fresh = [&](std::int64_t tau_us) {
        part.assign(std::min(count, static_cast<std::size_t>(samples_of(tau_us * 7)) + 1), 0);
    };
    const auto whole = [&]() { part.assign(count, 0); };

    // The impact.
    const std::int64_t impact_us = (s.impact_us * blow_23) >> 16;
    fresh(impact_us);
    render_impact(part, (s.impact_mhz * pitch) / blow_23, impact_us, seed(1));
    add(out, part, s.impact_cdb);
    // The thud under it.
    fresh(kThudUs);
    const std::int64_t knock = s.thud_mhz * pitch / pow_q16(blow, kUnity / 2);
    render_thump(part, 0, static_cast<std::int32_t>(std::max<std::int64_t>(40'000, knock)), seed(2),
                 s.rattle_cdb);
    add(out, part, cannon ? s.cannon_thud_cdb : s.thud_cdb);
    // The surface's ring.
    std::uint32_t rng = seed(3);
    const std::int64_t bigger = pow_q16(size, s.ring_power);
    const bool rings = surface != HitSurface::Fabric && surface != HitSurface::Wood;
    const std::int64_t slower = round.solid && rings ? (bigger * kSolidRingTau) >> 16 : bigger;
    fresh((s.modes[0].tau_us * slower) >> 16); // (the first dies the slowest)
    render_ring(part, s.modes, s.ring_mhz * pitch / bigger, slower, rng);
    add(out, part, s.ring_cdb + (round.solid && rings ? kSolidRingCdb : 0));
    if (surface == HitSurface::Fabric) {
        fresh((kTubes[0].tau_us * bigger) >> 16);
        render_ring(part, kTubes, kTubeMhz * pitch / bigger, bigger, rng);
        add(out, part, kTubeCdb);
        whole();
        render_tear(part, round.tear_ms, pitch, rng);
        add(out, part, cannon ? kCannonTearCdb : kTearCdb);
    } else if (surface == HitSurface::Wood) {
        // Splinters: a few for a machine gun's round, a shower for a cannon's.
        whole();
        render_grains(part, cannon ? 26 + static_cast<int>((4 * size) >> 16) : 9, kGrainRise,
                      std::int64_t{round.tear_ms} * kSampleRate / 1000, 1'100'000, 4'200'000,
                      kUnity * 2, rng);
        add(out, part, kSplinterCdb + (cannon ? 200 : 0));
    }
    // A shell's burst and its fragments, or solid shot's crash and its debris.
    if (round.filler_dg > 0) {
        const std::int64_t charge = scale_of(round.burst_j());
        part.assign(burst.begin(),
                    burst.begin() + static_cast<std::ptrdiff_t>(std::min(count, burst.size())));
        // In dB: half of 10 log10 of the energies' ratio, as a gain sqrt(sqrt(ratio)).
        const std::int64_t over = ratio_pow(round.burst_j(), round.blow_j(), kUnity / 4);
        add_at(out, part, (gain_of_cdb(kBurstCdb) * over) >> 16);
        whole();
        std::uint32_t frag = seed(4);
        const bool soft = surface == HitSurface::Fabric || surface == HitSurface::Wood;
        render_grains(part, 14 + static_cast<int>((3 * charge) >> 16), samples_of(4'000),
                      samples_of(40'000) + ((samples_of(22'000) * charge) >> 16),
                      soft ? 900'000 : 1'400'000, soft ? 3'000'000 : 4'600'000, kUnity * 3, frag);
        add(out, part, kFragmentCdb + (soft ? -300 : 0));
    }
    if (round.solid) {
        std::uint32_t crash = seed(5);
        const std::int64_t crash_us = (kCrashTauUs * pow_q16(blow, kUnity / 3)) >> 16;
        fresh(crash_us);
        render_crash(part, crash_us, crash);
        add(out, part, kCrashCdb);
        whole();
        render_grains(part, 24, samples_of(8'000), samples_of(150'000), 500'000, 2'600'000,
                      kUnity * 4, crash);
        add(out, part, kDebrisCdb);
    }

    // To its level, the round's energy and its burst's, at the spread, over a rifle round's, its
    // peaks eased; up from nothing (decided 45) and away to nothing over the table's last eighth;
    // and what that took from its level given back.
    const std::int32_t spread = std::clamp(level_spread, 0, 2 * kUnity) / 2;
    const std::int64_t level =
        ratio_pow(round.energy_j(), hit_round(Calibre::Rifle).energy_j(), spread);
    const std::int64_t loud = (((kHitLevel * level) >> 16) * gain_of_cdb(kVariantCdb[v])) >> 16;
    const auto to_level = [&]() {
        normalise(out, loud);
        ease(out, (loud * kCrest) >> 16);
    };
    to_level();
    rise(out, 0, rise_samples(blow));
    fade_out(out, count / 8);
    to_level();
    normalise(out, loud);
    std::vector<std::int16_t> samples(count);
    std::transform(out.begin(), out.end(), samples.begin(),
                   [](std::int64_t x) { return saturate16(x); });
    return samples;
}

} // namespace

const char* surface_word(HitSurface s) noexcept {
    switch (s) {
    case HitSurface::Fabric:
        return "fabric";
    case HitSurface::Metal:
        return "metal";
    case HitSurface::Engine:
        return "engine";
    case HitSurface::Armour:
        return "armour";
    case HitSurface::Wood:
        return "wood";
    }
    return "?";
}

bool parse_surface(std::string_view word, HitSurface& out) noexcept {
    for (int s = 0; s < kHitSurfaces; ++s) {
        if (word == surface_word(static_cast<HitSurface>(s))) {
            out = static_cast<HitSurface>(s);
            return true;
        }
    }
    return false;
}

const HitRound& hit_round(Calibre c) noexcept {
    const auto i = static_cast<std::size_t>(c);
    return kRounds[i < kRounds.size() ? i : 0];
}

int hit_table_ms(Calibre c, HitSurface s) noexcept {
    const auto i = static_cast<std::size_t>(c);
    const auto k = static_cast<std::size_t>(s);
    return i < kTableMs.size() && k < kTableMs[i].size() ? kTableMs[i][k] : 0;
}

std::vector<std::int16_t> build_hit(Calibre c, HitSurface surface, int variant,
                                    std::int32_t level_spread) {
    const int v = std::clamp(variant, 0, kHitVariants - 1);
    return hit_of(c, surface, v, level_spread, burst_of(c, v));
}

HitTables build_hit_tables(std::int32_t level_spread) {
    HitTables t;
    t.level_spread = level_spread;
    for (int c = 0; c < kCalibres; ++c) {
        std::array<Samples, kHitVariants> bursts;
        for (int v = 0; v < kHitVariants; ++v) {
            bursts[static_cast<std::size_t>(v)] = burst_of(static_cast<Calibre>(c), v);
        }
        for (int s = 0; s < kHitSurfaces; ++s) {
            for (int v = 0; v < kHitVariants; ++v) {
                const std::vector<std::int16_t> hit =
                    hit_of(static_cast<Calibre>(c), static_cast<HitSurface>(s), v, level_spread,
                           bursts[static_cast<std::size_t>(v)]);
                t.sounds.push_back({static_cast<std::int32_t>(t.samples.size()),
                                    static_cast<std::int32_t>(hit.size())});
                t.samples.insert(t.samples.end(), hit.begin(), hit.end());
            }
        }
    }
    return t;
}

} // namespace wof
