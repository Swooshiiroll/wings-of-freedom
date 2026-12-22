#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "core/plane_rules.hpp"
#include "core/progress.hpp"
#include "core/upgrades.hpp"
#include "core/weapons.hpp"

namespace wof {

// The fitting screen (design/hangar_parts.md, #262, #267): a plane's parts down the left, the
// highlighted part's ladder of fits on the right. Each part is a ladder (core/upgrades.hpp), step
// 0 the factory fit. ARMOUR opens its zones in the left column (#315, design/armour.md), each a
// ladder of its own. No SDL; the front end draws it.

// How many parts a plane shows: REAR GUNNER, the last, only on a plane that carried one.
[[nodiscard]] int fit_parts(PlaneId plane) noexcept;
[[nodiscard]] const char* part_name(FitPart part) noexcept; // "ENGINE"; a zone's "PILOT"
// Whether a part has nothing to choose: its factory fit alone (not ARMOUR, which opens its zones).
[[nodiscard]] bool factory_part(PlaneId plane, FitPart part) noexcept;
// What the ARMOUR row says of an outfit's zones (armour_zones): NONE, 2 ZONES, 2 ZONES, SEALED or
// SEALED.
[[nodiscard]] std::string armour_summary(std::uint8_t zones);
// A step's note for its details: what it fixed or bettered on the fit before, and why it came in;
// the factory step's, a line about the part it left the factory with.
[[nodiscard]] std::string fit_note(PlaneId plane, FitPart part, int step);

// What a fit gives over the factory fit on its part's measure (design/hangar_parts.md, owner
// 2026-12-07): engine, top speed and climb averaged; guns, fire; fuel, endurance (each a share,
// 0.1 for +10%); bombs, the pounds more carried. 0 for the other parts.
[[nodiscard]] float fit_gain(PlaneId plane, FitPart part, int step, const WeaponParams& w) noexcept;
// The calibres GUNS fits are priced and ordered at: `w`, with the machine guns' damage the shop
// keeps (Prices::priced_rifle_damage and priced_heavy_damage, #429).
[[nodiscard]] WeaponParams priced_weapons(WeaponParams w, const Prices& p) noexcept;
// What a fit costs: the factory fit nothing; a researched part's base price for each of its set
// gains, never under the floor; an armour fit the zone price for each zone it covers, and sealed
// tanks theirs (NONE and factory armour free, #315); the other parts their set prices. Rounded to
// the nearest 100.
[[nodiscard]] int fit_price(PlaneId plane, FitPart part, int step, const Prices& prices,
                            const WeaponParams& w) noexcept;

// A ladder in the screen's order (owner, 2026-12-07): the factory fit first, then the fits from
// least to most beneficial on the part's own measure, which is their price order (a tie: the
// higher ceiling last). An armour zone's: NONE, the factory kit, then the rest lightest first, as
// its table lists them (owner, Q1 and NQ1). The steps keep their research numbers, which
// progress.txt saves; only the rows move.
struct LadderOrder {
    std::array<int, kMaxSteps> step{};
    int count = 1;
};
[[nodiscard]] LadderOrder ladder_order(PlaneId plane, FitPart part) noexcept;
// The step shown on a row of the ladder, and the row a step is shown on.
[[nodiscard]] int fit_step_at(PlaneId plane, FitPart part, int row) noexcept;
[[nodiscard]] int fit_row_of(PlaneId plane, FitPart part, int step) noexcept;

enum class FitState : std::uint8_t {
    Fitted,  // on the plane now
    Owned,   // bought, not on
    Open,    // can be bought
    TooDear, // not enough points
    Locked,  // the plane isn't owned, or a stacked fit's step below isn't
};
[[nodiscard]] FitState fit_state(const NationProgress& n, int line_step, FitPart part, int step,
                                 int price) noexcept;

struct Fitting {
    PlaneId plane = PlaneId::P26A;
    int line_step = 0;     // the plane's step in its line (the campaign's progress is kept by it)
    int part = 0;          // the highlighted part (a FitPart; fit_parts() is BACK)
    int fit = 0;           // the highlighted row of its ladder (fitting_step: its step)
    bool in_fits = false;  // the cursor is in the right column
    bool confirm = false;  // pressed once on a purchase: press again to buy and fit
    bool training = false; // everything free
    bool at_base = false;  // opened from the base's Shop row
    bool vault = false;    // its points are a co-op save's VAULT (Banks Shared, owner)
    bool refused = false;  // as the Hangar's: INSUFFICIENT FUNDS, in the key tips' place
    // Opened from a hangar (the campaign's or training's): Left on the parts closes it (owner,
    // 2026-12-09, #298; not the base shop's or Training Options').
    bool left_closes = false;
    // ARMOUR's zones in the left column (#315): `zone` the highlighted one (0 PILOT to 5 TANKS;
    // kArmourZones is its BACK).
    bool in_zones = false;
    int zone = 0;
};
[[nodiscard]] constexpr FitPart fitting_part(const Fitting& f) noexcept {
    if (f.in_zones) {
        return zone_part(f.zone < kArmourZones ? f.zone : 0);
    }
    return static_cast<FitPart>(f.part < kListParts ? f.part : 0);
}
// The step on the highlighted row.
[[nodiscard]] int fitting_step(const Fitting& f) noexcept;
// The parts list ends in BACK (owner, 2026-12-06): the part index after the plane's last part; so
// does the zone list.
[[nodiscard]] bool fitting_on_back(const Fitting& f) noexcept;
// How many rows the left column has before its BACK: the parts, or ARMOUR's zones.
[[nodiscard]] int fitting_rows(const Fitting& f) noexcept;
// The highlighted row of the left column (a part, or a zone; fitting_rows() is BACK).
[[nodiscard]] int fitting_row(const Fitting& f) noexcept;
// Opens on the engine, its fitted step highlighted.
[[nodiscard]] Fitting open_fitting(PlaneId plane, int line_step, const Outfit& fitted,
                                   bool training) noexcept;
enum class FitAction : std::uint8_t {
    None,
    Changed, // the progress (campaign) or the range setup (training) changed: save it
    Back,    // Enter on BACK, or Left from a hangar's parts: close the screen, as Esc does
};
// Up (-1) or down (1) within the column (the parts' ends in BACK, as do the zones'). Moving among
// the parts or zones shows each one's ladder, its fitted step highlighted.
void fitting_move(Fitting& f, int by, const Outfit& fitted) noexcept;
// Left (-1) to the parts, right (1) to the fits (not from BACK, which has none). Right on ARMOUR
// opens its zones, and Left on the zones (or their BACK) goes back to the parts on ARMOUR (owner,
// 2026-12-10). Left on the parts or BACK, where the screen came from a hangar (left_closes),
// closes it: Back (#298).
FitAction fitting_side(Fitting& f, int dir, const Outfit& fitted = {}) noexcept;
// Esc: up one level from ARMOUR's zones or a zone's fits (owner, 2026-12-10); false where it
// should close the screen, as before.
bool fitting_back(Fitting& f, const Outfit& fitted = {}) noexcept;
// The mouse: onto a row of the left column (a part or zone; fitting_rows() is BACK), or a step of
// the shown ladder.
void fitting_point(Fitting& f, bool in_fits, int index, const Outfit& fitted) noexcept;

// Enter. On BACK, Back (the zones' BACK goes back to the parts). On ARMOUR, into its zones; on any
// other part or a zone, over to its fits. On a fit: an owned one is fitted (an armour kit into
// every zone it covers); one to buy takes two presses, and is then owned and fitted at once
// (owner, 2026-12-20, #414).
FitAction fitting_select(Fitting& f, NationProgress& n, const Prices& prices,
                         const WeaponParams& w);
// Training: any fit, free, at once; inside a save (`bought`, #310) only one bought there.
FitAction fitting_select_training(Fitting& f, Outfit& fitted,
                                  const PlaneProgress* bought = nullptr);
// The outfit with the highlighted fit on: what the stats preview (an armour kit in all its zones).
[[nodiscard]] Outfit fitting_preview(const Fitting& f, const Outfit& fitted) noexcept;

// A plane's figures as the screens show them (the stats beside the plane list, and while picking
// a fit).
struct PlaneStats {
    float mph = 0.0f;
    float climb_fpm = 0.0f;
    float stall_mph = 0.0f;
    float turn_s = 0.0f;
    float endurance_h = 0.0f;
    float fire = 0.0f;       // damage a second, every gun firing
    float fire_s = 0.0f;     // how long the guns last, the longest-lasting gun's
    std::uint8_t armour = 0; // the zones armoured (armour_zones; TANKS's bit: sealed)
    int bombs = 0;
    float bomb_lb = 0.0f;
};
[[nodiscard]] PlaneStats plane_stats(const PlaneRules& pr, std::uint8_t armour, const PlaneScale& s,
                                     const WeaponParams& w) noexcept;
// The fire (damage a second) of a plane's fixed guns.
[[nodiscard]] float pilot_fire(const PlaneType& t, const WeaponParams& w) noexcept;

} // namespace wof
