#pragma once

#include <cstdint>

namespace wof {

// The screens before the plane screen (design/menus.md): the title, the save slots
// (design/saves.md: their own model, core/slot_list.hpp) and the campaign's modes. Which row is lit
// and what pressing it does. No SDL; the front end draws them.

enum class FrontPage : std::uint8_t { Title, Slots, Modes };

enum TitleRow : int {
    kTitleCampaign,
    kTitleMultiplayer, // in development: darkened, never lit
    kTitleTraining,
    kTitleOptions,
    kTitleExit,
    kTitleRows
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
    Slots,      // the save slots page opens: the front end reads the slots
    Training,   // to the training plane screen
    Options,
    Exit,
};
// Enter or a click on the lit row.
FrontAction front_select(Front& f) noexcept;
// Esc: the modes go back to the save slots (Slots), the slots to the title; the title stays (only
// Exit quits).
FrontAction front_back(Front& f) noexcept;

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
