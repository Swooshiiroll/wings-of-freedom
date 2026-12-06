#pragma once

#include "core/body.hpp"
#include "core/damage.hpp"
#include "core/input.hpp"

namespace wof {

// The flight model's numbers (design/flight.md, Flight and Fuel; tuning.txt `flight.*`), all
// (start) values. Speeds in u/s, angles in degrees, times in seconds.
struct FlightParams {
    float gravity = 90.0f;                // u/s²: the pull along a climb or a dive
    float max_level_u_s = 150.0f;         // full throttle levels off here
    float dive_limit_u_s = 240.0f;        // never faster than this
    float full_thrust_below_u_s = 110.0f; // the propeller's thrust is full up to here, then ~1/v
    float glide_ratio = 6.0f;             // the drag's best: forward per unit of height lost
    float best_glide_u_s = 90.0f;         // at this speed
    // A propeller plane's drag is worked out from these (core/plane_rules.hpp), which sets the
    // two above for it: the share of full power that level flight needs at the easiest speed,
    // and how far it glides with the engine stopped (forward per unit of height).
    float level_power = 1.0f / 3.0f;
    float engine_off_glide = 12.0f;
    float pitch_rate_deg_s = 60.0f; // Up/Down; the nose also eases back to level at this rate
    float pitch_limit_deg = 40.0f;
    float assist_zone_deg = 5.0f; // Assisted auto-leveling levels within this of level
    // Engine stopped (design/flight.md, Gliding): this share of the drag.
    float glide_drag = 0.5f;
    float engine_off_slow_glide = 7.0f; // and however slow, never worse than this to 1
    // Hands off and slow (design/flight.md, Stall speed): the nose eases down to hold the stall
    // speed plus its margin, steeper by sink_hold_deg for each whole share short of that, and
    // never past sink_max_deg.
    float sink_hold_deg = 150.0f;
    float sink_max_deg = 25.0f;
    float turn_rate_deg_s = 100.0f; // at the best turn speed; slower above and below it
    float best_turn_u_s = 110.0f;
    float throttle_per_s = 0.5f;         // Shift/Ctrl: share of full throttle per second
    float stall_u_s = 55.0f;             // the stall speed, wings level and flaps up
    float stall_margin_u_s = 8.0f;       // a stall ends this far above it, and hands off holds this
    float stall_warn_u_s = 6.41f;        // the warning starts this far above it
    float flap_stall_share = 1.0f;       // flaps fitted: the stall speed times this
    float stall_nose_deg = -30.0f;       // a stall drops the nose toward this
    float stall_nose_rate_deg_s = 60.0f; // at up to this rate,
    float stall_ease_s = 0.5f;           // easing into it over this long,
    float stall_fall_share = 0.7f;       // and falls at this share of gravity's pull
    float stall_control = 0.3f;          // share of turn and pitch control while stalled
    // The game's: 65,000 ft (owner, 2026-12-05, #259). Each plane's is its own real service
    // ceiling, never above this (design/planes.md, Height).
    float ceiling_u = 1300.0f;
    float climb_fade_from = 0.8f; // from this share of its ceiling up, a climb gains less height
    float height_share = 1.0f / 3.0f;    // share of a climb or dive that becomes height: the
                                         // sky is tall to climb (owner, 2026-11-27)
    float tank_s = 240.0f;               // a full tank lasts this long at full throttle
    float idle_burn = 0.3f;              // fuel burn at idle, as a share of full-throttle burn
    float bank_deg = 30.0f;              // the bank of a full turn: it turns as far as it's banked
    float bank_rate_deg_s = 120.0f;
    // Maneuver (a tight turn, held): the turn rate times this, the deeper bank that shows it, the
    // roll rate times this so it swaps sides sooner, and the share
    // of your speed it bleeds off a second.
    float tight_turn = 1.5f;
    float tight_bank_deg = 60.0f; // the bank of a full tight turn
    float tight_drag = 0.14f;
    float maneuver_roll = 2.0f;
    // Dive brakes (design/flight.md): on a plane that had them, Maneuver held with the nose this
    // far down or more locks the dive angle, and the brakes hold the plane's own dive speed
    // (dive_brake_u_s, from its PlaneType), shedding any speed above it at dive_brake_decel u/s
    // each second. It still banks and turns.
    float dive_brake_pitch_deg = 20.0f;
    float dive_brake_decel = 60.0f;
    float dive_brake_u_s = 0.0f;   // the plane's own (0: none), set by derive_flight
    float start_height_u = 160.0f; // a new run starts in the air at this height and speed,
    float start_speed_u_s = 110.0f;
    float start_throttle = 0.8f; // with this throttle

    friend constexpr bool operator==(const FlightParams&, const FlightParams&) = default;
};

// The speed model, worked out from FlightParams so its targets all hold:
// - drag is k1·v² (parasitic) + k2/v² (induced); with best glide 6:1 at 90 u/s that sets k1, k2;
// - thrust is a propeller's: full up to full_thrust_below_u_s, then power / v, scaled by the
//   throttle; the power is set so full throttle levels off at max_level_u_s.
struct Aero {
    float k1 = 0.0f;
    float k2 = 0.0f;
    float power = 0.0f; // thrust x speed above full_thrust_below_u_s
    float full_below = 0.0f;

    friend constexpr bool operator==(const Aero&, const Aero&) = default;
};
[[nodiscard]] Aero aero_of(const FlightParams& p) noexcept;

// Deceleration from drag at speed v (u/s²). The induced part stops growing below the stall
// speed (a stalled wing isn't lifting) and never beats gravity along a stalled nose, so a plane
// with no power falls and picks up speed.
[[nodiscard]] float drag(const Aero& a, const FlightParams& p, float v) noexcept;

// The stall speed with the wings at this bank at this speed (design/flight.md, Stall speed): a
// turn's load, 1 / cos(bank), raises it by its square root, and fitted flaps lower it.
[[nodiscard]] float stall_speed_at(const FlightParams& p, float bank_deg) noexcept;
// A plane's stall speed now.
[[nodiscard]] float stall_speed(const Body& b, const FlightParams& p) noexcept;
// Close to stalling: flying, not stalled yet, and within the warning's margin of it.
[[nodiscard]] bool stall_warning(const Body& b, const FlightParams& p) noexcept;

// A stopped engine's drag (u/s²): a share of the plane's, and below the best glide speed never
// so much that it glides worse than engine_off_slow_glide to 1.
[[nodiscard]] float glide_drag(const Aero& a, const FlightParams& p, float v) noexcept;

// Where the nose settles, hands off (degrees; nose down is negative): level while the speed has
// margin to spare or the throttle can hold it, and otherwise down just enough to keep the stall
// speed's margin, engine running or stopped, so the plane sinks instead of stalling.
[[nodiscard]] float sink_pitch_deg(const Aero& a, const FlightParams& p, const Body& b) noexcept;

// How much of the turn rate a bank gives, right wing down positive: 0 level, 1 at the full
// turn's bank, and up to the tight turn's factor at its deeper bank (design/flight.md, Turning).
[[nodiscard]] float turn_lean(float bank_deg, const FlightParams& p) noexcept;

// Acceleration from thrust at speed v and a throttle (0..1), u/s².
[[nodiscard]] float thrust(const Aero& a, float v, float throttle) noexcept;

// The turn rate at speed v with full input, degrees per second: best at best_turn_u_s, in
// proportion to v below it and to 1/v above it.
[[nodiscard]] float turn_rate(const FlightParams& p, float v) noexcept;

// The share of a climb that still becomes height at height z (design/planes.md, Height): 1 up to
// climb_fade_from of the plane's ceiling, then falling in a straight line to 0 at the ceiling.
[[nodiscard]] float ceiling_fade(float z, const FlightParams& p) noexcept;

// The nose's pitch that matches a falling plane's path as it's drawn (design/flight.md, Going
// down). Only `height_share` of a dive becomes height, and altitude is drawn squeezed next to the
// model's own height, so the drawn nose is far shallower than the path's real angle.
[[nodiscard]] float seen_pitch_deg(float path_deg, float height_share) noexcept;

// A plane at the start of a run.
[[nodiscard]] Body start_body(const FlightParams& p, float x, float y, float heading_deg) noexcept;

// One tick of flight for one plane: throttle, fuel, stall, pitch, turn, bank, speed and position.
// `h` is how damage changes it (core/damage.hpp): a slower turn, a fuel leak, and while going
// down, a spin that ignores the controls. A damaged engine's lower top speed comes in through `a`
// (step() works one out for it). Doesn't apply the ground or the edges (step() does).
void fly(Body& b, const InputCommand& cmd, const FlightParams& p, const Aero& a, float dt,
         const Handling& h = Handling{}) noexcept;

} // namespace wof
