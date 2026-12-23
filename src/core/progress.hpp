#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include "core/look.hpp"
#include "core/planes.hpp"
#include "core/upgrades.hpp"

namespace wof {

// What the player has earned (design/aircraft_tree.md): points, planes and their fits, per
// nation. The front end keeps it in progress.txt next to the game.

// Prices (tuning.txt `price.*`), all (start) values.
struct Prices {
    int step2 = 3000;         // the second fighter of a line
    int step3 = 8000;         // the third
    float step_growth = 1.3f; // from the fourth, each step's price is the one before's times this
    // The researched parts' base prices (design/hangar_parts.md, owner 2026-12-07): each buys the
    // gain below over the factory fit, and a fit costs in proportion.
    int guns = 800;
    int engine = 800;
    int fuel = 500;
    int bombs = 500;
    float gain_engine = 0.10f;    // +10%: top speed and climb, the two gains averaged
    float gain_guns = 0.25f;      // +25% fire (damage a second)
    float gain_fuel = 0.45f;      // +45% endurance
    float gain_bombs_lb = 500.0f; // 500 lb more carried
    float fit_floor = 0.25f;      // no fit costs less than this share of its part's base price
    // The machine guns' damage a GUNS fit's fire is priced and ordered at (#429): the owner's
    // balance tune made them hit harder in a fight (3.5 and 6), not cost more, so the shop keeps
    // the damage they had before it.
    float priced_rifle_damage = 1.0f;
    float priced_heavy_damage = 2.5f;
    // Armour by zone (#315, design/armour.md): each zone a fit covers, and sealed tanks.
    int armour_zone = 500;
    int sealed_tanks = 700;
    // The other parts' set prices.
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
// What an old upgrade cost, refunded when an old progress.txt is read (owner, 2026-12-07). Armour
// at the 400 it was sold for: its price is no longer tuned (#315).
[[nodiscard]] int upgrade_price(Upgrade u, const Prices& p) noexcept;
inline constexpr int kOldArmourPrice = 400;

struct PlaneProgress {
    bool owned = false;
    // The fits owned on each part: bit s for step s (the factory's, step 0, is always owned).
    std::array<std::uint16_t, kFitParts> fits{};
    Outfit fitted{}; // the one on each part
    // Its paint looks (design/paint_unlocks.md, #290): bit 1 << Look for each one unlocked (Plain
    // is always), the one it wears, and the bests its goals are judged on, flown in it.
    std::uint8_t looks = 0;
    Look look = Look::Plain;
    int best_kills = 0; // the most planes shot down in one sortie
    int best_wave = 0;  // the highest wave cleared in one Escalation run

    friend constexpr bool operator==(const PlaneProgress&, const PlaneProgress&) = default;
};
// Whether a look is unlocked (Plain always is).
[[nodiscard]] bool owns_look(const PlaneProgress& p, Look look) noexcept;
[[nodiscard]] bool owns_fit(const PlaneProgress& p, FitPart part, int step) noexcept;
// Whether a fit is free to fit without buying: an armour zone's NONE, or the armour it left the
// factory with (#315).
[[nodiscard]] bool free_fit(PlaneId plane, FitPart part, int step) noexcept;

// One nation's points and planes, by their step in its line. You always own the first fighter.
struct NationProgress {
    Nation nation = Nation::US;
    int points = 0;
    std::array<PlaneProgress, kMaxLine> planes{{{true}}};
    int flying = 0; // the line step chosen to fly
    // Points an old progress.txt's upgrades were refunded (#267), for the hangar to say once; never
    // saved.
    int refunded = 0;

    friend constexpr bool operator==(const NationProgress&, const NationProgress&) = default;
};

struct Progress {
    // By nation_slot(): the roster's nations, in kRosterNations' order.
    std::array<NationProgress, kRosterNations.size()> nations{
        {{Nation::US}, {Nation::Germany}, {Nation::UK}, {Nation::Japan}}};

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
    Locked, // no such step; or, for a fit, the plane (or the fit it goes on) isn't owned
    TooDear,
    Open, // can be bought
};
// A plane is open to buy at its price, whatever else you own (design/aircraft_roster.md).
[[nodiscard]] BuyState plane_state(const NationProgress& n, int step, const Prices& p) noexcept;
bool buy_plane(NationProgress& n, int step, const Prices& p) noexcept;
// A fit of a plane you own, at `price` (core/fitting.hpp prices it): any fit at any time, but a
// stacked one only on the step below it (owner, 2026-12-07).
[[nodiscard]] BuyState fit_buy_state(const NationProgress& n, int step, FitPart part, int fit,
                                     int price) noexcept;
// Buys if open, owned but not fitted; false (and nothing changes) otherwise. An armour kit is
// owned in every zone it covers (#315).
bool buy_fit(NationProgress& n, int step, FitPart part, int fit, int price) noexcept;

// progress.txt: `key = value` lines (format 4: format 2's (#267), the paint looks (#290, format
// 3) and armour by zone, #315).
[[nodiscard]] std::string to_progress(const Progress& g);
// Reads a progress text over `g`: what it doesn't mention keeps its value. Each unknown line or
// bad value adds a line to `errors`. True if there were none. An old file's upgrades (format 1)
// are refunded at their price (owner, 2026-12-07): the planes go back to their factory fits, the
// points onto the nation's, and NationProgress::refunded says how many. An armour step from before
// armour by zone (format 2 and 3, `<id>.armour = 1`) becomes its kit, and sealed tanks if it sealed
// them, owned and fitted (owner, 2026-12-10, design/armour_old_saves.md).
bool from_progress(std::string_view text, Progress& g, std::string& errors,
                   const Prices& prices = Prices{});

} // namespace wof
