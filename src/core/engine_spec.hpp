#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/sound_recipe.hpp"

namespace wof {

// An engine family's spec file (#419; design/sound_engine_model.md, The spec files, decided 31):
// assets/sound/engines/<family>.txt, the generic engine the engine model (core/engine_model.hpp)
// sounds a family's planes from. Pure: the front end reads the file (a custom/sound/engines/ one of
// the same name first) and hands its text here. Numbers are read with integer maths only, so every
// compiler reads a file the same way and the model's golden hashes hold.
//
// One setting a line; '#' starts a comment; blank lines and indentation don't matter. Numbers are
// decimals, signed where a range goes below 0 (dB). Every mistake is listed with its line, and a
// file with any plays its family's recipe instead (decided 2).
//
// clang-format off
//   like merlin-2stage         start from another family's file (its name: lower-case letters,
//                              digits and -), then change a line or two: each key given here
//                              replaces what it had (the first `formant` line here replaces its
//                              formants; the ones after it add). The first setting, if any; at
//                              most kMaxLikeDepth files deep
//   name MERLIN 66             the engine's name, as the sound sheet's pictures show it (1-24
//                              letters, digits, spaces, - . / ( )); specs aren't on the sound
//                              board (decided 20)
//   layout vee 12 60           vee or inverted-vee CYLINDERS BANK-ANGLE (2-24, even; 15-180
//                              degrees), radial ROWS CYLINDERS (1-4; 3-24), h CYLINDERS (16 or 24)
//   order 1A 6B 4A 3B ...      the firing order, one event a word, every cylinder once: on a vee
//                              a number and its bank (A or B, L or R: 1A), or 1 to CYLINDERS (the
//                              first half one bank); on a radial 1 to CYLINDERS; an h's events fire
//                              two cylinders at once, one on each crankshaft: T (top) and B, each
//                              1 to half its cylinders: T1/B6
//   angles 0 60 120 ...        optional: each event's crank angle (0 up to 720, rising, to the
//                              0.001 degree: 719.9995 rounds to 720, too far); without it the
//                              events are even (720 / events apart)
//   rpm idle 600               its idle rpm (200-1500)
//   supercharger 2 gears 5.79 7.06 vanes 16 15 level -28
//                              STAGES (1-2), its speeds' GEARS (1 or 2 ratios, 1-15: it whines in
//                              the highest, decided 25), optional `vanes` (one count a stage, 3-40;
//                              without it, no whine: decided 17, 24) and `level` (dB, -60 to 0, at
//                              full load; -30 without it)
//   outlets stubs 6 side spacing 0.15 from 0.6 height 0.3
//                              where a vee's exhaust leaves: `stubs` (one cylinder each, a bank's
//                              cylinders a side: 6 on a V12) or `pairs` (two neighbours each,
//                              1-2, 3-4, 5-6: 3 a side on a V12), its banks the `left` (A or L)
//                              and `right` groups. Its places (metres): `spacing` between outlets
//                              (0.05-1), the first `from` the prop (0-5) and `height` above the
//                              crank (-1 to 1; below on an inverted vee)
//   outlets pairs 6 side spacing 0.17 from 0.6 height 0
//                              where an h's leaves: its stacks, each an event's two cylinders (an
//                              upper and a lower, 6 a side on an h 24), as a vee's. Each crankshaft's
//                              first half is the `left` side, its second the `right` (T1-T6 and
//                              B1-B6, T7-T12 and B7-B12), so an event's two are on one side
//   outlets groups left 12 13 14 1 right 2 3 4 5 under 6 7 8 9 10 11
//                              where a radial's exhaust leaves: its outlets' groups (`left`,
//                              `right`, `under`; one to three, each once) and the cylinders each
//                              group's pipes come from, every cylinder in one. Their places come
//                              with direction (build plan D)
//   pulse rise 0.3 decay 1.2 dip 0.4
//                              each firing's exhaust pulse at full load and rated rpm: its rise and
//                              decay (ms, 0.05-2 and 0.2-8) and its negative dip after (0.05-1 of
//                              the spike: as wide as it needs to bring the flow back to nothing);
//                              the whole of it, rise + decay + (rise + 6 x decay) / dip, at most
//                              42.6 ms (kMaxPulseSamples)
//   closed 0.125               optional: each firing's size at a closed throttle, a share of a
//                              full-load firing's (0.02-1; 0.125: decided 39's quieter idle), its
//                              size rising in a straight line to full at full load
//   stub 0.12 q 2 level -6     optional: the outlets' quarter-wave ring (metres, 0.03-1: hot gas at
//                              600 m/s, so 0.12 m rings at 1,250 Hz), its Q (0.3-20; 2) and level
//                              (dB, -40 to 12; -6), every group's unless a `pipe` says otherwise
//   pipe under 0.7 q 1.5 level -4
//                              optional: one group's own pipe (`left`, `right` or `under`, a group
//                              the outlets have) in place of the stub: its ring as the stub's, and
//                              the time its pulses take to come down it, so a longer pipe's
//                              firings arrive later than the others' (hot gas at 600 m/s). One line
//                              a group
//   formant 220 2 -4           a resonance of the outlets (Hz 20-8000, Q 0.3-20, dB -40 to 12);
//                              up to kMaxFormants of them
//   direct -6                  optional: the pulse heard straight, beside its resonances (dB, -40
//                              to 12; 0)
//   flow 0.4                   the turbulent noise each pulse carries (0-1 of the pulse; 0)
//   jitter 0.25 timing 0.12 wander 0.03 1.0
//                              each firing's size spread (0-1 of it: its standard deviation),
//                              its timing's (0-0.4 of a firing interval), and the rpm's slow
//                              wander (0-0.1 of it, standard deviation) and how often it moves
//                              (0.1-5 Hz). Any of the three parts, `jitter` with the size first
//   trim 0 -1 1 0 ...          each event's fixed size (dB, -12 to 12), one for each word of
//                              `order`, in its order (0 each without it)
//   afterfire 0.3 rate 4 for 1.5   the pops after a throttle chop and in a dive with the throttle
//                              back (decided 5): their size (0-1 of a full-load pulse x 1.5), how
//                              often (1-20 a second; 4) and how long after a chop (0.2-5 s; 1.5)
//   fan 12 1.72 level -24      optional: a cooling fan's hum (the BMW 801's), a tone at its
//                              blade-pass: BLADES (2-40) x RATIO (its turns a crank turn,
//                              0.1-10) x the crank's turns, its level (dB, -60 to 0; -30) at rated
//                              rpm, falling with the rpm squared
//   turbo muffle 600 level -6  optional: the exhaust through a turbo-supercharger's turbine (the
//                              P-47's): the whole exhaust, pulses, rings and noise, through a
//                              12 dB-an-octave low-pass at HZ (100-4000; as pre.6's turbo
//                              recipes' bark) and at its level (dB, -40 to 0; -6). The prop and
//                              the fan aren't muffled; no turbine whine (decided 38)
//   shroud muffle 1200 level -3
//                              optional: how a plane with flame-damping shrouds over its exhausts
//                              (the Mosquito's, decided 44: a plane's, not its family's, so its row
//                              in core/engine_sound.cpp says it) hears this engine: the exhaust
//                              through a 12 dB-an-octave low-pass at HZ (100-4000; 1200) and at
//                              its level (dB, -40 to 0; -3), as a turbo's muffle. Only a shrouded
//                              plane plays it
//   highcut 8000               optional: the whole sound through two 12 dB low-passes there (Hz,
//                              100-20000), as a recipe's `highcut`
// clang-format on
//
// Not built yet, so a mistake for now, naming the build step that brings it: `valves`, `gear`,
// `cockpit`, outlets `ring` and `turbo` (design/sound_engine_model.md, Build plan). Outlets
// `shroud` is a mistake too: the shrouds are the plane's (`shroud` above).

inline constexpr int kMaxCylinders = 24;
inline constexpr int kMaxEngineEvents = 24;
inline constexpr int kMaxFormants = 4;
inline constexpr int kMaxStages = 2;
inline constexpr int kMaxLikeDepth = 4;
inline constexpr std::size_t kMaxEngineName = 24;
// The outlets' groups: a vee's two banks, an h's two sides, a radial's left, right and under
// (core/engine_model rings each group's pipe or stub on its own; the formants are on them all).
inline constexpr int kMaxOutletGroups = 3;
inline constexpr int kGroupLeft = 0;
inline constexpr int kGroupRight = 1;
inline constexpr int kGroupUnder = 2;
// A firing's size at a closed throttle when the spec doesn't say (decided 39: an eighth, Q16).
inline constexpr std::int32_t kDefaultClosed = kUnity / 8;
// A shrouded plane's muffle when the spec has no `shroud` line: its low-pass (milli-Hz) and level
// (hundredths of a dB). Start values, set by ear (decided 44).
inline constexpr std::int32_t kDefaultShroudMhz = 1'200'000;
inline constexpr std::int32_t kDefaultShroudCdb = -300;

// The longest exhaust pulse the engine model plays, its dip and all: 2,048 samples at 48 kHz,
// 42.7 ms (core/engine_model.hpp's pulse table), and where one may end (pulse_end_q8 below), two
// samples short of it for rounding: 42.6 ms.
inline constexpr int kMaxPulseSamples = 2048;
inline constexpr std::int64_t kMaxPulseEndQ8 = std::int64_t{kMaxPulseSamples - 2} << 8;

// Where an exhaust pulse ends, in 256ths of a sample at 48 kHz, from its rise and decay (the same
// units) and its dip (Q16): the spike's rise and its decay to e^-6 (six decays), and the dip, which
// starts one decay after the spike's top and is the spike 1 / dip as long
// (design/sound_engine_model.md, The model's numbers). The model plays at most kMaxPulseSamples of
// it (shortening a pulse stretched at low rpm to fit), and a spec whose pulse at rated rpm and full
// load is longer is refused.
[[nodiscard]] constexpr std::int64_t pulse_end_q8(std::int64_t rise_q8, std::int64_t decay_q8,
                                                  std::int64_t dip_q16) noexcept {
    const std::int64_t spike_end = rise_q8 + 6 * decay_q8;
    const std::int64_t dip = dip_q16 > kUnity / 20 ? dip_q16 : kUnity / 20;
    return rise_q8 + decay_q8 + (spike_end << 16) / dip;
}

// A pulse's rise or decay (microseconds) in 256ths of a sample at 48 kHz, at least one sample.
[[nodiscard]] constexpr std::int64_t pulse_q8_of_us(std::int64_t us) noexcept {
    const std::int64_t q8 = us * 48 * 256 / 1000;
    return q8 > 256 ? q8 : 256;
}

enum class EngineLayout : std::uint8_t { Vee, InvertedVee, Radial, H };
enum class OutletKind : std::uint8_t { Stubs, Pairs, Groups };

// A resonance: its centre (milli-Hz), Q (Q16) and level (hundredths of a dB).
struct Formant {
    std::int32_t mhz = 0;
    std::int32_t q = kUnity;
    std::int32_t level_cdb = 0;

    friend constexpr bool operator==(const Formant&, const Formant&) = default;
};

// Every cylinder in no outlet group yet (-1).
[[nodiscard]] constexpr std::array<std::int8_t, kMaxCylinders> no_groups() noexcept {
    std::array<std::int8_t, kMaxCylinders> g{};
    for (std::int8_t& v : g) {
        v = -1;
    }
    return g;
}

// An outlet group's own pipe: its length (millimetres; 0: the stub's), Q (Q16) and level
// (hundredths of a dB).
struct OutletPipe {
    std::int32_t mm = 0;
    std::int32_t q = 2 * kUnity;
    std::int32_t level_cdb = -600;

    friend constexpr bool operator==(const OutletPipe&, const OutletPipe&) = default;
};

// A spec file read: plain numbers in integer units.
struct EngineSpec {
    std::string name;
    EngineLayout layout = EngineLayout::Vee;
    int cylinders = 0;
    int bank_angle = 0; // degrees (a vee)
    int rows = 0;       // a radial's
    // The firing events in order: each fires one cylinder, or two (an h's pairs; -1 none).
    int events = 0;
    std::array<std::array<std::int8_t, 2>, kMaxEngineEvents> event_cylinders{};
    // Each event's crank angle, thousandths of a degree of the 720-degree cycle.
    std::array<std::int32_t, kMaxEngineEvents> event_angle{};
    bool even = true; // no `angles` line: 720 / events apart
    // Each cylinder's bank (0 or 1: A or L, B or R, a vee's first half; an h's T and B) and its
    // place along it (1 up).
    std::array<std::int8_t, kMaxCylinders> bank{};
    std::array<std::int8_t, kMaxCylinders> place{};
    std::int32_t idle_rpm = 0;
    // The supercharger: stages (0: none), its speeds' gears (Q16), vanes a stage (0: no whine),
    // level (hundredths of a dB).
    int stages = 0;
    int gear_count = 0;
    std::array<std::int32_t, 2> gears{};
    std::array<std::int32_t, kMaxStages> vanes{};
    std::int32_t super_level_cdb = -3000;
    // The outlets: a vee's, how many a side and their places (millimetres); a radial's groups,
    // each cylinder's (kGroupLeft, kGroupRight or kGroupUnder; -1 none). A vee's groups are its
    // banks.
    OutletKind outlets = OutletKind::Stubs;
    int outlet_count = 0;
    std::int32_t outlet_spacing_mm = 0;
    std::int32_t outlet_from_mm = 0;
    std::int32_t outlet_height_mm = 0;
    std::array<std::int8_t, kMaxCylinders> outlet_group = no_groups();
    // The pulse (microseconds; the dip Q16), and its size at a closed throttle (Q16 of a full
    // load's).
    std::int32_t rise_us = 0;
    std::int32_t decay_us = 0;
    std::int32_t dip = 0;
    std::int32_t closed = kDefaultClosed;
    std::int32_t stub_mm = 0; // 0: no stub ring
    std::int32_t stub_q = 2 * kUnity;
    std::int32_t stub_level_cdb = -600;
    // Each group's own pipe (mm 0: the stub's).
    std::array<OutletPipe, kMaxOutletGroups> pipes{};
    int formant_count = 0;
    std::array<Formant, kMaxFormants> formants{};
    std::int32_t direct_cdb = 0;
    std::int32_t flow = 0;       // Q16
    std::int32_t jitter = 0;     // Q16
    std::int32_t timing = 0;     // Q16, of a firing interval
    std::int32_t wander = 0;     // Q16, of the rpm
    std::int32_t wander_mhz = 0; // how often, milli-Hz
    std::array<std::int32_t, kMaxEngineEvents> trim_cdb{};
    std::int32_t afterfire = 0; // Q16
    std::int32_t afterfire_mhz = 4000;
    std::int32_t afterfire_ms = 1500;
    // A cooling fan: its blades (0: none), its turns a crank turn (Q16), its level at rated rpm
    // (hundredths of a dB).
    int fan_blades = 0;
    std::int32_t fan_ratio = 0;
    std::int32_t fan_level_cdb = -3000;
    // A turbo's muffle on the exhaust: its low-pass (milli-Hz; 0: no turbo) and level
    // (hundredths of a dB).
    std::int32_t turbo_mhz = 0;
    std::int32_t turbo_level_cdb = -600;
    // A shrouded plane's muffle on the exhaust (milli-Hz, hundredths of a dB).
    std::int32_t shroud_mhz = kDefaultShroudMhz;
    std::int32_t shroud_level_cdb = kDefaultShroudCdb;
    std::int32_t highcut_mhz = 0; // 0: none

    friend bool operator==(const EngineSpec&, const EngineSpec&) = default;
};

// The outlets' group a cylinder's exhaust leaves by: a vee's bank, an h's side (each crankshaft's
// first half is the left), a radial's `outlets groups` (-1: none given yet).
[[nodiscard]] constexpr int outlet_group_of(const EngineSpec& s, int cylinder) noexcept {
    const auto c = static_cast<std::size_t>(cylinder);
    switch (s.layout) {
    case EngineLayout::Radial:
        return s.outlet_group[c];
    case EngineLayout::H:
        return s.place[c] > s.cylinders / 4 ? kGroupRight : kGroupLeft;
    case EngineLayout::Vee:
    case EngineLayout::InvertedVee:
        break;
    }
    return s.bank[c];
}

struct EngineSpecParse {
    EngineSpec spec;
    std::vector<RecipeError> errors; // every mistake found, in line order
    [[nodiscard]] bool ok() const noexcept { return errors.empty(); }
};

// Where `like` finds another family's file: its text, or nothing if there's no such file. The
// front end's reads custom/sound/engines/ then assets/sound/engines/; a test's, a table.
using EngineSpecSource = std::function<std::optional<std::string>(std::string_view family)>;

// Reads a spec file's text. Every mistake is listed with its line; a `like` whose file is missing
// or has mistakes is one at its line.
[[nodiscard]] EngineSpecParse parse_engine_spec(std::string_view text,
                                                const EngineSpecSource& source = {});

} // namespace wof
