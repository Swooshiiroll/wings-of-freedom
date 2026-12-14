#pragma once

#include <cstdint>

namespace wof {

// The screens before the plane screen (design/menus.md, #310): the title, Save Selection
// (design/saves.md: its own model, core/slot_list.hpp), the Singleplayer Menu inside the save
// chosen, and the Campaign Menu (its modes). Which row is lit and what pressing it does. No SDL;
// the front end draws them. On every screen, a row or button that can't be chosen is greyed out
// and never lit, and the cursor passes it by (owner, 2026-12-09).

enum class FrontPage : std::uint8_t { Title, Slots, Single, Modes };

enum TitleRow : int {
    kTitleSingle,
    kTitleMultiplayer, // design/multiplayer.md (lit with #338's menus)
    kTitleOptions,
    kTitleQuit,
    kTitleRows
};
enum SingleRow : int {
    kSingleCampaign,
    kSingleTraining,
    kSingleHangar,
    kSingleOptions,
    kSingleQuit,
    kSingleRows
};
enum ModeRow : int { kModeEscalation, kModeBack, kModeRows };

struct Front {
    FrontPage page = FrontPage::Title;
    int row = 0;
};

[[nodiscard]] int front_rows(FrontPage page) noexcept;
[[nodiscard]] bool front_enabled(FrontPage page, int row) noexcept;

// Up or down, round and round, past the rows that can't be chosen.
void front_move(Front& f, int by) noexcept;
// The mouse: lights a row, unless it can't be chosen.
void front_point(Front& f, int row) noexcept;

enum class FrontAction : std::uint8_t {
    None,
    Escalation, // to the campaign's plane screen
    Slots,      // Save Selection opens: the front end reads the slots
    Training,   // to training's plane screen, inside the save
    Hangar,     // to the showcase of the save's planes and their paint (paint_unlocks.md)
    Options,
    Title,       // the Singleplayer Menu's Quit: back to the title, out of the save
    Multiplayer, // the title's Multiplayer: its screens (core/mp_front.hpp)
    Exit,
};
// Enter or a click on the lit row.
FrontAction front_select(Front& f) noexcept;
// Esc: the Campaign Menu goes back to the Singleplayer Menu, that to Save Selection (Slots), Save
// Selection to the title; the title stays (only Quit quits).
FrontAction front_back(Front& f) noexcept;
// The Singleplayer Menu, its first row lit: a save was chosen, or Main menu came back to it.
[[nodiscard]] constexpr Front single_menu() noexcept {
    return {FrontPage::Single, kSingleCampaign};
}

// Where a page's rows are in the view, in art pixels: centred, one under another.
struct FrontLayout {
    float x = 0.0f;
    float y = 0.0f; // the first row's top
    float w = 240.0f;
    float row_h = 16.0f;
};
[[nodiscard]] FrontLayout front_layout(FrontPage page, int view_w, int view_h) noexcept;
// The row under a view position, or -1.
[[nodiscard]] int front_row_at(FrontPage page, int view_w, int view_h, float x, float y) noexcept;

} // namespace wof
