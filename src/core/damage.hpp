#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "core/body.hpp"
#include "core/rng.hpp"

namespace wof {

// The damage model (design/flight.md, Damage): parts with HP, where hits land, the gradual
// effects on flying, the stepped stages the HUD shows, and what breaks.

// Where a hit came from, relative to the plane's nose. Blasts (bombs, flak) are Burst.
enum class HitFrom : std::uint8_t { Ahead, Behind, Left, Right, Burst };

// Where on the plane a round struck, seen from above (core/hitbox.hpp):
// - Body: running along the body from ahead or astern, so the part is by the odds;
// - Wing: out on a wing, which it may miss for the engine or fuselage;
// - Engine: over an engine out on a wing (a twin's);
// - Nose, Cockpit, Middle, Rear: from the side, where it crossed the body.
enum class Zone : std::uint8_t { Body, Wing, Engine, Nose, Cockpit, Middle, Rear };

struct HitSpot {
    Zone zone = Zone::Body;
    bool right = false; // Wing and Engine: which side
};

// The stage a part is in, as the HUD shows it.
enum class Stage : std::uint8_t { Ok, Warning, Danger, Critical, Destroyed };

[[nodiscard]] const char* stage_name(Stage s) noexcept; // OK, WARN, DNGR, CRIT, GONE

// The damage numbers (tuning.txt, `damage.*` and `hit.*`), all (start) values.
// How each kind of fall moves (design/flight.md, Going down; tuning.txt `damage.fall_*`).
struct FallParams {
    // The share of gravity's bend on the path that the lift left still holds off, by cause.
    float engine_lift = 0.75f;
    float pilot_lift = 0.55f;
    float wing_lift = 0.0f;
    float tail_lift = 0.0f;
    float steepest_deg = -85.0f;    // no path falls steeper than this
    float spin_up_s = 2.0f;         // every rotation winds up from nothing over this long
    float nose_rate_deg_s = 60.0f;  // how fast the drawn nose swings onto the path as seen
    float pilot_roll_deg_s = 30.0f; // a killed pilot: slowly rolling
    float wing_roll_deg_s = 120.0f; // a lost wing: rolls toward it, its path drifting that way
    float wing_turn_deg_s = 14.0f;
    float tail_flip_deg_s = 90.0f; // a lost tail: flips end over end, swings round and rolls
    float tail_roll_deg_s = 75.0f;
    float tail_yaw_deg_s = 60.0f;

    friend constexpr bool operator==(const FallParams&, const FallParams&) = default;
};

// Engine fire (design/damage.md; tuning.txt `damage.fire_*`).
struct FireParams {
    float ignite_share = 1.0f / 3.0f; // catches once a hit leaves this share of the engine
    float smoke_share = 2.0f / 3.0f;  // smoke from this share down
    float burn_s = 20.0f;             // to burn out what's left at ignite_share
    float first_chance = 0.5f;        // of catching, the first time a hit gets it that low
    float spread_after_s = 10.0f;     // then it damages the fuselage, wings and pilot
    float spread_fuselage = 1.5f;     // per second
    float spread_wing = 0.5f;         // each wing
    float spread_pilot = 0.25f;
    float relight_chance = 0.3f; // per hit, once put out
    float blow_share = 0.75f;    // dive at this share of the dive limit
    float blow_s = 3.0f;         // for this long to blow it out
    float limp_power = 0.35f;    // of a healthy engine's power in limp mode

    friend constexpr bool operator==(const FireParams&, const FireParams&) = default;
};

struct DamageParams {
    int engines = 1;              // 2 for twin-engined planes (design/planes.md)
    bool engines_inboard = false; // a twin's engines are in its body, not out on the wings
    float engine_hp = 40.0f;      // each
    float wing_hp = 40.0f;        // each
    float fuselage_hp = 60.0f;
    float tail_hp = 30.0f; // hit directly, and takes the hits once the fuselage is gone
    int pilot_wounds = 3;  // the last one kills
    float wound_damage = 5.0f;
    float engine_min_share = 0.6f; // top speed (and acceleration) at 1 HP
    float wing_min_share = 0.6f;   // turn rate at 1 HP, from the weaker wing
    float leak_tank_s = 60.0f;     // at 1 HP the fuselage leaks a full tank in this long
    float collision_radius_u = 7.0f;
    float collision_height_u = 6.0f;
    FallParams fall;
    FireParams fire;
    int bottles = 1;               // extinguisher uses (an upgrade adds one)
    bool clean_extinguish = false; // fitted fire suppression: no limp mode
    int gunners = 0;               // a bomber's: up to 3 (set from its guns)
    int gunner_at = 0;             // bit g: it has gunner g (nose, dorsal, ventral; from its guns)
    int nose_gunner_pct = 10;      // of hits from ahead, out of the engines' share
    int rear_gunner_pct = 8; // of hits from behind, each (dorsal, ventral), out of the fuselage's
    // Where hits land, in percent (tuning.txt `hit.*`).
    // Rounds along the body from ahead and astern: engine, pilot, fuselage, tail.
    std::array<int, 4> ahead{{60, 20, 20, 0}};
    std::array<int, 4> astern{{20, 10, 45, 25}};
    std::array<int, 3> wing{{80, 0, 20}};       // rounds out on a wing: wing, fuselage, engine
    int side_cockpit_pilot_pct = 60;            // from the side through the cockpit: the pilot
    std::array<int, 4> burst{{15, 10, 45, 30}}; // flak and bombs: engine, pilot, wings, fuselage
    float enemy_engine_share = 0.625f;          // of an engine's health, for enemy planes
    // The zones a plane's armour covers (#315, design/armour.md; zone_bit in core/fit_data.hpp:
    // pilot and gunners, engines, wings, tail, fuselage), set from its fits, and the share of a
    // round or burst an armoured zone lets through.
    std::uint8_t armour = 0;
    float armour_share = 0.5f; // set from upgrade.armour_share with the zones (armour_effect)

    friend constexpr bool operator==(const DamageParams&, const DamageParams&) = default;
};

// The bits of DamageParams::armour (the order of the zones in core/fit_data.hpp).
inline constexpr std::uint8_t kArmourPilot = 1U << 0;
inline constexpr std::uint8_t kArmourEngine = 1U << 1;
inline constexpr std::uint8_t kArmourWings = 1U << 2;
inline constexpr std::uint8_t kArmourTail = 1U << 3;
inline constexpr std::uint8_t kArmourFuselage = 1U << 4;

// A part's stage from its HP: OK above 75%, WARNING 50-75%, DANGER 25-50%, CRITICAL below, and
// destroyed at 0.
[[nodiscard]] Stage stage_of(float hp, float max_hp) noexcept;

// The pilot's: OK unhurt, WARNING after one wound, CRITICAL after more, destroyed (killed) at the
// last.
[[nodiscard]] Stage pilot_stage(int wounds, int max_wounds) noexcept;

// A bomber's gunner (0 nose, 1 dorsal, 2 ventral): wounds from the damage taken, and out of action
// at the pilot's count.
[[nodiscard]] int gunner_wounds(const Body& b, int gunner, const DamageParams& d) noexcept;
[[nodiscard]] bool gunner_out(const Body& b, int gunner, const DamageParams& d) noexcept;

// A part's HP and its stage, for the readout and the HUD.
[[nodiscard]] float part_hp(const Body& b, Part p) noexcept;
[[nodiscard]] Stage part_stage(const Body& b, Part p, const DamageParams& d) noexcept;
// What's left of a part, 1 whole to 0 gone (the pilot's, until the wound that kills).
[[nodiscard]] float part_health(const Body& b, Part p, const DamageParams& d) noexcept;

// Engine + both wings + fuselage + tail (the pilot isn't HP): what collisions compare.
[[nodiscard]] float total_hp(const Body& b) noexcept;

// What shows of the damage (design/damage.md), each 0 for nothing, up to 1:
// an engine's smoke, from a third of its health gone
[[nodiscard]] float smoke_strength(const Body& b, Part engine, const DamageParams& d) noexcept;
// the fuel leaking from a damaged fuselage, while there's fuel and fuselage left.
[[nodiscard]] float leak_strength(const Body& b, const DamageParams& d) noexcept;
// How fast the fuel is really leaking (what leak_per_s of handling_of takes), as a share of the
// worst a plane with `worst_tank_s` (the unsealed leak_tank_s) can have, the fuselage all but gone:
// 0 with no leak or an empty tank, 1 at the worst. A sealed tank leaks less, so it shows less.
[[nodiscard]] float leak_share(const Body& b, const DamageParams& d, float worst_tank_s) noexcept;

// The parts no longer on the plane (wings and the tail), as part_bit()s, for drawing.
[[nodiscard]] std::uint32_t missing_parts(const Body& b) noexcept;

// The share of its hit points a plane has lost, the pilot's wounds counted in: 0 whole, 1 gone.
// `d` is the plane's own damage numbers.
[[nodiscard]] float damage_share(const Body& b, const DamageParams& d) noexcept;
// The share the landing bonus judges: damage_share() less what your own bombs did.
[[nodiscard]] float bonus_share(const Body& b, const DamageParams& d) noexcept;
// apply_hit() for a hit from your own bomb's blast (a burst, so armour counts): the same damage,
// remembered as your own.
void apply_own_hit(Body& b, Part p, float damage, const DamageParams& d) noexcept;

// A new (or mended) plane: every part at full HP, the pilot unhurt, not going down; and the
// engine running again if there's fuel.
void repair(Body& b, const DamageParams& d) noexcept;

// Where a hit came from: (toward_x, toward_y) points from the plane toward the source.
[[nodiscard]] HitFrom hit_from(const Body& b, float toward_x, float toward_y) noexcept;

// The part a round lands on, by where it struck (design/flight.md, Damage). `from` matters only
// along the body, where the odds from ahead and astern differ. Hits on a destroyed fuselage go to
// the tail.
[[nodiscard]] Part strike_part(const Body& b, HitSpot s, HitFrom from, const DamageParams& d,
                               Rng& rng) noexcept;

// The part a piece of a blast (flak, bombs) lands on, drawn from the burst odds.
[[nodiscard]] Part burst_part(const Body& b, const DamageParams& d, Rng& rng) noexcept;

// The share of a round or burst a part takes through its zone's armour (#315): armour_share where
// the plane's armour covers it (the pilot's zone covers the gunners too), else 1.
[[nodiscard]] float armour_share(Part p, const DamageParams& d) noexcept;

// Applies damage to a part and what follows from it:
// - the engine at 0 stops (the plane glides);
// - the fuselage at 0 loses all the fuel (any extra goes to the tail);
// - a wing or the tail at 0 sends the plane down (ShotDown), spinning toward a lost wing;
// - every wound_damage on the pilot is a wound, and the last one sends it down (PilotKilled).
// `armoured`: a round or a burst, which the part's armour takes its share of (armour_share; a
// fuselage's overflow reaches the tail through the tail's own). Collisions and fire aren't.
void apply_hit(Body& b, Part p, float damage, const DamageParams& d,
               bool armoured = false) noexcept;

// How damage changes flying, gradually as HP falls.
struct Handling {
    float top_speed_share = 1.0f; // the engine: top speed and acceleration
    float turn_share = 1.0f;      // the weaker wing
    float leak_per_s = 0.0f;      // the fuselage: share of a full tank lost per second
    FallParams fall;              // going down: how each kind of fall moves
};
// Every engine the plane has is destroyed.
[[nodiscard]] bool engines_lost(const Damage& m) noexcept;
// Starts an enemy whose engines are all destroyed falling (a player's plane glides home).
void start_engine_fall(Body& b) noexcept;

// What brought a plane down, for the message strip: "ENGINE DESTROYED", "LEFT WING CUT OFF"...
// For one that never started falling, how it ended (a collision, or flown into the ground).
[[nodiscard]] const char* downed_by(const Body& b) noexcept;

// Records why an engine that isn't running stopped: the first cause, forgotten once it runs again.
// A plane going down is told by downed_by() instead.
void note_engine_stop(Body& b) noexcept;
// "FUEL TANK RUPTURED", "OUT OF FUEL", "ENGINE DESTROYED"... or "" if nothing has stopped it.
[[nodiscard]] const char* stop_reason(const Body& b) noexcept;
// How your plane was lost: downed_by(), and on a crash why the engine had stopped.
[[nodiscard]] std::string loss_report(const Body& b);

[[nodiscard]] Handling handling_of(const Body& b, const DamageParams& d) noexcept;

} // namespace wof
