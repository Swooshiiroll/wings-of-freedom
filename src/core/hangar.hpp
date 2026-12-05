#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "core/progress.hpp"
#include "core/range_setup.hpp"

namespace wof {

// The plane screen's cursor and what pressing does (design/menus.md, design/aircraft_tree.md,
// design/aircraft_roster.md): the campaign's hangar, and training's, where everything is free. A
// nation tab sits at the top; under it a page tab row, when the nation's line has planes on more
// than one page; then two columns: the planes of the page and the buttons on the left, the
// upgrades on the right. No SDL; the front end draws it (game/hangar_view.hpp).

// The pages a line is split into by the year each plane entered service: 1931-39, 1940-42 and
// 1943-45.
inline constexpr int kHangarPages = 3;
[[nodiscard]] constexpr int line_page(int year) noexcept {
    return year <= 1939 ? 0 : year <= 1942 ? 1 : 2;
}
[[nodiscard]] const char* page_name(int page) noexcept; // "1931-39"
// The pages of a line that have planes, in order; only these show.
[[nodiscard]] std::vector<int> line_pages(FighterLine line);
// The line steps on a page, in order.
[[nodiscard]] std::vector<int> page_steps(FighterLine line, int page);

enum class HangarKind : std::uint8_t { Nation, Page, Plane, Upgrade, Fly, Reset, Quit, Secret };
struct HangarRow {
    HangarKind kind = HangarKind::Plane;
    int index = 0; // the line step, or the upgrade row (core/upgrades.hpp)
};
// The rows: the planes by their line step, the upgrade rows, Fly, Reset progress (in training:
// Rules), Quit, the nation tab, the secret plane and the page tab.
inline constexpr int kHangarUpgrades = kMaxLine; // the first upgrade row
inline constexpr int kHangarFly = kHangarUpgrades + kUpgradeRows;
inline constexpr int kHangarReset = kHangarFly + 1;
// Training's Rules button, in Reset's place: the range's options (#234).
inline constexpr int kHangarRules = kHangarReset;
inline constexpr int kHangarQuit = kHangarFly + 2;
inline constexpr int kHangarNation = kHangarFly + 3;
// The secret plane's row, under the page's planes once it's unlocked (design/aircraft_tree.md).
inline constexpr int kHangarSecret = kHangarFly + 4;
inline constexpr int kHangarPage = kHangarFly + 5; // the page tab row
inline constexpr int kHangarRows = kHangarFly + 6;
[[nodiscard]] HangarRow hangar_row(int row) noexcept;

struct Hangar {
    FighterLine line = fighter_line(Nation::US); // the nation tab's planes
    int row = 0;
    int step = 0;         // the plane whose upgrades show
    int page = 0;         // the page of planes shown (line_page)
    bool confirm = false; // pressed once on a purchase or reset: press again to do it
    bool training = false;
    // Where the cursor last was in each column, to come back to.
    int left = 0;
    int right = kHangarUpgrades;
    // The secret plane: whether its row shows (the front end says: unlocked, and on the US tab),
    // whether it's the plane being looked at (it has no upgrades), and whether it's the one picked.
    bool secret = false;
    bool showing_secret = false;
    bool secret_flying = false;
};
// Shows or hides the secret plane's row. `chosen`: it's the plane to fly; the hangar opens on it.
void hangar_secret(Hangar& h, bool shown, bool chosen) noexcept;
// A hangar on `line`, on the plane at `step`, its page shown.
[[nodiscard]] Hangar hangar_on(FighterLine line, int step) noexcept;
// The hangar as it opens: on the plane chosen to fly.
[[nodiscard]] Hangar open_hangar(const NationProgress& n) noexcept;
// Training's, on the plane the range setup flies (or the nation's first).
[[nodiscard]] Hangar open_training_hangar(Nation nation, const RangeSetup& s) noexcept;

// Moves the cursor with the mouse. Moving cancels a confirmation, and onto a plane shows that
// plane's upgrades.
void hangar_point(Hangar& h, int row);
// Shows `page` (a click on its tab), if it has planes: on the page row, the page's first plane's
// upgrades beside it.
void hangar_page(Hangar& h, int page);
// Up (-1) or down (1) within a column; the page tab and above it the nation tab are above both.
void hangar_move(Hangar& h, int by);

enum class HangarAction : std::uint8_t {
    None,
    Fly,
    Quit,       // to the title screen
    Rules,      // training: the range's options (Training Options)
    NextNation, // the nation tab
    PrevNation,
    Changed, // the progress (campaign) or the range setup (training) changed: save it
};
// Left (-1) or right (1): on the nation tab, the next nation that way; on the page tab, the next
// page; else over to the other column.
HangarAction hangar_side(Hangar& h, int dir);
// Enter or a click on the cursor's row. In the campaign, buying and resetting take two presses.
// Choosing or buying a plane moves the cursor on to Fly.
HangarAction hangar_select(Hangar& h, NationProgress& n, const Prices& p);
// The same in training: pick a plane, fit or remove a modification, at no cost. Rules opens the
// range's options; Fly flies the range.
HangarAction hangar_select_training(Hangar& h, RangeSetup& s);

} // namespace wof
