#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/body.hpp"
#include "core/colour.hpp"
#include "core/damage.hpp"
#include "core/pad_family.hpp"
#include "core/planes.hpp"
#include "core/radar.hpp"
#include "core/units.hpp"

namespace wof {

// The cockpit dashboard (design/dashboard.md): what it shows and how its needles read. It's drawn
// from the owner's art (core/dashboard_art.hpp). v0.1 has the pre-war panels of the US and
// Germany, each reading its own units.

// The panel's size in game pixels, across the bottom of the view.
inline constexpr int kPanelW = 480;
// Rows added under the art for a taller message strip (owner, 2026-12-10).
inline constexpr int kStripExtra = 2;
inline constexpr int kPanelH = 80 + kStripExtra;

// How many of a panel `panel_h` rows tall are still below the bottom of the screen as it slides
// in (the mission intro, core/intro.hpp's panel_slide): `slide` of them, 1 all and 0 none, to the
// nearest whole row, held to 0..panel_h.
[[nodiscard]] int panel_slide_rows(float slide, int panel_h) noexcept;

// Needle angles in degrees, 0 straight up, clockwise.
[[nodiscard]] float airspeed_angle(float mph, UnitSystem units) noexcept; // 600 mph / 1,000 km/h
// The altimeter is a three-pointer (owner, 2026-12-05, #259), in feet, or metres in metric, on a
// 0-9 face.
struct AltimeterAngles {
    float hundreds = 0.0f;      // the long needle: once round per 1,000
    float thousands = 0.0f;     // the short needle: once round per 10,000
    float ten_thousands = 0.0f; // the small third needle: once round per 100,000
};
[[nodiscard]] AltimeterAngles altimeter_angles(float height_u, UnitSystem units) noexcept;
[[nodiscard]] float turn_angle(float turn_deg_s) noexcept; // 120°/s is full needle
// Climbing and diving as the altimeter changes: zero at 9 o'clock, up clockwise. Tight near zero,
// wide at the ends, stopping there (160,000 ft/min or 800 m/s).
[[nodiscard]] float climb_angle(float vz_u_s, UnitSystem units) noexcept;
[[nodiscard]] float pitch_gauge_angle(float pitch_deg) noexcept; // level at 3 o'clock
// The engine recipes' rpm (their sound's pitch, core/sound_space.hpp): 500 at idle, the throttle
// taking it to 3,000, 0 with the engine out. The tachometer no longer reads it (tach_angle).
inline constexpr float kIdleRpm = 500.0f;
[[nodiscard]] float engine_rpm(float throttle, bool running) noexcept;
// The tachometer: an engine's revs as a share of its own rated rpm (core/engine_revs.hpp, #419),
// 0 at the bottom and its rating at the last tick (the dial's 3,000) on every plane, past it
// held there.
[[nodiscard]] float tach_angle(float revs) noexcept;
[[nodiscard]] float gauge_angle(float share) noexcept; // fuel and oil: empty to full
// Below this share of a full tank the FUEL lamp (and the jet's FUEL LOW) is on: where the fuel
// gauge's red mark ends (owner, 2026-12-01).
inline constexpr float kLowFuelShare = 0.2f;

// The damage diagram's colour for a part with `health` left (1 whole, 0 gone): shading from
// green through yellow and orange to red, so every hit shows; grey once gone.
[[nodiscard]] Colour damage_tint(float health) noexcept;

struct AmmoCounter {
    std::string label; // ".30"
    int rounds = 0;
};

// An ammunition counter's drums, a digit each, so it shows up to 99,999 rounds (owner,
// 2026-12-05: five, for the Beaufighter's 12,000 .303s with both ammo boxes; it was four).
inline constexpr int kAmmoDrums = 5;
inline constexpr int kAmmoCounterMax = 99'999;
// The digit on a counter's drum (0 the left, the ten thousands) for so many rounds, which are
// held to 0..kAmmoCounterMax.
[[nodiscard]] int ammo_digit(int rounds, int drum) noexcept;
// All its drums' digits from the left, with the leading zeros: "00507".
[[nodiscard]] std::string ammo_digits(int rounds);

// How loud the message strip is.
enum class Tone : std::uint8_t { Status, Notice, Warning };

// The instruments damage can crack (core/cockpit_damage.hpp). The message strip, the damage
// diagram and the warning lamps aren't among them: in flight they're never touched.
enum class Gauge : std::uint8_t {
    Airspeed,
    Altimeter,
    Compass,
    TurnBank,
    Climb,
    Pitch,
    Target,
    Tach,
    Fuel,
    Oil,
    Clock,
    Ammo,
    Bombs,
    Runway, // the runway timer dial (design/base.md)
    Radar   // the jet's scope (design/jet_panel.md)
};
inline constexpr int kGauges = 15;
inline constexpr int kCrackVariants = 4;

// How a cracked gauge misbehaves this tick.
struct GaugeFault {
    float jitter_deg = 0.0f; // its needle thrown this far off
    bool blank = false;      // its needle or digits gone for a moment
};

// A bullet hole or torn metal on the panel, at its middle (panel pixels).
struct PanelMark {
    std::int16_t x = 0;
    std::int16_t y = 0;
    bool tear = false;
    std::uint8_t variant = 0;
};

// Everything the panel shows.
struct PanelState {
    Nation nation = Nation::US;
    float speed_mph = 0.0f;
    float stall_mph = 0.0f;       // the stall speed now, the dial's red arc up to it; 0: none
    float stall_warn_mph = 10.0f; // and amber this much above it
    float height_u = 0.0f;
    float heading_deg = 0.0f;
    float turn_deg_s = 0.0f;
    float vz_u_s = 0.0f;
    float pitch_deg = 0.0f;
    float assist_deg = 5.0f;
    bool assisted = false;
    float throttle = 0.0f;
    std::array<float, 2> revs{}; // each engine's, of its rated rpm (core/engine_revs.hpp): the tach
    int engines = 1;
    std::array<float, 2> engine_share{1.0f, 1.0f}; // HP left, 0..1
    std::array<bool, 2> engine_running{true, true};
    float fuel = 1.0f;
    int clock_h = 0;
    int clock_m = 0;
    float run_s = 0.0f;
    std::array<AmmoCounter, 3> ammo{};
    int ammo_count = 0;
    int bombs = 0;
    int bombs_full = 0;
    float bomb_lb = 0.0f;     // each bomb's weight: the weapons box names the row from it
    bool engine_fire = false; // the ENG light flashes
    bool stall = false;
    bool stall_warning = false; // close to it: the STALL lamp flashes
    bool low_fuel = false;
    float leak_blink_hz = 0.0f; // a fuel leak: the FUEL lamp blinks this often (0: none)
    bool edge = false;
    bool going_down = false;
    bool own_blast = false;
    std::string message;
    Tone tone = Tone::Status;
    std::string accent; // the part of the message in the notices' colour: points just won (#469)
    float hold = -1.0f; // a button held: how full its bar is, 0..1 (-1: none)
    PadFamily pad_family = PadFamily::Xbox; // whose buttons the strip draws
    // What's left of each part (by Part), 1 whole to 0 gone.
    std::array<float, kParts> health{1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
    ModelId model = ModelId::P26;
    std::uint32_t tick = 0; // for the lamps' flash and the oil needle's flutter
    // The targeting gauge (core/targeting.hpp).
    bool targeting = false; // fitted: Options
    bool locked = false;
    float aim_turn_deg = 0.0f;  // right positive
    float aim_pitch_deg = 0.0f; // up positive
    float target_ft = 0.0f;     // the range, across the ground
    bool lead = false;
    bool on_target = false;
    bool auto_holding = false; // auto-targeting is steering: AUTO in LEAD's place
    // Cockpit damage (core/cockpit_damage.hpp).
    std::array<std::uint8_t, kGauges> crack{}; // each gauge's glass: 0 whole, else which crack
    std::array<GaugeFault, kGauges> fault{};
    std::vector<PanelMark> panel_marks;
    int diagram_cracks = 0; // on the damage diagram's glass, 0 to 2
    // Needle wag (core/needle_wag.hpp): how far each gauge's needle (the compass: its card) is off
    // its reading, in degrees, and its quiver, in pixels at the tip; and the slip ball's, in shares
    // of its run and in pixels. All zero for steady needles.
    std::array<float, kGauges> wag_deg{};
    std::array<float, kGauges> quiver_px{};
    float ball_wag = 0.0f;
    float ball_quiver_px = 0.0f;
    // The runway (design/base.md): the timer dial's needle and the lamp.
    float runway_closed_s = 0.0f; // 0: open
    float runway_full_s = 120.0f; // the needle's whole turn
    bool runway_once = false;     // shut until the wave's clear (Runway Usage Once, #361)
    bool sos_used = false;        // closed with no SOS left: red
    bool wrecked = false;         // shot down: everything smashed
    std::uint32_t shake = 0;      // the wreck's twitching, which runs on when the world stops
    // The jet's panel (design/jet_panel.md).
    PanelKind panel = PanelKind::PreWar;
    float bank_deg = 0.0f;
    std::array<bool, 2> engine_burning{};
    RadarPicture radar;
    // The power-on of the mission intro (core/intro.hpp, design/dashboard.md): how bright the
    // damage diagram's box is, everything in it alike, 1 lit (the intro's dark_share while it's
    // dark; the rest of the panel is always lit); and how far the swinging needles, and the jet's
    // speed, height, engine and fuel readings, have come from their rest at zero to their readings:
    // 0 at rest, past 1 as they spring beyond the reading, 1 on it. The altimeter reads the height
    // times this instead, so it rounds to it, its needles going round through whole turns. Both 1:
    // the panel as it always is.
    float diagram_glow = 1.0f;
    float swing = 1.0f;
};

// A reading `swing` of the way from its rest to where it is (PanelState::swing): the rest at 0,
// the reading at 1, past it above 1. Exactly the reading at 1.
[[nodiscard]] float swung(float rest, float reading, float swing) noexcept;

// Where the slip ball rests in its tube, -1..1: centred, thrown to one side going down, sloshing
// in a stall.
[[nodiscard]] float ball_place(const PanelState& s) noexcept;

// How often the FUEL lamp blinks for a fuel leak (core/damage.hpp's leak_share, 0 none to 1 the
// worst): `slow_hz` at the least leak, `fast_hz` at the worst; 0 with no leak.
[[nodiscard]] float leak_blink_hz(float leak, float slow_hz, float fast_hz) noexcept;
// Whether the FUEL lamp is lit this tick: blinking half on, half off at `blink_hz` for a leak, else
// steady while the fuel is low.
[[nodiscard]] bool fuel_lamp_lit(float blink_hz, bool low_fuel, std::uint32_t tick) noexcept;

// Speed in knots, the jet's tape.
[[nodiscard]] float knots_of(float mph) noexcept;
// Speed against sound's at a height: sound does 761 mph at sea level, falling to 660 mph at
// 36,089 ft and above.
[[nodiscard]] float mach_of(float mph, float height_ft) noexcept;

// What the jet's warnings screen lists, worst first: Warning (red) or Notice (amber).
struct Caution {
    std::string text;
    Tone tone = Tone::Warning;

    friend bool operator==(const Caution&, const Caution&) = default;
};
[[nodiscard]] std::vector<Caution> cautions_of(const PanelState& s);

// The targeting needles' place across the dial, -1..1, for a turn or pitch needed (full at
// `full_deg`), spread out near the middle where it matters.
[[nodiscard]] float aim_needle(float deg, float full_deg) noexcept;

// What the message strip says, loudest first: the edge countdown, an own blast, going down, a
// fire, the runway, a stopped engine, the area edge, a notice (a wave, an enemy down) while it
// lasts, else the status line.
struct MessageInput {
    float edge_countdown_s = -1.0f;
    float own_blast_s = 0.0f;
    float own_blast_damage = 0.0f;
    bool going_down = false;
    std::string downed_by;  // what brought you down (core/damage.hpp)
    std::string engine_out; // why your engine stopped, while you glide (core/damage.hpp)
    bool fire = false;      // your engine is burning
    int bottles = 0;        // extinguisher uses left
    std::string extinguish_key;
    bool edge_warning = false;
    std::string notice;
    float notice_s = 0.0f;
    std::string hold_name; // a button being held (core/controls.hpp): over everything
    float hold_share = 0.0f;
    Tone hold_tone = Tone::Warning; // red for the emergencies; a target's isn't one (#472)
    std::string offer;              // the next wave, yours to call
    bool turning_back = false;      // over a closed runway
    float runway_warn_s = -1.0f;    // near the edge with it closed: for this much longer
    // #361's Runway Usage Once: shut until the wave is cleared, so no time to show (owner).
    bool runway_once = false;
    std::string sos_key; // when the SOS can be called: its key
    std::string status;
    std::string status_accent; // the part of the status that stands out: points just won (#469)
};
struct Message {
    std::string text;
    Tone tone = Tone::Status;
    float hold = -1.0f;   // a bar after the text, 0..1 (-1: none)
    std::string accent{}; // the part of the text in the notices' colour (none: empty)
};
[[nodiscard]] Message panel_message(const MessageInput& in);

} // namespace wof
