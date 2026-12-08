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
// the researched fits (core/fit_data.hpp); armour is today's one step until its own ladder; the
// bomb sight, fire suppression, ammunition and rear gunner are the same on every plane.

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
// them fitted: the others, but for the secret plane (design/aircraft_tree.md).
[[nodiscard]] bool factory_flaps(PlaneId plane) noexcept;
[[nodiscard]] bool takes_flaps(PlaneId plane) noexcept;
// The armour and sealed tanks the P-40E, F4F-4 and P-38F left the factory with (owner, C6).
[[nodiscard]] bool factory_armour(PlaneId plane) noexcept;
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
// flaps, ammo, sight, suppression, gunner.
[[nodiscard]] const char* part_key(FitPart part) noexcept;
bool parse_part(std::string_view text, FitPart& out) noexcept;
// An outfit as `engine=2 guns=1` (the parts off their factory fit; empty for none), and back. A
// step past the plane's ladder is kept off: false for a word that isn't a part and step.
[[nodiscard]] std::string outfit_text(const Outfit& l);
bool parse_outfit(std::string_view text, PlaneId plane, Outfit& out) noexcept;
// The outfit with every step kept within the plane's ladders.
[[nodiscard]] Outfit clamp_outfit(PlaneId plane, Outfit l) noexcept;

// What the generic fits and armour are worth (tuning.txt `upgrade.*`), all (start) values.
struct UpgradeParams {
    float armour_pilot = 0.5f; // the share of hits on the pilot that armour lets through
    float sealed_leak = 0.5f;  // the share of a leak a sealed tank lets through (P-36, P-40B)
    float ammo_step = 0.5f;    // more rounds for each of your guns, per ammunition step
    float flap_stall = 0.89f;  // flaps: the stall speed times this

    friend constexpr bool operator==(const UpgradeParams&, const UpgradeParams&) = default;
};

// Whether a plane flies with armour: fitted, or from the factory.
[[nodiscard]] bool armoured(PlaneId plane, const Outfit& l) noexcept;
// What a plane's armour does, bought or from the factory: a wound takes more hitting, and sealed
// tanks (the P-36A's, P-40B's and the factory armour's) halve a leak.
void armour_effect(PlaneId plane, DamageParams& d, const UpgradeParams& up) noexcept;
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
