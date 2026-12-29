#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/planes.hpp"
#include "core/sound_recipe.hpp"

namespace wof {

// A gun type's spec file (#408; design/sound_guns.md, The gun spec files):
// assets/sound/guns/<id>.txt, the real figures the gun model (core/gun_model.hpp) builds a gun
// type's shot tables from. Pure: the front end reads the file (a custom/sound/guns/ one of the same
// name first) and hands its text here. Numbers are read with integer maths only, so every compiler
// reads a file the same way and the model's golden hashes hold.
//
// One setting a line; '#' starts a comment; blank lines and indentation don't matter. Numbers are
// decimals, signed where a range goes below 0 (dB, a phase). Every mistake is listed with its line.
//
// clang-format off
//   gun 1                      the format: the first setting, always
//   like browning-303          start from another gun's file (its id: lower-case letters, digits
//                              and -), then change a line or two: each key given here replaces
//                              what it had (the first `event` line here replaces its events; the
//                              ones after it add). Right after `gun 1`; at most kMaxGunLikeDepth
//                              files deep
//   name BROWNING .303 MK II   the gun's name, as the sound sheet's pictures show it (1-24
//                              letters, digits, spaces, - . , / ( ))
//   calibre rifle              the game's calibre of its rounds (rifle, heavy, cannon20, cannon23,
//                              cannon30, cannon30l, cannon37, cannon40 or cannon57): how long its
//                              shot tables are (gun_table_ms)
//   energy 3.0                 its muzzle energy, kJ (0.5-2000): the report's size, s = (E / 3.0
//                              kJ)^(1/3), its centre 1,600 Hz / s and its level over the .303's
//                              (design/sound_guns.md, The report)
//   report 1600                optional: the report's centre, Hz (100-8000), in place of the
//                              energy's
//   blast 0                    optional: dB on the report (-12 to 12; 0), a short barrel's harder
//                              blast, set by ear
//   action open-bolt           its action, which places the mechanism's events in its cycle
//                              (design/sound_guns.md, The mechanism's cycle): closed-bolt,
//                              open-bolt, blowback, gas, delayed-blowback, recoil, loader or
//                              rotary. No mix has the mechanism since decided 45
//                              (core/gun_model.hpp, kGunMixLevels), so this, `event`, `weight`
//                              and `ring` change nothing you hear until one does again, but that
//                              `rotary` has a shorter table (gun_table_ms). Not needed with
//                              `laser`
//   event -0.06 3200 -2 2      optional: a mechanism event, in place of the action's: its phase (a
//                              share of the cycle, -0.5 to 1; 0 is the shot), the pitch its metal
//                              transient is band-passed at (Hz, 100-12000), its level (dB, -40 to
//                              12) and length (ms, 0.2-20). Up to kMaxGunEvents
//   weight 10                  the gun's weight, kg (1-2000): its receiver ring's pitch, 2,400 Hz x
//                              (10 kg / weight)^(1/3), and its action's events' pitch with it. Not
//                              needed with `laser`
//   impulse 10                 the recoil's impulse a shot, N s (1-10000): the cockpit thump's
//                              level over the .303's (10 N s) and its knock's pitch. Not needed
//                              with `laser`
//   ring 2400 6                optional: the receiver ring's pitch (Hz, 200-8000) and decay (ms,
//                              2-200: the time it falls to 1/e), in place of the weight's and
//                              kDefaultRingMs
//   variants 4                 optional: shot variants, each its own noise and +-1 dB (1-8; 4)
//   jitter 0.01                optional: each shot's timing spread, a share of its cycle (0-0.1;
//                              0.01)
//   spin 0                     optional: a rotary gun's spin-up, s (0-5; 0: none). Read, and
//                              played from build plan B (the M61A2)
//   laser 2400 500 0.11        optional: a laser cannon instead of a firearm: a bright falling
//                              chirp from this pitch to that one (Hz, 200-8000 and 100-8000), over
//                              this long (s, 0.02-0.5). Its table is a synthesized bolt, not a
//                              muzzle report (the XF-77 Starling's L-7s). Then `action`, `weight` and
//                              `impulse` are left out: its `calibre` still sets its damage and hit
//                              sound, and its `energy` its level (the L-7's 55.1 kJ is the 20 mm's
//                              figure, a stand-in so it sits among the 20 mm cannons)
// clang-format on

inline constexpr int kGunFormat = 1;
inline constexpr int kMaxGunEvents = 8;
inline constexpr int kMaxGunLikeDepth = 4;
inline constexpr int kMaxGunVariants = 8;
inline constexpr std::size_t kMaxGunName = 24;
// Without a `variants`, `jitter` or `ring` line (design/sound_guns.md, The gun spec files; the
// ring's decay est., set by ear: #408 step A2 halved it from 12 ms, its ringing heard as a plink).
inline constexpr int kDefaultGunVariants = 4;
inline constexpr std::int32_t kDefaultGunJitter = kUnity / 100;
inline constexpr std::int32_t kDefaultRingMs = 6;

// The actions (design/sound_guns.md, The mechanism's cycle): short recoil with a closed bolt or an
// open one, API blowback, gas with an open bolt (pan-fed), the Hispano's gas-unlocked delayed
// blowback, the big guns' recoil, the 6-pounder's autoloader and the M61's electric rotary.
enum class GunAction : std::uint8_t {
    ClosedBolt,
    OpenBolt,
    Blowback,
    Gas,
    DelayedBlowback,
    Recoil,
    Loader,
    Rotary,
};
inline constexpr int kGunActions = 8;

// The word each action is written with ("closed-bolt", ..., "rotary").
[[nodiscard]] const char* action_word(GunAction a) noexcept;
// The word each calibre is written with ("rifle", "heavy", "cannon20", ..., "cannon57").
[[nodiscard]] const char* calibre_word(Calibre c) noexcept;

// How long a firearm's shot tables are from the shot (design/sound_guns.md, The shot tables: 60 ms
// for rifle calibre and the M61A2, 80 ms heavy, 150 ms 20-23 mm, 200 ms 30 mm, 300 ms 37-40 mm,
// 450 ms 57 mm), in ms. A laser's table is its chirp and a tail instead: gun_laser_table_ms.
[[nodiscard]] int gun_table_ms(Calibre calibre, GunAction action) noexcept;

// A mechanism event: where in the cycle (Q16 of it, -0.5 to 1; 0 the shot), its transient's
// band (milli-Hz), level (hundredths of a dB) and length (microseconds).
struct GunEvent {
    std::int32_t phase = 0;
    std::int32_t mhz = 0;
    std::int32_t level_cdb = 0;
    std::int32_t us = 0;

    friend constexpr bool operator==(const GunEvent&, const GunEvent&) = default;
};

// A spec file read: plain numbers in integer units.
struct GunSoundSpec {
    std::string name;
    Calibre calibre = Calibre::Rifle;
    std::int32_t energy_j = 0;   // muzzle energy, joules
    std::int32_t report_mhz = 0; // 0: from the energy
    std::int32_t blast_cdb = 0;
    GunAction action = GunAction::ClosedBolt;
    // The file's own events (`event` lines, or its like's), in place of the action's; with none
    // given (custom_events false) the action's (action_events).
    bool custom_events = false;
    int event_count = 0;
    std::array<GunEvent, kMaxGunEvents> events{};
    std::int32_t weight_g = 0;
    std::int32_t impulse_mns = 0; // milli-N s
    std::int32_t ring_mhz = 0;    // 0: from the weight
    std::int32_t ring_ms = kDefaultRingMs;
    int variants = kDefaultGunVariants;
    std::int32_t jitter = kDefaultGunJitter; // Q16 of the cycle
    std::int32_t spin_ms = 0;
    // A laser: a falling chirp instead of a firearm's report (`laser`).
    bool laser = false;
    std::int32_t laser_from_mhz = 0;
    std::int32_t laser_to_mhz = 0;
    std::int32_t laser_over_ms = 0;

    friend bool operator==(const GunSoundSpec&, const GunSoundSpec&) = default;
};

// How long a laser's table is: its `laser` line's chirp (x 1.5) and 20 ms for the thrum to die,
// in ms (50-770 ms). With no `laser`, 0.
[[nodiscard]] int gun_laser_table_ms(const GunSoundSpec& spec) noexcept;

struct GunSpecParse {
    GunSoundSpec spec;
    std::vector<RecipeError> errors; // every mistake found, in line order
    [[nodiscard]] bool ok() const noexcept { return errors.empty(); }
};

// Where `like` finds another gun's file: its text, or nothing if there's no such file. The front
// end's reads custom/sound/guns/ then assets/sound/guns/; a test's, a table.
using GunSpecSource = std::function<std::optional<std::string>(std::string_view id)>;

// Reads a spec file's text. Every mistake is listed with its line; a `like` whose file is missing
// or has mistakes is one at its line.
[[nodiscard]] GunSpecParse parse_gun_spec(std::string_view text, const GunSpecSource& source = {});

} // namespace wof
