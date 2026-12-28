#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/damage.hpp"
#include "core/fit_data.hpp"
#include "core/flight.hpp"
#include "core/plane_rules.hpp"
#include "core/planes.hpp"

namespace wof {

// A plane's parts and their ladders of fits (design/hangar_parts.md, #262, #267). Each part is a
// ladder, step 0 what the plane left the factory with. Engine, guns, fuel, bombs and flaps are
// the researched fits (core/fit_data.hpp); armour is five zones and TANKS, each a ladder of its
// own (#315, design/armour.md); the bomb sight, fire suppression, ammunition and rear gunner are
// the same on every plane.

// What a plane flies with: the fitted step of each part (0, the factory fit, by default).
struct Outfit {
    std::array<std::uint8_t, kFitParts> step{};

    [[nodiscard]] constexpr int at(FitPart p) const noexcept {
        return step[static_cast<std::size_t>(part_index(p))];
    }
    constexpr void set(FitPart p, int s) noexcept {
        step[static_cast<std::size_t>(part_index(p))] = static_cast<std::uint8_t>(s);
    }

    friend constexpr bool operator==(const Outfit&, const Outfit&) = default;
};
// An outfit with one part on `step`, the rest as `o` has them.
[[nodiscard]] constexpr Outfit outfit_with(FitPart p, int step, Outfit o = {}) noexcept {
    o.set(p, step);
    return o;
}

// Which fighters left the factory with flaps (their stall speeds count them), and which can have
// them fitted: the others, but for the secret planes (design/aircraft_tree.md).
[[nodiscard]] bool factory_flaps(PlaneId plane) noexcept;
[[nodiscard]] bool takes_flaps(PlaneId plane) noexcept;
// Whether a plane left the factory with armour: the P-40E, F4F-4 and P-38F (owner, C6).
[[nodiscard]] bool factory_armour(PlaneId plane) noexcept;
// Whether a step is armour the plane left the factory with (free, and can be taken off).
[[nodiscard]] bool factory_fit(PlaneId plane, FitPart part, int step) noexcept;
// Whether a fighter carried a rear gunner (a gun not fixed to fire ahead), so has the REAR
// GUNNER part (owner, #246: only on such planes; silent until fitted).
[[nodiscard]] bool takes_rear_gunner(PlaneId plane) noexcept;

// How many steps a plane's part has, the factory fit's included (1: the factory fit alone).
[[nodiscard]] int ladder_steps(PlaneId plane, FitPart part) noexcept;
// A step's name, as researched: step 0 the factory part's ("V-1710-39"), or NONE.
[[nodiscard]] std::string fit_name(PlaneId plane, FitPart part, int step);
// Whether a step is a real fit of the type (else a field mod).
[[nodiscard]] bool fit_real(PlaneId plane, FitPart part, int step) noexcept;
// The steps that need the one below them owned first (owner, 2026-12-07): double ammunition the
// +50% boxes, the second bottle the extinguisher.
[[nodiscard]] bool fit_stacks(FitPart part) noexcept;
// The short name of a part in files and on the command line: engine, guns, fuel, armour, bombs,
// flaps, ammo, sight, suppression, gunner, armour_pilot, armour_engine, armour_wings, armour_tail,
// armour_fuselage, tanks.
[[nodiscard]] const char* part_key(FitPart part) noexcept;
bool parse_part(std::string_view text, FitPart& out) noexcept;
// An outfit as `engine=2 guns=1` (the parts off their factory fit; empty for none), and back. A
// step past the plane's ladder is kept off: false for a word that isn't a part and step. An armour
// zone's kit fills every zone it covers; an old `armour=1` (before #315) becomes its kit.
[[nodiscard]] std::string outfit_text(const Outfit& l);
bool parse_outfit(std::string_view text, PlaneId plane, Outfit& out) noexcept;
// The outfit with every step kept within the plane's ladders, and a kit that isn't in all its
// zones taken off.
[[nodiscard]] Outfit clamp_outfit(PlaneId plane, Outfit l) noexcept;

// Fits an armour zone's step (#315): a kit fills every zone it covers, and a kit covering more
// than one zone that held any of them comes off whole, its zones to NONE (owner, 2026-12-10).
void fit_armour(PlaneId plane, Outfit& l, FitPart zone, int step) noexcept;
// The zones an outfit armours (zone_bit; TANKS's bit: sealed), the factory's included.
[[nodiscard]] std::uint8_t armour_zones(PlaneId plane, const Outfit& l) noexcept;
// How much heavier the outfit's armour makes the plane than its factory armour (lb; less than 0
// with factory armour taken off). Each kit counts once.
[[nodiscard]] float armour_weight_lb(PlaneId plane, const Outfit& l) noexcept;
// An old save's armour step (before #315, design/armour_old_saves.md): its nearest kit, and sealed
// tanks if it sealed them, fitted into `l`. False for a plane with nothing to convert.
bool old_armour(PlaneId plane, Outfit& l) noexcept;

// What the generic fits and armour are worth (tuning.txt `upgrade.*`), all (start) values.
struct UpgradeParams {
    float armour_share = 0.5f; // the share of a round or burst an armoured zone lets through
    float sealed_leak = 0.5f;  // the share of a leak sealed tanks let through
    float ammo_step = 0.5f;    // more rounds for each of your guns, per ammunition step
    float flap_stall = 0.89f;  // flaps: the stall speed times this
    // Each 1% of the plane's weight that armour adds (owner, 2026-12-10, design/armour.md): these
    // many percent off the climb and top speed, and on the stall speed.
    float weight_climb = 1.0f;
    float weight_speed = 0.3f;
    float weight_stall = 0.5f;

    friend constexpr bool operator==(const UpgradeParams&, const UpgradeParams&) = default;
};

// What a plane's armour does with an outfit, bought or from the factory (#315): the zones it
// halves rounds and bursts on, and sealed tanks halving a leak.
void armour_effect(PlaneId plane, const Outfit& l, DamageParams& d,
                   const UpgradeParams& up) noexcept;
// The stock roster as everyone flies it, enemies and escorts too: with the armour each plane came
// with (owner, 2026-12-05: as factory flaps are).
[[nodiscard]] std::vector<PlaneRules> with_factory_fits(std::vector<PlaneRules> roster,
                                                        const UpgradeParams& up);

// A plane's stats with an outfit: each researched fit sets its real figures (#267).
[[nodiscard]] PlaneType fitted_type(PlaneId plane, const Outfit& l) noexcept;
// A plane's rules with an outfit fitted.
[[nodiscard]] PlaneRules fit_plane(PlaneId plane, const Outfit& l, const FlightParams& base,
                                   const DamageParams& damage, const PlaneScale& scale,
                                   const UpgradeParams& up);
// Each engine's power with the outfit, for the POWER line.
[[nodiscard]] float fitted_hp(PlaneId plane, const Outfit& l) noexcept;

// The upgrades before the researched fits (#267): only an old progress.txt names them, so they
// can be refunded, and an old settings.txt, which drops them.
enum class Upgrade : std::uint8_t {
    Guns,
    Engine,
    Fuel,
    Armour,
    Bombs,
    Sight,
    Suppression,
    Bottle,
    Ammo,
    Ammo2,
    Flaps,
    RearGunner,
};
inline constexpr int kUpgrades = 12;
// guns, engine, fuel, armour, bombs, sight, suppression, bottle, ammo, ammo2, flaps, gunner.
[[nodiscard]] const char* upgrade_key(Upgrade u) noexcept;
bool parse_upgrade(std::string_view text, Upgrade& out) noexcept;

} // namespace wof
