#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/damage.hpp"
#include "core/flight.hpp"
#include "core/plane_rules.hpp"
#include "core/planes.hpp"

namespace wof {

// The upgrades of the aircraft tree (design/aircraft_tree.md): ten per plane, each bought once
// and then always fitted.

enum class Upgrade : std::uint8_t {
    Guns,
    Engine,
    Fuel,
    Armour,
    Bombs,
    Sight,
    Suppression,
    Bottle,
    Ammo,       // larger ammunition boxes: more rounds for every gun, the rear gunner's too
    Ammo2,      // and more again, with them
    Flaps,      // wing flaps: a lower stall speed once slow
    RearGunner, // a fighter's rear gunner, on planes that carried one (#246)
};
inline constexpr int kUpgrades = 12;

// A set of upgrades: upgrade_bit()s.
using UpgradeSet = std::uint16_t;
inline constexpr UpgradeSet kAllUpgrades = 0xfff;

[[nodiscard]] constexpr UpgradeSet upgrade_bit(Upgrade u) noexcept {
    return static_cast<UpgradeSet>(1u << static_cast<unsigned>(u));
}
[[nodiscard]] constexpr bool has_upgrade(UpgradeSet set, Upgrade u) noexcept {
    return (set & upgrade_bit(u)) != 0;
}

// Which fighters left the factory with flaps (their stall speeds count them), and which can have
// them fitted: the others, but for the secret plane (design/aircraft_tree.md).
[[nodiscard]] bool factory_flaps(PlaneId plane) noexcept;
[[nodiscard]] bool takes_flaps(PlaneId plane) noexcept;
// What a plane left the factory with: shown as FACTORY, already in effect, nothing to buy. Flaps,
// the armour and sealed tanks of the P-40E, F4F-4 and P-38F (owner, C6) and the P-40E's six .50s
// (its guns row, E3).
[[nodiscard]] bool factory_armour(PlaneId plane) noexcept;
[[nodiscard]] bool factory_fit(PlaneId plane, Upgrade u) noexcept;
// Whether a fighter carried a rear gunner (a gun not fixed to fire ahead), so takes the REAR GUNNER
// upgrade (owner, #246: its own row, shown only on such planes; silent until bought).
[[nodiscard]] bool takes_rear_gunner(PlaneId plane) noexcept;

// Some go on top of another (the second bottle on fire suppression, the extra ammunition boxes
// on the larger ones): sets `first` to it and returns true.
[[nodiscard]] bool upgrade_needs(Upgrade u, Upgrade& first) noexcept;

// The rows of the upgrade lists (the hangar, the shop at base and training's): one each, with a
// tiered upgrade's tiers stacked on one row (design/aircraft_tree.md).
struct UpgradeRow {
    std::array<Upgrade, 2> tiers{};
    int count = 1;
    const char* name = nullptr; // a tiered row's own; else the upgrade's name for the plane
};
inline constexpr int kUpgradeRows = 10; // the most a plane shows: REAR GUNNER is the last
[[nodiscard]] UpgradeRow upgrade_row(int row) noexcept;
// The rows a plane shows: all of them on a plane with a rear gunner, else all but REAR GUNNER.
[[nodiscard]] constexpr int upgrade_rows(bool rear_gunner) noexcept {
    return rear_gunner ? kUpgradeRows : kUpgradeRows - 1;
}
[[nodiscard]] int upgrade_rows(PlaneId plane) noexcept;
[[nodiscard]] const char* upgrade_row_name(PlaneId plane, int row) noexcept;
// How many of a row's tiers are fitted, in order.
[[nodiscard]] int tiers_fitted(UpgradeSet set, int row) noexcept;
// The tier to buy or fit next; the last once all are.
[[nodiscard]] Upgrade next_tier(UpgradeSet set, int row) noexcept;
// A mark per tier, "[x][ ]"; nothing for a row with one.
[[nodiscard]] std::string tier_marks(UpgradeSet set, int row);
// Training, free: one tier up (dir 1) or down (-1), going round through none.
[[nodiscard]] UpgradeSet cycle_row(UpgradeSet set, int row, int dir) noexcept;
// What a tier of a tiered row gives, for the line under the hangar; empty for the others.
[[nodiscard]] std::string tier_text(Upgrade u, float ammo_step);

// The short name used in files and on the command line: guns, engine, fuel, armour, bombs, sight,
// suppression, bottle, ammo, ammo2, flaps, gunner.
[[nodiscard]] const char* upgrade_key(Upgrade u) noexcept;
bool parse_upgrade(std::string_view text, Upgrade& out) noexcept;

// How a plane's upgrade is shown in the hangar, and whether it's a real fit of the type or a close
// variant, or a field mod.
struct UpgradeInfo {
    const char* label = "";
    bool real = false;
};
[[nodiscard]] UpgradeInfo upgrade_info(PlaneId plane, Upgrade u) noexcept;

// What the upgrades are worth (tuning.txt `upgrade.*`), all (start) values.
struct UpgradeParams {
    float engine_speed = 1.10f;   // top speed with the engine, times this
    float engine_climb = 1.13f;   // and climb
    float fuel_endurance = 1.45f; // endurance with the extra tank
    float armour_pilot = 0.5f;    // the share of hits on the pilot that armour lets through
    float sealed_leak = 0.5f;     // the share of a leak a sealed tank lets through (P-36, P-40B)
    float ammo_step = 0.5f;       // more rounds for each of your guns, per ammunition upgrade
    float flap_stall = 0.89f;     // flaps: the stall speed times this

    friend constexpr bool operator==(const UpgradeParams&, const UpgradeParams&) = default;
};

// What a plane's armour does, bought or from the factory: a wound takes more hitting, and sealed
// tanks (the P-36A's, P-40B's and the factory armour's) halve a leak.
void armour_effect(PlaneId plane, DamageParams& d, const UpgradeParams& up) noexcept;
// The stock roster as everyone flies it, enemies and escorts too: with the armour each plane came
// with (owner, 2026-12-05: as factory flaps are).
[[nodiscard]] std::vector<PlaneRules> with_factory_fits(std::vector<PlaneRules> roster,
                                                        const UpgradeParams& up);

// A plane's rules with a set of upgrades fitted.
[[nodiscard]] PlaneRules fit_plane(PlaneId plane, UpgradeSet set, const FlightParams& base,
                                   const DamageParams& damage, const PlaneScale& scale,
                                   const UpgradeParams& up);

} // namespace wof
