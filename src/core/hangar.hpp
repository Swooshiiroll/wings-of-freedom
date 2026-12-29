#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "core/progress.hpp"
#include "core/range_setup.hpp"

namespace wof {

// The plane screen's cursor and what pressing does (design/menus.md, design/aircraft_tree.md,
// design/aircraft_roster.md): the campaign's hangar, and training's, where everything is free. A
// nation tab sits at the top; under it a page tab row, when the nation's line has planes on more
// than one page; then the planes of the page and the buttons, with the highlighted plane's stats
// beside them. Choosing a plane opens its fitting screen (core/fitting.hpp, #262). No SDL; the
// front end draws it (game/hangar_view.hpp).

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

// Rules: the campaign's GAME RULES button (#361); training's Rules is its Reset row.
enum class HangarKind : std::uint8_t { Nation, Page, Plane, Fly, Reset, Quit, Secret, Rules };
struct HangarRow {
    HangarKind kind = HangarKind::Plane;
    int index = 0; // the line step
};
// The rows: the planes by their line step, Fly, Reset progress (in training: Rules), Quit, the
// nation tab, the secret planes' rows, the page tab and the campaign's Rules.
inline constexpr int kHangarFly = kMaxLine;
inline constexpr int kHangarReset = kHangarFly + 1;
// Training's Rules button, in Reset's place: the range's options (#234).
inline constexpr int kHangarRules = kHangarReset;
inline constexpr int kHangarQuit = kHangarFly + 2;
inline constexpr int kHangarNation = kHangarFly + 3;
// The secret planes' rows, under the page's planes once unlocked (design/aircraft_tree.md): the
// F-22A at kHangarSecret, the XF-77 Starling at kHangarSecret + 1.
inline constexpr int kHangarSecret = kHangarFly + 4;
inline constexpr int kHangarPage = kHangarSecret + kSecretPlaneCount; // the page tab row
// The campaign's Rules button (#361), under Fly: its save slot's GAME RULES.
inline constexpr int kHangarSlotRules = kHangarPage + 1;
inline constexpr int kHangarRows = kHangarSlotRules + 1;
[[nodiscard]] HangarRow hangar_row(int row) noexcept;

struct Hangar;
// The buttons under the planes, top to bottom: the campaign's Fly, Rules, Reset progress, Quit
// (owner, #361); training's Fly, Rules (in Reset's row), Quit; on a multiplayer save PAINT then
// DONE (owner, 2026-12-13), no Quit. The count, and the row of each.
[[nodiscard]] int hangar_buttons(const Hangar& h) noexcept;
[[nodiscard]] int hangar_button(const Hangar& h, int slot) noexcept;
// Where a button row sits among them (0 the top), or -1 for a row that isn't a button shown.
[[nodiscard]] int hangar_button_slot(const Hangar& h, int row) noexcept;

struct Hangar {
    FighterLine line = fighter_line(Nation::US); // the nation tab's planes
    int row = 0;
    int step = 0;         // the plane whose stats show
    int page = 0;         // the page of planes shown (line_page)
    bool confirm = false; // pressed once on a purchase or reset: press again to do it
    bool training = false;
    // On a multiplayer save (#338, PR 6b): Fly is DONE (back to the lobby, the base or the
    // battle), Reset is PAINT (its looks), and there's no Quit, reset or secret plane.
    bool multiplayer = false;
    // Under Banks Shared (design/coop_saves.md): its points are the co-op save's VAULT (owner).
    bool vault = false;
    // The host just refused a purchase (the vault spent first): INSUFFICIENT FUNDS shows in the
    // hint's place for a moment (owner; the front end times it).
    bool refused = false;
    // The secret planes (kSecretPlanes, one bit each): whether each row shows (the front end says:
    // unlocked, and on the US tab), whether one is the plane being looked at (showing_secret is
    // 0 for none, else its index + 1), and whether each is the one picked.
    std::array<bool, kSecretPlaneCount> secret_shown{};
    std::array<bool, kSecretPlaneCount> secret_flying{};
    int showing_secret = 0;
};
// Shows or hides one secret plane's row. `chosen`: it's the plane to fly, and no other secret plane
// is chosen; if it wasn't already chosen, the hangar opens on it.
void hangar_secret(Hangar& h, PlaneId plane, bool shown, bool chosen) noexcept;
// The secret plane chosen to fly, if any.
[[nodiscard]] std::optional<PlaneId> chosen_secret(const Hangar& h) noexcept;
// The secret plane whose stats show, if any.
[[nodiscard]] std::optional<PlaneId> shown_secret(const Hangar& h) noexcept;
// A hangar on `line`, on the plane at `step`, its page shown.
[[nodiscard]] Hangar hangar_on(FighterLine line, int step) noexcept;
// The hangar as it opens: on the plane chosen to fly.
[[nodiscard]] Hangar open_hangar(const NationProgress& n) noexcept;
// Training's, on the plane the range setup flies (or the nation's first). Inside a save (`own`,
// #310), only its planes count: one it doesn't own gives way to the plane it flies.
[[nodiscard]] Hangar open_training_hangar(Nation nation, const RangeSetup& s,
                                          const NationProgress* own = nullptr) noexcept;

// Moves the cursor with the mouse. Moving cancels a confirmation, and onto a plane shows that
// plane's stats.
void hangar_point(Hangar& h, int row);
// Shows `page` (a click on its tab), if it has planes: on the page row, the page's first plane's
// stats beside it.
void hangar_page(Hangar& h, int page);
// The pad's bumpers (#320): the previous (-1) or next (1) era page from anywhere on the screen,
// as Left and Right on the page tab; nothing when the line has one page.
void hangar_page_step(Hangar& h, int dir);
// Up (-1) or down (1); the page tab, and above it the nation tab, are at the top.
void hangar_move(Hangar& h, int by);

enum class HangarAction : std::uint8_t {
    None,
    Fly,
    Quit,       // to the Singleplayer Menu (#310), or the title outside a save
    Rules,      // training: the range's options (Training Options)
    SlotRules,  // the campaign: its save slot's GAME RULES (#361)
    NextNation, // the nation tab
    PrevNation,
    Changed, // the progress (campaign) or the range setup (training) changed: save it
    Paint,   // multiplayer: the plane's paint looks (the Hangar showcase), in Reset's place
    // A plane was chosen (or bought): it's the one to fly, so save, then open its fitting screen
    // (#262). Leaving it, the cursor goes on to Fly (hangar_fitted).
    Fit,
};
// Left (-1) or right (1): on the nation tab, the next nation that way; on the page tab, the next
// page.
HangarAction hangar_side(Hangar& h, int dir);
// Enter or a click on the cursor's row. In the campaign, buying and resetting take two presses.
// Choosing or buying a plane opens its fitting screen (HangarAction::Fit).
HangarAction hangar_select(Hangar& h, NationProgress& n, const Prices& p);
// The same in training: picking a plane opens its fitting screen. Inside a save (`own`, #310) only
// a plane it owns can be picked, and only its bought fits fitted. Rules
// opens the range's options; Fly flies the range.
HangarAction hangar_select_training(Hangar& h, RangeSetup& s, const NationProgress* own = nullptr);
// Right (owner, 2026-12-09, #298). On a plane you own, what Enter does: it's the one to fly, and
// its fitting screen opens. On one to buy, or either secret plane, nothing: buying stays on
// Enter. On the nation and page tabs, as hangar_side.
HangarAction hangar_right(Hangar& h, NationProgress& n, const Prices& p);
// The same in training, where every plane is free: Right on any plane opens its fitting screen.
HangarAction hangar_right_training(Hangar& h, RangeSetup& s, const NationProgress* own = nullptr);
// Back from a plane's fitting screen: the cursor goes on to Fly.
void hangar_fitted(Hangar& h);
// Back from it by Left (#298): the cursor on that plane.
void hangar_back_to_plane(Hangar& h);

} // namespace wof
