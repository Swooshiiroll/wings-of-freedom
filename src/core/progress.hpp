#pragma once

#include <array>
#include <string>
#include <string_view>

#include "core/planes.hpp"
#include "core/upgrades.hpp"

namespace wof {

// What the player has earned (design/aircraft_tree.md): points, planes and upgrades, per nation.
// The front end keeps it in progress.txt next to the game.

// Prices (tuning.txt `price.*`), all (start) values.
struct Prices {
    int step2 = 3000;         // the second fighter of a line
    int step3 = 8000;         // the third
    float step_growth = 1.3f; // from the fourth, each step's price is the one before's times this
    int guns = 800;
    int engine = 800;
    int fuel = 500;
    int bombs = 500;
    int armour = 400;
    int sight = 300;
    int suppression = 500;
    int bottle = 400;
    int ammo = 500;
    int ammo2 = 800;
    int flaps = 400;
    int gunner = 800; // a fighter's rear gunner (#246): the guns' price to start

    friend constexpr bool operator==(const Prices&, const Prices&) = default;
};
// What the plane at `step` of a line costs (design/aircraft_roster.md, Unlocking and prices): the
// first is free, then step2, then step3, and from the fourth step3 times step_growth for each step
// past the third, rounded to the nearest 500.
[[nodiscard]] int plane_price(int step, const Prices& p) noexcept;
[[nodiscard]] int upgrade_price(Upgrade u, const Prices& p) noexcept;

struct PlaneProgress {
    bool owned = false;
    UpgradeSet upgrades = 0; // bought
    // Bought but not fitted (design/hangar_parts.md, #262): you choose which of a part's fits is
    // on. Empty in a file from before, so everything bought stays fitted.
    UpgradeSet unfitted = 0;

    friend constexpr bool operator==(const PlaneProgress&, const PlaneProgress&) = default;
};
// The upgrades a plane flies with: those bought, less those you've taken off.
[[nodiscard]] constexpr UpgradeSet fitted_upgrades(const PlaneProgress& p) noexcept {
    return static_cast<UpgradeSet>(p.upgrades & ~p.unfitted);
}

// One nation's points and planes, by their step in its line. You always own the first fighter.
struct NationProgress {
    Nation nation = Nation::US;
    int points = 0;
    std::array<PlaneProgress, kMaxLine> planes{{{true, 0}}};
    int flying = 0; // the line step chosen to fly

    friend constexpr bool operator==(const NationProgress&, const NationProgress&) = default;
};

struct Progress {
    // By nation_slot(): the roster's nations, in kRosterNations' order.
    std::array<NationProgress, kRosterNations.size()> nations{
        {{Nation::US}, {Nation::Germany}, {Nation::UK}}};

    friend constexpr bool operator==(const Progress&, const Progress&) = default;
};
// Where a roster nation's progress is kept: its place in kRosterNations (the US for a nation not
// on the roster).
[[nodiscard]] constexpr int nation_slot(Nation n) noexcept {
    for (std::size_t i = 0; i < kRosterNations.size(); ++i) {
        if (kRosterNations[i] == n) {
            return static_cast<int>(i);
        }
    }
    return 0;
}

// Why a purchase can or can't happen.
enum class BuyState : std::uint8_t {
    Owned,  // bought already
    Locked, // no such step; or, for an upgrade, the plane (or the upgrade it goes on) isn't owned
    TooDear,
    Open, // can be bought
};
// A plane is open to buy at its price, whatever else you own (design/aircraft_roster.md).
[[nodiscard]] BuyState plane_state(const NationProgress& n, int step, const Prices& p) noexcept;
[[nodiscard]] BuyState upgrade_state(const NationProgress& n, int step, Upgrade u,
                                     const Prices& p) noexcept;
// Buys if open; false (and nothing changes) otherwise.
bool buy_plane(NationProgress& n, int step, const Prices& p) noexcept;
bool buy_upgrade(NationProgress& n, int step, Upgrade u, const Prices& p) noexcept;

// progress.txt: `key = value` lines.
[[nodiscard]] std::string to_progress(const Progress& g);
// Reads a progress text over `g`: what it doesn't mention keeps its value. Each unknown line or
// bad value adds a line to `errors`. True if there were none.
bool from_progress(std::string_view text, Progress& g, std::string& errors);

} // namespace wof
