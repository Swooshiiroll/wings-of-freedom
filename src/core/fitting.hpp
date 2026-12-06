#pragma once

#include <cstdint>
#include <string>

#include "core/plane_rules.hpp"
#include "core/progress.hpp"
#include "core/weapons.hpp"

namespace wof {

// The fitting screen (design/hangar_parts.md, #262): a plane's parts down the left, the
// highlighted part's ladder of fits on the right. The first pass builds each part from today's
// upgrade rows: its ladder is the plane as built, then each tier of the row's upgrade; a row whose
// upgrade came from the factory is a ladder of one, the factory fit. No SDL; the front end draws
// it.

// The parts in the screen's order (the engine first, where it opens), each an upgrade row.
inline constexpr int kFitParts = 10;
[[nodiscard]] int part_row(int part) noexcept;
// How many parts a plane shows: REAR GUNNER, the last, only on a plane that carried one.
[[nodiscard]] int fit_parts(PlaneId plane) noexcept;
[[nodiscard]] const char* part_name(int part) noexcept; // "ENGINE"

// A part's ladder: its steps, the first what the plane left the factory with.
[[nodiscard]] int ladder_steps(PlaneId plane, int part) noexcept;
[[nodiscard]] bool factory_part(PlaneId plane, int part) noexcept;
// The upgrade a step adds (step 1 and up).
[[nodiscard]] Upgrade step_upgrade(int part, int step) noexcept;
[[nodiscard]] std::string fit_name(PlaneId plane, int part, int step);
// A step's note for its details: what it fixed or bettered on the fit before, and why it came in
// (core/fit_text.hpp); the factory step's, a line about the part it left the factory with.
[[nodiscard]] std::string fit_note(PlaneId plane, int part, int step);

// Which step of a part is on, given the upgrades fitted; how many are owned, given those bought.
[[nodiscard]] int fitted_step(PlaneId plane, UpgradeSet fitted, int part) noexcept;
[[nodiscard]] int owned_steps(PlaneId plane, UpgradeSet bought, int part) noexcept;
// The fitted set with a part on `step`: its row's first `step` tiers on, the rest off.
[[nodiscard]] UpgradeSet with_step(UpgradeSet fitted, int part, int step) noexcept;

enum class FitState : std::uint8_t {
    Fitted,  // on the plane now
    Owned,   // bought, not on
    Open,    // can be bought
    TooDear, // not enough points
    Locked,  // the step below isn't bought yet
};
[[nodiscard]] FitState fit_state(PlaneId plane, const PlaneProgress& p, int points, int part,
                                 int step, const Prices& prices) noexcept;
[[nodiscard]] int fit_price(int part, int step, const Prices& prices) noexcept;

struct Fitting {
    PlaneId plane = PlaneId::P26A;
    int line_step = 0;     // the plane's step in its line (the campaign's progress is kept by it)
    int part = 0;          // the highlighted part
    int fit = 0;           // the highlighted step of its ladder
    bool in_fits = false;  // the cursor is in the right column
    bool confirm = false;  // pressed once on a purchase: press again to buy
    bool training = false; // everything free
    bool at_base = false;  // opened from the base's Shop row
};
// The parts list ends in BACK (owner, 2026-12-06): the part index after the plane's last part.
[[nodiscard]] bool fitting_on_back(const Fitting& f) noexcept;
// Opens on the engine, its fitted step highlighted.
[[nodiscard]] Fitting open_fitting(PlaneId plane, int line_step, UpgradeSet fitted,
                                   bool training) noexcept;
// Up (-1) or down (1) within the column (the parts' ends in BACK). Moving among the parts shows
// each part's ladder, its fitted step highlighted.
void fitting_move(Fitting& f, int by, UpgradeSet fitted) noexcept;
// Left (-1) to the parts, right (1) to the fits (not from BACK, which has none).
void fitting_side(Fitting& f, int dir) noexcept;
// The mouse: onto a part (or BACK, index fit_parts), or a step of the shown ladder.
void fitting_point(Fitting& f, bool in_fits, int index, UpgradeSet fitted) noexcept;

enum class FitAction : std::uint8_t {
    None,
    Changed, // the progress (campaign) or the range setup (training) changed: save it
    Back,    // Enter on BACK: close the screen, as Esc does
};
// Enter. On BACK, Back. On a part, over to its fits. On a fit: an owned one is fitted; one to buy
// takes two presses, and is then owned, to fit with another press (the approved mock-up).
FitAction fitting_select(Fitting& f, NationProgress& n, const Prices& prices);
// Training: any fit, free, at once.
FitAction fitting_select_training(Fitting& f, UpgradeSet& fitted);

// A plane's figures as the screens show them (the stats beside the plane list, and while picking
// a fit).
struct PlaneStats {
    float mph = 0.0f;
    float climb_fpm = 0.0f;
    float stall_mph = 0.0f;
    float turn_s = 0.0f;
    float endurance_h = 0.0f;
    float fire = 0.0f;   // damage a second, every gun firing
    float fire_s = 0.0f; // how long the guns last, the longest-lasting gun's
    bool armour = false;
    int bombs = 0;
    float bomb_lb = 0.0f;
};
[[nodiscard]] PlaneStats plane_stats(const PlaneRules& pr, bool armour, const PlaneScale& s,
                                     const WeaponParams& w) noexcept;
// Whether a plane flies with armour: fitted, or from the factory.
[[nodiscard]] bool armoured(PlaneId plane, UpgradeSet fitted) noexcept;

} // namespace wof
