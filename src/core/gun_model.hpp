#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "core/gun_spec.hpp"
#include "core/synth.hpp"

namespace wof {

// The gun model (#408; design/sound_guns.md, The gun model): a gun type's shot tables, built at
// load from its real figures (core/gun_spec.hpp), which the gun voice (core/gun_voice.hpp) sounds a
// plane's guns from, each real gun a barrel on its own clock.
//
// The tables (build_gun_tables), each `variants` times (its own noise, +-1 dB):
//   the report: its crack, the muzzle blast's Friedlander pulse, (1 - t/T) e^(-t/T) with T = 1 /
//   (2 pi centre), and the blast's turbulent gas, noise band-passed at the centre and dying over
//   5 ms x s (est.), rendered at 4 times the rate and filtered down so its sharp front doesn't
//   alias, then risen from nothing over its first 0.4 ms x s, so no shot starts on a tick (decided
//   45); and its body (#408 step A2), the gas's lower roar, noise from a tenth of the centre to
//   half of it dying over 10 ms x s, 2 dB under the crack by energy (est.); the whole time-scaled
//   by s = (E / 3.0 kJ)^(1/3) (the centre 1,600 Hz / s unless the spec's `report` says), at its
//   level over the .303's: spread x 10 log10(E / 3.0 kJ) dB (spread 0.5) plus the spec's `blast`;
//   the mechanism: each event of the action's cycle (or the spec's own), placed at its phase of
//   the cycle at the rate it's built for, a metal transient (noise band-passed at its pitch, its
//   length) and the receiver's ring, quiet and short (three inharmonic modes at 2,400 Hz x (10 kg /
//   weight)^(1/3), decaying over its `ring` ms). Not heard since decided 45: every mix has it off
//   (kGunMixLevels), and then it isn't rendered, nor a lead kept for a bolt going home before the
//   shot. It comes back by that table;
//   the thump (yours only, through the airframe): a low knock at 120 Hz x (10 N s / impulse)^(1/4)
//   (40-120 Hz) gliding down onto its pitch, the airframe's body (noise round the knock) and a
//   broad panel rattle, at spread x 10 log10(impulse / 10 N s) dB over the .303's;
//   a laser's bolt (the spec's `laser`): instead of the report, mechanism and thump, a bright
//   falling chirp, the fundamental and a saw over an inharmonic ring, a low thrum and a noise
//   tick, each dying over its share of the chirp, at the energy's level in every mix (no thump,
//   no lead);
// each part brought to its level by its energy or its peak (GunLead), the mechanism's at its
// report's; mixed five ways (GunMix, those levels' dB): close (ARCADE, your guns), the cockpit's
// three installations (SIMULATION, your guns) and outside (others' guns: the report only). Every
// table starts at its shot.
// Integer maths only (Q16
// decays, the synth's sine table and Svf, xorshift noise), so a spec gives the same tables on
// every compiler; tests/test_gun_model.cpp pins them with golden hashes.

// The table mixes (design/sound_guns.md, The shot tables): close, the cockpit by installation
// (cowl, hub or nose; wing; gunner), outside.
enum class GunMix : std::uint8_t { Close, Cowl, Wing, Gunner, Outside };
inline constexpr int kGunMixes = 5;

// Each mix's report, mechanism and thump, hundredths of a dB (design/sound_guns.md, The shot
// tables, est., set by ear). The mechanism is off in every one (kGunMixOff; decided 45: the owner
// heard its events as a click after each shot; it was at -12 dB close, -6 in the cowl, -18 in the
// wing and -12 for the gunner). Outside has no thump either.
inline constexpr std::int32_t kGunMixOff = -100'00;
struct GunMixLevels {
    std::int32_t report_cdb;
    std::int32_t mechanism_cdb;
    std::int32_t thump_cdb;
};
using GunMixTable = std::array<GunMixLevels, kGunMixes>; // by GunMix
inline constexpr GunMixTable kGunMixLevels{{
    {0, kGunMixOff, -600},       // close
    {-600, kGunMixOff, 0},       // cowl, hub or nose
    {-300, kGunMixOff, -600},    // wing
    {-300, kGunMixOff, -1200},   // gunner
    {0, kGunMixOff, kGunMixOff}, // outside
}};
// Whether any mix of `mixes` has the mechanism: if none does, it isn't rendered, and what sets it
// (a spec's action, events, weight and ring) changes nothing you hear, but that a rotary gun's
// tables are shorter (core/gun_spec.hpp, gun_table_ms).
[[nodiscard]] bool mechanism_heard(const GunMixTable& mixes = kGunMixLevels) noexcept;

// How a shot's parts are balanced (decided 30 and 37; design/sound_guns.md, The shot tables): each
// part (the report, the mechanism, the thump) is brought to its level before the mix's dB apply.
//   Crack: each by its energy (a short sound is heard by its energy). The report leads, about
//     6 dB over the thump in the close mix; the reference.
//   Thump (the owner's pick, decided 37: "thump-led + crack"): the thump and the mechanism by
//     their peaks, the thump lifted 3 dB more, for the thump's weight; the report by its energy,
//     2 dB over the thump's as the close mix hears it, for its crack. So every gun's report has
//     about 2 dB more energy than its thump.
enum class GunLead : std::uint8_t { Crack, Thump };
inline constexpr int kGunLeads = 2;
[[nodiscard]] const char* lead_word(GunLead lead) noexcept; // "crack", "thump"

// The gun sound's numbers (design/sound_guns.md; the tuning's sound.gun_* keys, core/gun_listen.hpp
// gun_params_of): the tables' (lead, level_spread) and the gun voice's (the rest).
struct GunSoundParams {
    // Thump-led (decided 37), or crack-led (decided 30).
    GunLead lead = GunLead::Thump;
    // The share of the real level spread, 10 log10 of the energy (or impulse) ratio, the reports
    // (and thumps) keep (Q16): half, so a 57 mm is 13 dB over a .303, not 26.
    std::int32_t level_spread = kUnity / 2;
    // A slot's other barrels run up to this share faster or slower than barrel 0 (Q16).
    std::int32_t detune = 1311; // 0.02 (sound.gun_detune), to the nearest
    // Each barrel's first shot comes up to this late (ms), as real guns' solenoids and bolts don't
    // move as one.
    std::int32_t start_ms = 25;
    // The voice's limiter (decided 35; design/sound_guns.md, The gun voice's limiter), all est.:
    // the voice is driven drive_cdb (hundredths of a dB) into a look-ahead peak limiter that holds
    // it under ceiling_cdb (dBFS), its gain coming down over attack_us (its look-ahead) and back up
    // over release_ms (to 1/e).
    std::int32_t drive_cdb = 900;
    std::int32_t ceiling_cdb = -300;
    std::int32_t attack_us = 1000;
    std::int32_t release_ms = 40;
    // The shared body (design/sound_guns.md, One voice per firing plane): the two resonances under
    // the voice's shots, the airframe's under your own guns', the air's (`air`) under others'
    // (core/gun_voice.hpp, kGunBody and kGunAir).
    bool body = true;
    bool air = false;

    friend constexpr bool operator==(const GunSoundParams&, const GunSoundParams&) = default;
};

// The longest a table may be, any lead included (a second): a lead is cut to fit.
inline constexpr int kMaxGunTableSamples = kSampleRate;

// A gun type's tables at one rate (the rate its mechanism's events are placed at; with the
// mechanism off, the same at any).
struct GunTables {
    std::int32_t rpm = 0;          // one gun's rate the events are placed at
    GunLead lead = GunLead::Crack; // how its parts were balanced
    bool laser = false;            // a laser bolt: its cannons fire together (no start delay)
    // Samples of each table before the shot: 0, or with the mechanism in a mix an open bolt's lead.
    std::int32_t pre = 0;
    std::int32_t length = 0; // samples a table, `pre` included
    int variants = 0;
    std::int32_t jitter = 0;           // the spec's: each shot's timing spread (Q16 of the cycle)
    std::int32_t report_mhz = 0;       // what it was built with: the report's centre,
    std::int32_t ring_mhz = 0;         // the receiver ring's pitch (the mechanism's)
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
// gun's rate, mixed as `mixes` says (the game's; a test's own can have the mechanism in it). Built
// on the loader or the main thread, never the audio thread (it allocates).
[[nodiscard]] GunTables build_gun_tables(const GunSoundSpec& spec, std::string_view id, int rpm,
                                         const GunSoundParams& p = {},
                                         const GunMixTable& mixes = kGunMixLevels);

inline constexpr int kMaxGunSlots = 4;      // core/planes.hpp's kMaxGuns
inline constexpr int kMaxGunsPerSlot = 12;  // real guns a slot (GunSpec::barrels)
inline constexpr int kMaxGunPlayheads = 24; // shots sounding at once, a voice
inline constexpr int kGunBlock = 256;

// One slot as the gun voice plays it (core/gun_voice.hpp): a gun type's tables (null: an empty
// slot), which mix, one real gun's rate (GunSpec::rpm / barrels), how many real guns, and its gain
// in the voice (Q16; your gunner's under your own guns, core/gun_listen.hpp).
struct GunSlotPlay {
    const GunTables* tables = nullptr;
    GunMix mix = GunMix::Close;
    std::int32_t rpm = 0;
    int guns = 1;
    std::int32_t gain = kUnity;
};

} // namespace wof
