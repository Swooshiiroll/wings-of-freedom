#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "core/gun_spec.hpp"
#include "core/synth.hpp"

namespace wof {

// The gun model (#408; design/sound_guns.md, The gun model and Many guns at once): a gun type's
// shot tables, built at load from its real figures (core/gun_spec.hpp), and the player that sounds
// a plane's guns from them, each real gun a barrel on its own clock.
//
// The tables (build_gun_tables), each `variants` times (its own noise, +-1 dB):
//   the report: its crack, the muzzle blast's Friedlander pulse, (1 - t/T) e^(-t/T) with T = 1 /
//   (2 pi centre), and the blast's turbulent gas, noise band-passed at the centre and dying over
//   5 ms x s (est.), rendered at 4 times the rate and filtered down so its sharp front doesn't
//   alias; and its body (#408 step A2), the gas's lower roar, noise from a tenth of the centre to
//   half of it dying over 10 ms x s, 2 dB under the crack by energy (est.); the whole time-scaled
//   by s = (E / 3.0 kJ)^(1/3) (the centre 1,600 Hz / s unless the spec's `report` says), at its
//   level over the .303's: spread x 10 log10(E / 3.0 kJ) dB (spread 0.5) plus the spec's `blast`;
//   the mechanism: each event of the action's cycle (or the spec's own), placed at its phase of
//   the cycle at the rate it's built for, a metal transient (noise band-passed at its pitch, its
//   length) and the receiver's ring, quiet and short (three inharmonic modes at 2,400 Hz x (10 kg /
//   weight)^(1/3), decaying over its `ring` ms);
//   the thump (yours only, through the airframe): a low knock at 120 Hz x (10 N s / impulse)^(1/4)
//   (40-120 Hz) gliding down onto its pitch, the airframe's body (noise round the knock) and a
//   broad panel rattle, at spread x 10 log10(impulse / 10 N s) dB over the .303's;
// each part brought to its level by its energy or its peak (GunLead), the mechanism's at its
// report's; mixed five ways (GunMix, those levels' dB): close (ARCADE, your guns), the cockpit's
// three installations (SIMULATION, your guns) and outside (others' guns: the report only).
// Integer maths only (Q16
// decays, the synth's sine table and Svf, xorshift noise), so a spec gives the same tables on
// every compiler; tests/test_gun_model.cpp pins them with golden hashes.
//
// The player (GunPlayer) is the part of the gun voice that plays (design/sound_guns.md, The gun
// voice: build plan B puts it in the mixer, with its budgets, Doppler and the shared body): up to
// kMaxGunSlots slots, each a gun type's tables and its real guns, each gun a barrel firing on its
// own clock while the trigger is held. Barrel 0 of each slot fires at exactly the game's rate; the
// others are detuned (GunSoundParams::detune). The first barrel (slot 0's barrel 0) fires the
// instant the trigger is pressed (decided 29); every other barrel starts up to start_ms late. Every
// shot is jittered by the spec's `jitter` of its cycle. Each shot starts a playhead on one of the
// type's variants, read to its end; past kMaxGunPlayheads the oldest is dropped. It allocates
// nothing and takes no lock, so the audio thread can run it (src/game/CLAUDE.md).

// The table mixes (design/sound_guns.md, The shot tables): close, the cockpit by installation
// (cowl, hub or nose; wing; gunner), outside.
enum class GunMix : std::uint8_t { Close, Cowl, Wing, Gunner, Outside };
inline constexpr int kGunMixes = 5;

// Each mix's report, mechanism and thump, hundredths of a dB (design/sound_guns.md, The shot
// tables, est., set by ear). Outside has no mechanism and no thump (kGunMixOff).
inline constexpr std::int32_t kGunMixOff = -100'00;
struct GunMixLevels {
    std::int32_t report_cdb;
    std::int32_t mechanism_cdb;
    std::int32_t thump_cdb;
};
inline constexpr std::array<GunMixLevels, kGunMixes> kGunMixLevels{{
    {0, -1200, -600},            // close
    {-600, -600, 0},             // cowl, hub or nose
    {-300, -1800, -600},         // wing
    {-300, -1200, -1200},        // gunner
    {0, kGunMixOff, kGunMixOff}, // outside
}};

// How a shot's parts are balanced (decided 30 and 37; design/sound_guns.md, The shot tables): each
// part (the report, the mechanism, the thump) is brought to its level before the mix's dB apply.
//   Crack: each by its energy (a short sound is heard by its energy). The report leads, about
//     5 dB over the thump and mechanism in the close mix; the reference.
//   Thump (the owner's pick, decided 37: "thump-led + crack"): the thump and the mechanism by
//     their peaks, the thump lifted 3 dB more, for the thump's weight; the report by its energy,
//     2 dB over the thump's as the close mix hears it, for its crack. Every gun's report then has
//     about 2 dB more energy than its thump and mechanism together, its peak well over theirs.
enum class GunLead : std::uint8_t { Crack, Thump };
inline constexpr int kGunLeads = 2;
[[nodiscard]] const char* lead_word(GunLead lead) noexcept; // "crack", "thump"

// The gun sound's numbers (design/sound_guns.md: sound.gun_level_spread, gun_detune and
// gun_start_ms; their tuning keys come with build plan B, where the game plays guns).
struct GunSoundParams {
    // Thump-led (decided 37), or crack-led (decided 30).
    GunLead lead = GunLead::Thump;
    // The share of the real level spread, 10 log10 of the energy (or impulse) ratio, the reports
    // (and thumps) keep (Q16): half, so a 57 mm is 13 dB over a .303, not 26.
    std::int32_t level_spread = kUnity / 2;
    // A slot's other barrels run up to this share faster or slower than barrel 0 (Q16).
    std::int32_t detune = kUnity / 50;
    // Each barrel's first shot comes up to this late (ms), as real guns' solenoids and bolts don't
    // move as one.
    std::int32_t start_ms = 25;
};

// The longest a table may be, its lead included (a second): a lead is cut to fit.
inline constexpr int kMaxGunTableSamples = kSampleRate;

// A gun type's tables at one rate (the rate its mechanism's events are placed at).
struct GunTables {
    std::int32_t rpm = 0;          // one gun's rate the events are placed at
    GunLead lead = GunLead::Crack; // how its parts were balanced
    std::int32_t pre = 0;          // samples of each table before the shot (an open bolt's lead)
    std::int32_t length = 0;       // samples a table, `pre` included
    int variants = 0;
    std::int32_t jitter = 0;           // the spec's: each shot's timing spread (Q16 of the cycle)
    std::int32_t report_mhz = 0;       // what it was built with: the report's centre,
    std::int32_t ring_mhz = 0;         // the receiver ring's pitch
    std::int32_t knock_mhz = 0;        // and the thump's knock
    std::int32_t report_peak = 0;      // variant 0's report's peak at 0 dB (sample units)
    std::vector<std::int16_t> samples; // kGunMixes x variants x length, mix-major

    [[nodiscard]] const std::int16_t* table(GunMix mix, int variant) const noexcept {
        return samples.data() +
               (static_cast<std::size_t>(mix) * static_cast<std::size_t>(variants) +
                static_cast<std::size_t>(variant)) *
                   static_cast<std::size_t>(length);
    }
};

// What the spec's figures give (design/sound_guns.md, The report and The mechanism's cycle):
// s = (E / 3.0 kJ)^(1/3) (Q16); the report's centre (milli-Hz: the spec's `report`, else
// 1,600 Hz / s); the receiver ring's pitch (the spec's `ring`, else 2,400 Hz x (10 kg / weight)
// ^(1/3)); the thump's knock (120 Hz x (10 N s / impulse)^(1/4), 40-120 Hz).
[[nodiscard]] std::int64_t gun_scale_q16(const GunSoundSpec& spec) noexcept;
[[nodiscard]] std::int32_t report_mhz_of(const GunSoundSpec& spec) noexcept;
[[nodiscard]] std::int32_t ring_mhz_of(const GunSoundSpec& spec) noexcept;
[[nodiscard]] std::int32_t knock_mhz_of(const GunSoundSpec& spec) noexcept;

// The events a gun's cycle sounds: its spec's own, else its action's (design/sound_guns.md, The
// mechanism's cycle: the phases are the spec's, the pitches, levels and lengths est.), their
// pitches scaled by the gun's weight as its ring is. Returns how many.
[[nodiscard]] int gun_events(const GunSoundSpec& spec,
                             std::array<GunEvent, kMaxGunEvents>& out) noexcept;

// The tables of `spec` (gun type `id`: its noises' seed) with its events placed at `rpm`, one
// gun's rate. Built on the loader or the main thread, never the audio thread (it allocates).
[[nodiscard]] GunTables build_gun_tables(const GunSoundSpec& spec, std::string_view id, int rpm,
                                         const GunSoundParams& p = {});

inline constexpr int kMaxGunSlots = 4;      // core/planes.hpp's kMaxGuns
inline constexpr int kMaxGunsPerSlot = 12;  // real guns a slot (GunSpec::barrels)
inline constexpr int kMaxGunPlayheads = 24; // shots sounding at once, a voice
inline constexpr int kGunBlock = 256;

// One slot as the player plays it: a gun type's tables (null: an empty slot), which mix, one real
// gun's rate (GunSpec::rpm / barrels) and how many real guns.
struct GunSlotPlay {
    const GunTables* tables = nullptr;
    GunMix mix = GunMix::Close;
    std::int32_t rpm = 0;
    int guns = 1;
};

// A slot's random seed (design/sound_guns.md, Barrels out of step): from what fires (the plane's
// body index in the game; a name on the sheet) and the slot, never the clock.
[[nodiscard]] std::uint32_t gun_seed(std::string_view who, int slot) noexcept;

class GunPlayer {
  public:
    // Starts `slot_count` slots firing at sample 0 (the trigger pressed), each slot seeded by
    // `seeds[slot]`. Allocates nothing: the tables are read where they are, and must stay put and
    // unchanged while it plays.
    void start(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int slot_count,
               const std::array<std::uint32_t, kMaxGunSlots>& seeds,
               const GunSoundParams& p = {}) noexcept;
    // The trigger let go at `sample` (from the start): no barrel starts a shot there or later; the
    // shots playing ring out.
    void release_at(std::int64_t sample) noexcept { release_ = sample; }
    // The next `count` samples into `out`.
    void render(std::int16_t* out, int count) noexcept;

    [[nodiscard]] std::int64_t position() const noexcept { return now_; }
    [[nodiscard]] std::int64_t shots() const noexcept { return shots_; }
    [[nodiscard]] std::int64_t dropped() const noexcept { return dropped_; }
    [[nodiscard]] int playing() const noexcept { return head_count_; }
    // Let go, and every shot rung out.
    [[nodiscard]] bool done() const noexcept { return now_ >= release_ && head_count_ == 0; }
    // A slot's gun `gun` (0 to its guns - 1): its rate's detune (Q16; gun 0's is 0) and when its
    // first shot comes (samples from the start: its table's lead after its delay); 0 for a gun
    // the slot hasn't.
    [[nodiscard]] std::int32_t detune(int slot, int gun) const noexcept;
    [[nodiscard]] std::int64_t first_shot(int slot, int gun) const noexcept;

  private:
    struct Barrel {
        std::int64_t period_q16 = 0;  // samples between its shots, Q16
        std::int64_t nominal_q16 = 0; // its clock: the next shot's time before jitter
        std::int64_t due = 0;         // the next shot's table start (jittered; its lead before)
        std::int64_t first = 0;
        std::int32_t detune = 0;
        std::int32_t jitter = 0; // Q16 of its cycle
        std::uint8_t slot = 0;
        std::uint8_t gun = 0;
    };
    struct Playhead {
        const std::int16_t* table = nullptr;
        std::int32_t pos = 0; // into the table at the block's start (below 0: starts in it)
        std::int32_t length = 0;
    };

    void fire(Barrel& b, std::int64_t block_start) noexcept;
    std::int32_t next_random(int slot) noexcept; // 0..65535, a slot's own stream

    std::array<GunSlotPlay, kMaxGunSlots> slots_{};
    int slot_count_ = 0;
    std::array<std::uint32_t, kMaxGunSlots> rng_{};
    std::array<Barrel, kMaxGunSlots * kMaxGunsPerSlot> barrels_{};
    int barrel_count_ = 0;
    std::array<Playhead, kMaxGunPlayheads> heads_{}; // oldest first
    int head_count_ = 0;
    std::array<std::int32_t, kGunBlock> acc_{};
    std::int64_t now_ = 0;
    std::int64_t release_ = 0;
    std::int64_t shots_ = 0;
    std::int64_t dropped_ = 0;
};

// `held` samples of the slots firing, then on until every shot has rung out (at most `total`
// samples in all; at least `total` when `pad`), seeded per slot by gun_seed(who, slot). For the
// sound sheet and the tests, not the audio thread (it allocates the samples). `shots` and
// `dropped`, when given, are set to the player's.
[[nodiscard]] std::vector<std::int16_t>
render_guns(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int slot_count,
            std::string_view who, int held, int total, bool pad, const GunSoundParams& p = {},
            std::int64_t* shots = nullptr, std::int64_t* dropped = nullptr);

// ---- Build plan A's sheet: the five named guns and five fits ----
//
// Until the game's gun data names each gun's type (build plan 0, E1), the sheet describes its fits
// here (design/sound_guns.md, Who carries which, and the planes' data in core/planes.cpp): each
// slot's gun type, real guns and one gun's rate, and the cockpit installation its place gives
// (|side_u| up to 1.5 u on a single-engined plane: cowl or hub; else wing). Build plan B reads them
// from the game's data instead.

// The five named guns, each at its game rate a wing gun fires at (design/sound_guns.md, What tells
// the five named guns apart).
struct GunSheetGun {
    const char* id;
    std::int32_t rpm;
};
inline constexpr std::array<GunSheetGun, 5> kGunSheetGuns{{
    {"browning-303", 1150},
    {"mg17", 1200},
    {"browning-50", 800},
    {"mg151-20", 700},
    {"hispano-ii", 650},
}};

struct GunSheetSlot {
    const char* gun; // its spec's id
    int guns;
    std::int32_t rpm;
    GunMix cockpit; // its installation's cockpit mix (Cowl or Wing)
    // The gun type the game names, when the slot plays another's spec until its own is built
    // (nullptr: its own).
    const char* stands_for;
};
struct GunSheetFit {
    const char* id; // gun-<id>.wav: the plane and its GUNS step
    PlaneId plane;  // its cockpit (the SIMULATION render's muffle)
    const char* says;
    int slots;
    std::array<GunSheetSlot, kMaxGunSlots> slot;
};
inline constexpr std::array<GunSheetFit, 5> kGunSheetFits{{
    {"hurricane1-0",
     PlaneId::Hurricane1,
     "HURRICANE I, 8 X .303",
     4,
     {{{"browning-303", 2, 1150, GunMix::Wing, nullptr},
       {"browning-303", 2, 1150, GunMix::Wing, nullptr},
       {"browning-303", 2, 1150, GunMix::Wing, nullptr},
       {"browning-303", 2, 1150, GunMix::Wing, nullptr}}}},
    {"bf109f4-0",
     PlaneId::Bf109F4,
     "BF 109F-4, MG 151/20 + 2 X MG 17",
     3,
     {{{"mg151-20", 1, 700, GunMix::Cowl, nullptr},
       {"mg17", 1, 1000, GunMix::Cowl, nullptr},
       {"mg17", 1, 1000, GunMix::Cowl, nullptr},
       {}}}},
    {"p47d-0",
     PlaneId::P47D,
     "P-47D, 8 X .50",
     4,
     {{{"browning-50", 2, 800, GunMix::Wing, nullptr},
       {"browning-50", 2, 800, GunMix::Wing, nullptr},
       {"browning-50", 2, 800, GunMix::Wing, nullptr},
       {"browning-50", 2, 800, GunMix::Wing, nullptr}}}},
    // Its MG FFs have no spec until build plan B: the only 20 mm spec of step A plays them, at
    // their own rate, as a calibre's generic spec would (design/sound_guns.md, The gun spec files).
    {"fw190a3-0",
     PlaneId::Fw190A3,
     "FW 190A-3, 2 X MG 17 + 2 X MG 151/20 + 2 X MG FF",
     4,
     {{{"mg17", 2, 1000, GunMix::Cowl, nullptr},
       {"mg151-20", 2, 700, GunMix::Cowl, nullptr},
       {"mg151-20", 1, 520, GunMix::Wing, "mg-ff"},
       {"mg151-20", 1, 520, GunMix::Wing, "mg-ff"}}}},
    {"spitfire5b-0",
     PlaneId::Spitfire5b,
     "SPITFIRE VB, 2 X HISPANO + 4 X .303",
     4,
     {{{"hispano-ii", 1, 650, GunMix::Wing, nullptr},
       {"hispano-ii", 1, 650, GunMix::Wing, nullptr},
       {"browning-303", 2, 1150, GunMix::Wing, nullptr},
       {"browning-303", 2, 1150, GunMix::Wing, nullptr}}}},
}};

// How long the sheet fires: a gun's burst 1.5 s, a fit's 3 s (so its barrels drift through each
// other: two 2% apart meet every 2.6 s).
inline constexpr int kGunBurstSamples = kSampleRate * 3 / 2;
inline constexpr int kGunFitSamples = kSampleRate * 3;

// A sheet fit's slots, each on its gun's tables built at its rate (`tables[slot]`), in the close
// mix (ARCADE) or, `sim`, each slot's cockpit mix (SIMULATION).
[[nodiscard]] std::array<GunSlotPlay, kMaxGunSlots>
sheet_slots(const GunSheetFit& fit, const std::array<const GunTables*, kMaxGunSlots>& tables,
            bool sim) noexcept;

} // namespace wof
