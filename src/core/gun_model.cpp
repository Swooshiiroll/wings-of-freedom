#include "core/gun_model.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>

#include "core/engine_model.hpp"
#include "core/shot_parts.hpp"

namespace wof {
namespace {

using namespace shot;

// A cycle at 1 rpm, in samples: 60 s.
constexpr std::int64_t kSamplesPerMinute = std::int64_t{60} * kSampleRate;

// The .303 Browning, the reference every gun's figures are over (design/sound_guns.md, The
// mechanism's cycle and The calibre's weight; its energy and report, core/shot_parts.hpp).
constexpr std::int64_t kRefWeightG = 10'000;
constexpr std::int64_t kRefRingMhz = 2'400'000;
constexpr std::int64_t kRefImpulseMns = 10'000;
constexpr std::int64_t kRefKnockMhz = 120'000;
constexpr std::int64_t kMinKnockMhz = 40'000;

// How loud and how shaped each part is: start values, set by ear (design/sound_guns.md, Still
// unconfirmed). Crack-led (GunLead::Crack), a part's level is its energy (a short sound is heard
// by its energy, not its peak): the RMS it would have over kLevelSamples (10 ms). The .303's
// report is at kReportLevel (sample units); the mix's dB set the thump (and the mechanism, off
// since decided 45) against it. kReportLevel puts a four-Hispano fit, the loudest of the step's
// guns together, at about -3 dBFS peak: the voice's own level, undriven, before own_guns or
// sim_own_guns turns it down.
constexpr std::int64_t kReportLevel = 2'131;
// Thump-led (GunLead::Thump, the default since decided 37), the thump and the mechanism are brought
// to their peaks: the .303's mechanism, were it heard, peaks at kThumpLedPeak (sample units), and
// its thump kThumpLeadCdb over that (decided 30: by peak alone the long thump only drew level with
// the report's energy). kThumpLedPeak puts four Hispanos at about -3 dBFS peak, as kReportLevel
// does.
constexpr std::int64_t kThumpLedPeak = 3'683;
constexpr std::int32_t kThumpLeadCdb = 300;
// Thump-led's crack (decided 37: "add more crack", keeping the thump's weight): the report (its
// crack, gas and body) is brought to an energy kThumpCrackCdb over the thump's as the close mix
// hears it (and the level spread's: the report's muzzle energy against the thump's impulse). By
// energy, not peak, so it's the same balance for every gun: by peak, a big gun's long report
// carried far more energy for its peak than a .303's, and a lift of a set dB left the .303 level
// with its thump and the Hispano almost back at crack-led. The one line to change after a listen.
constexpr std::int32_t kThumpCrackCdb = 200;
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

// x brought to `level` as `lead` reads a level: its energy, or its peak.
void bring_to(std::vector<std::int64_t>& x, std::int64_t level, GunLead lead) noexcept {
    if (lead == GunLead::Thump) {
        normalise_peak(x, level);
    } else {
        normalise(x, level);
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

// A laser bolt: a bright, falling chirp instead of a firearm's report (the XF-77 Starling's L-7s).
// The pitch drops from `laser_from` to `laser_to` over `laser_over`, easing out (the high
// frequencies lead), over a bright saw-and-sine fundamental, a quick inharmonic ring and a low
// thrum, with a short noise tick at the front. Each part decays in a share of the chirp, so the
// bolt is as long as its `laser` line says: the fundamental over a third of it, the ring over a
// sixth, the thrum over half, the tick over a twentieth (at least 2 ms). `pitch_q16` is this
// variant's small detune (Q16), `seed` its noise.
void render_laser(std::vector<std::int64_t>& out, std::size_t from, const GunSoundSpec& spec,
                  std::int32_t pitch_q16, std::uint32_t seed) {
    const std::size_t count = out.size() - from;
    if (count == 0) {
        return;
    }
    const auto pitched = [pitch_q16](std::int32_t mhz) {
        return static_cast<std::int64_t>(mhz) * pitch_q16 >> 16;
    };
    const std::int64_t from_mhz = pitched(spec.laser_from_mhz);
    const std::int64_t to_mhz = pitched(spec.laser_to_mhz);
    const std::int64_t over = std::clamp<std::int64_t>(
        std::int64_t{spec.laser_over_ms} * kSampleRate / 1000, 1, static_cast<std::int64_t>(count));
    // 2 ms to rise; the parts fall over their shares of the chirp.
    constexpr int kAttack = 96;
    const std::int64_t d_main = decay_of(over * 256 / 3);
    const std::int64_t d_high = decay_of(over * 256 / 6);
    const std::int64_t d_low = decay_of(over * 256 / 2);
    const std::int64_t d_click = decay_of(std::max<std::int64_t>(over * 256 / 20, 96 * 256));
    Svf click_hp;
    click_hp.set_cutoff(2'200'000); // the tick's air, above 2.2 kHz
    std::uint32_t rng = seed;
    std::uint32_t ph_fund = 0;
    std::uint32_t ph_high = 0;
    std::uint32_t ph_low = 0;
    std::int64_t e_main = kUnity;
    std::int64_t e_high = kUnity;
    std::int64_t e_low = kUnity;
    std::int64_t e_click = kUnity;
    for (std::size_t i = 0; i < count; ++i) {
        const std::int64_t w =
            std::min<std::int64_t>(static_cast<std::int64_t>(i), over) * kUnity / over;
        const std::int64_t left = kUnity - w;
        const std::int64_t ease = (left * left) >> 16; // fast at first, settling on `to`
        const std::int64_t f_mhz = to_mhz + (((from_mhz - to_mhz) * ease) >> 16);
        const std::int64_t attack =
            i < kAttack ? smooth(static_cast<std::int64_t>(i) * kUnity / kAttack) : kUnity;
        ph_fund += static_cast<std::uint32_t>(phase_step(f_mhz));
        ph_high += static_cast<std::uint32_t>(phase_step(f_mhz * 274 / 100)); // 2.74 x
        ph_low += static_cast<std::uint32_t>(phase_step(f_mhz / 2));
        const std::int32_t saw = static_cast<std::int32_t>(ph_fund >> 16) - 32768;
        const std::int32_t fund = static_cast<std::int32_t>(sine_q31(ph_fund) >> 16);
        const std::int32_t high = static_cast<std::int32_t>(sine_q31(ph_high) >> 16);
        const std::int32_t low = static_cast<std::int32_t>(sine_q31(ph_low) >> 16);
        const std::int32_t tick = click_hp.high(noise(rng));
        const std::int64_t main = (fund * 3 + saw * 2) / 5;
        std::int64_t x = main * ((e_main * attack) >> 16);
        x += (high * ((e_high * attack) >> 16)) * 36 / 100;
        x += (low * ((e_low * attack) >> 16)) * 20 / 100;
        x += (tick * ((e_click * attack) >> 16)) * 18 / 100;
        out[from + i] = x >> 16;
        e_main = (e_main * d_main) >> 30;
        e_high = (e_high * d_high) >> 30;
        e_low = (e_low * d_low) >> 30;
        e_click = (e_click * d_click) >> 30;
    }
}

} // namespace

// ---- What the figures give ----

bool mechanism_heard(const GunMixTable& mixes) noexcept {
    return std::any_of(mixes.begin(), mixes.end(),
                       [](const GunMixLevels& m) { return m.mechanism_cdb > kGunMixOff; });
}

const char* lead_word(GunLead lead) noexcept {
    return lead == GunLead::Thump ? "thump" : "crack";
}

std::int64_t gun_scale_q16(const GunSoundSpec& spec) noexcept {
    return scale_of(spec.energy_j);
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
                           const GunSoundParams& p, const GunMixTable& mixes) {
    GunTables t;
    t.rpm = std::clamp(rpm, 20, 7000);
    t.variants = std::clamp(spec.variants, 1, kMaxGunVariants);
    t.laser = spec.laser;
    t.jitter = std::clamp(spec.jitter, 0, kUnity / 10);
    t.report_mhz = report_mhz_of(spec);
    t.ring_mhz = ring_mhz_of(spec);
    t.knock_mhz = knock_mhz_of(spec);
    const std::int64_t cycle_q16 = (kSamplesPerMinute << 16) / t.rpm;
    // The mechanism, if any mix has it (none does, decided 45).
    const bool mechanism = mechanism_heard(mixes);
    std::array<GunEvent, kMaxGunEvents> events{};
    // A laser has no mechanism: its bolt starts at the shot, whatever the action would say.
    const int count = mechanism && !spec.laser ? gun_events(spec, events) : 0;
    // The lead: the earliest event before the shot (an open bolt's going home), cut to fit; none
    // without the mechanism, as it'd only be silence.
    const int after =
        (spec.laser ? gun_laser_table_ms(spec) : gun_table_ms(spec.calibre, spec.action)) *
        (kSampleRate / 1000);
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
    const std::int64_t close_thump = gain_of_cdb(mixes[0].thump_cdb);
    const std::int64_t crack_over = gain_of_cdb(kThumpCrackCdb);
    const std::int64_t spread_ratio = ((report_level * gain_of_cdb(spec.blast_cdb)) >> 16) *
                                      kUnity / std::max<std::int64_t>(1, thump_level);
    const std::uint64_t idh = id_hash(id);
    std::array<std::int32_t, kGunMixes> g_report{};
    std::array<std::int32_t, kGunMixes> g_mech{};
    std::array<std::int32_t, kGunMixes> g_thump{};
    for (std::size_t m = 0; m < mixes.size(); ++m) {
        const auto gain = [](std::int32_t cdb) { return cdb <= kGunMixOff ? 0 : gain_of_cdb(cdb); };
        g_report[m] = gain(mixes[m].report_cdb);
        g_mech[m] = gain(mixes[m].mechanism_cdb);
        g_thump[m] = gain(mixes[m].thump_cdb);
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
        if (spec.laser) {
            // The laser is its own report: a falling chirp, no muzzle noise, mechanism or thump,
            // at the energy's level in every mix (no lead).
            std::uint32_t vr = seed_of(idh ^ 0x6c61736572ull ^ (vv << 40u));
            const int pct = xorshift(vr) % 61 - 30; // -3% to +3%, each variant its own pitch
            const std::int32_t pitch = kUnity + kUnity * pct / 1000;
            render_laser(report, pre, spec, pitch, seed_of(idh ^ 0x6c6173657232ull ^ (vv << 40u)));
            normalise(report,
                      (((kReportLevel * report_level) >> 16) * gain_of_cdb(spec.blast_cdb) >> 16) *
                              var >>
                          16);
            if (v == 0) {
                t.report_peak = static_cast<std::int32_t>(peak_of(report));
            }
            for (int m = 0; m < kGunMixes; ++m) {
                const auto mi = static_cast<std::size_t>(m);
                std::int16_t* out =
                    t.samples.data() + (mi * static_cast<std::size_t>(t.variants) + vv) * length;
                for (std::size_t i = 0; i < length; ++i) {
                    std::int64_t x = (report[i] * g_report[mi]) >> 16;
                    const auto left = static_cast<std::int64_t>(length - 1 - i);
                    if (left < kFadeSamples) {
                        x = x * left / kFadeSamples;
                    }
                    out[i] = saturate16(x);
                }
            }
            continue;
        }
        // The mechanism at the report's level (the mix's dB set it against the report), the thump
        // at the impulse's.
        if (mechanism) {
            render_mechanism(mech, t.pre, events, count, cycle_q16, t.ring_mhz, spec.ring_ms,
                             seed_of(idh ^ 0x6d656368ull ^ (vv << 40u)));
            bring_to(mech, r_level, t.lead);
        }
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

} // namespace wof
