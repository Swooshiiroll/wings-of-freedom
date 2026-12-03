#pragma once

#include <cstdint>

#include "core/progress.hpp"
#include "core/range_setup.hpp"

namespace wof {

// The plane screen's cursor and what pressing does (design/menus.md, design/aircraft_tree.md):
// the campaign's hangar, and training's, where everything is free. A nation tab sits above two
// columns: the planes and buttons on the left, the upgrades on the right. No SDL; the front end
// draws it (game/hangar_view.hpp).

enum class HangarKind : std::uint8_t { Nation, Plane, Upgrade, Fly, Reset, Quit, Secret };
struct HangarRow {
    HangarKind kind = HangarKind::Plane;
    int index = 0; // the tree step, or the upgrade row (core/upgrades.hpp)
};
// The rows: the three planes, the upgrade rows, Fly, Reset progress (in training: Rules), Quit,
// and the nation tab.
inline constexpr int kHangarFly = kTreeSteps + kUpgradeRows;
inline constexpr int kHangarReset = kHangarFly + 1;
// Training's Rules button, in Reset's place: the range's options (#234).
inline constexpr int kHangarRules = kHangarReset;
inline constexpr int kHangarQuit = kHangarFly + 2;
inline constexpr int kHangarNation = kHangarFly + 3;
// The secret plane's row, under the three planes once it's unlocked (design/aircraft_tree.md).
inline constexpr int kHangarSecret = kHangarFly + 4;
inline constexpr int kHangarRows = kHangarFly + 5;
[[nodiscard]] HangarRow hangar_row(int row) noexcept;

struct Hangar {
    int row = 0;
    int step = 0;         // the plane whose upgrades show
    bool confirm = false; // pressed once on a purchase or reset: press again to do it
    bool training = false;
    // Where the cursor last was in each column, to come back to.
    int left = 0;
    int right = kTreeSteps;
    // The secret plane: whether its row shows (the front end says: unlocked, and on the US tab),
    // whether it's the plane being looked at (it has no upgrades), and whether it's the one picked.
    bool secret = false;
    bool showing_secret = false;
    bool secret_flying = false;
};
// Shows or hides the secret plane's row. `chosen`: it's the plane to fly; the hangar opens on it.
void hangar_secret(Hangar& h, bool shown, bool chosen) noexcept;
// The hangar as it opens: on the plane chosen to fly.
[[nodiscard]] Hangar open_hangar(const NationProgress& n) noexcept;
// Training's, on the plane the range setup flies (or the nation's first).
[[nodiscard]] Hangar open_training_hangar(Nation nation, const RangeSetup& s) noexcept;

// Moves the cursor with the mouse. Moving cancels a confirmation, and onto a plane shows that
// plane's upgrades.
void hangar_point(Hangar& h, int row) noexcept;
// Up (-1) or down (1) within a column; the nation tab is above both.
void hangar_move(Hangar& h, int by) noexcept;

enum class HangarAction : std::uint8_t {
    None,
    Fly,
    Quit,       // to the title screen
    Rules,      // training: the range's options (Training Options)
    NextNation, // the nation tab
    PrevNation,
    Changed, // the progress (campaign) or the range setup (training) changed: save it
};
// Left (-1) or right (1): on the nation tab, the next nation that way; else over to the other
// column.
HangarAction hangar_side(Hangar& h, int dir) noexcept;
// Enter or a click on the cursor's row. In the campaign, buying and resetting take two presses.
// Choosing or buying a plane moves the cursor on to Fly.
HangarAction hangar_select(Hangar& h, NationProgress& n, const Prices& p) noexcept;
// The same in training: pick a plane, fit or remove a modification, at no cost. Rules opens the
// range's options; Fly flies the range.
HangarAction hangar_select_training(Hangar& h, Nation nation, RangeSetup& s) noexcept;

} // namespace wof
