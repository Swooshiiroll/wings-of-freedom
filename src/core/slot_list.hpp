#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/menu.hpp"
#include "core/slots.hpp"

namespace wof {

// The save slot list (design/saves.md, The slot list): Singleplayer on the title opens it. Which
// row and button are lit, the name being typed, the dialogs, and what keys and the mouse do. No SDL
// and no files: the front end draws it (game/slots_view.hpp) and does what it asks
// (game/game_dir.hpp).

enum class SlotMode : std::uint8_t {
    Browse,
    Naming,        // typing a name: for a new slot, a rename or a copy
    ConfirmDelete, // "Delete <name>?"
    WarnOlder,     // saved by an older version, or another build of the same stable (#386):
                   // Play (with a backup) or Back
    Blocked,       // saved by a newer version: Back only
};
enum class Naming : std::uint8_t { New, Rename, Copy };

// The buttons under the list. The first four act on the lit slot, so they're grey until one is
// lit; BACK (to the title, as Esc) always works (owner, 2026-12-11). A new slot comes from the
// "+ NEW SLOT" row, so there's no button for it.
enum SlotButton : int { kSlotPlay, kSlotRename, kSlotCopy, kSlotDelete, kSlotBack, kSlotButtons };

// How many rows show at once; the list scrolls past that.
inline constexpr int kSlotVisibleRows = 8;

struct SlotList {
    std::vector<SlotInfo> slots;       // sorted (sort_slots)
    std::string game_version;          // this build's
    std::string new_base = "Campaign"; // a new one's suggested name: "Co-op" for co-op saves (#361)
    bool coop =
        false;    // Host game's co-op saves: their words and one-line rows (design/coop_saves.md)
    int row = -1; // -1 none lit (it opens so); 0 to slots.size(), which is "+ NEW SLOT"
    int top = 0;  // the first row shown
    int button = kSlotPlay;
    SlotMode mode = SlotMode::Browse;
    Naming naming = Naming::New;
    std::string text; // the name being typed
    bool selected =
        false; // all of it highlighted (Ctrl+A, #456): the next key or paste replaces it
    NameProblem problem = NameProblem::None;
    int choice = 0; // a dialog's lit button: 0 the first (YES or PLAY), 1 the second (NO or BACK)
    // A problem the front end had (the game directory can't be written, a rename failed), shown
    // under the heading until the list is read again.
    std::string notice;
    // The mouse is in use (owner, 2026-12-11): a slot lights only when clicked, and a button only
    // while the pointer is on it (`hover`, -1 for none). A key gives the keys their lit button
    // back.
    bool mouse = false;
    int hover = -1;
    int clicked = -1; // the row the last click lit, so a double click is two on one row
};

// What the front end has to do.
enum class SlotDo : std::uint8_t {
    None,
    Back,   // to the title
    Play,   // open `name` (after backing it up, if `backup`) and go on to the campaign's modes
    Create, // a new, empty slot called `name`
    Rename, // `name` becomes `to`
    Copy,   // `name` is copied to `to`
    Delete, // `name` goes, with its backup
};
struct SlotAction {
    SlotDo what = SlotDo::None;
    std::string name;
    std::string to;
    bool backup = false;
};

// Sorts the slots (the one played last is first) and lights none: the buttons stay grey until a
// slot is picked.
[[nodiscard]] SlotList open_slot_list(std::vector<SlotInfo> slots, std::string game_version);
// Lights the slot called `name`, if there is one (after the list is read again); else leaves the
// lit row as it is.
void slot_select(SlotList& l, std::string_view name);

[[nodiscard]] int slot_rows(const SlotList& l) noexcept; // the slots and "+ NEW SLOT"
[[nodiscard]] bool slot_on_new(const SlotList& l) noexcept;
[[nodiscard]] bool slot_button_enabled(const SlotList& l, int button) noexcept;
// Whether `button` is drawn lit: one that can be pressed, and the keys' lit button, or with the
// mouse in use the one under the pointer.
[[nodiscard]] bool slot_button_lit(const SlotList& l, int button) noexcept;
// The lit slot, or nullptr on "+ NEW SLOT" or when none is lit.
[[nodiscard]] const SlotInfo* slot_lit(const SlotList& l) noexcept;

// Arrows, Enter and Esc (Up and Down pick a row, Left and Right a button, Enter presses it, or
// makes a slot on "+ NEW SLOT"). There are no letter keys.
SlotAction slot_input(SlotList& l, MenuInput in);
// A button, from a click.
SlotAction slot_press(SlotList& l, int button);
// Starts naming a new slot (Enter or a click on "+ NEW SLOT").
void slot_begin_new(SlotList& l);
// Typed text (UTF-8): the allowed characters are added, up to the length limit. They replace a
// highlighted name; when none is allowed, it stays, highlight and all.
void slot_type(SlotList& l, std::string_view text);
// The last character, or all of a highlighted name.
void slot_backspace(SlotList& l) noexcept;
// Ctrl+A (#456): highlights the name being typed, if there's any of it.
void slot_select_all(SlotList& l) noexcept;

// --- Where things are, in view pixels, for the mouse and the drawing -------------------------
struct SlotLayout {
    float list_x = 0.0f;
    float list_y = 0.0f;
    float list_w = 448.0f;
    float row_h = 22.0f;
    float buttons_y = 0.0f;
    float button_x0 = 0.0f;
    float button_w = 68.0f;
    float button_gap = 6.0f;
    float button_h = 14.0f;
    float box_x = 0.0f; // a dialog's box
    float box_y = 0.0f;
    float box_w = 360.0f;
    float box_h = 84.0f;
    float choice_w = 72.0f; // its two buttons, side by side near its bottom
    float choice_y = 0.0f;
    float choice_x0 = 0.0f;
    float choice_x1 = 0.0f;
};
[[nodiscard]] SlotLayout slot_layout(int view_w, int view_h) noexcept;
// What's under a view position: a list row (counting from the first row shown, so add top), a
// button, or a dialog's choice; -1 for nothing.
[[nodiscard]] int slot_row_at(const SlotList& l, int view_w, int view_h, float x, float y) noexcept;
[[nodiscard]] int slot_button_at(int view_w, int view_h, float x, float y) noexcept;
[[nodiscard]] int slot_choice_at(int view_w, int view_h, float x, float y) noexcept;

// The mouse moved, over `button` (-1 for none). The first move after the keys clears what they
// lit, the slot and the button, so nothing is lit until a slot is clicked (owner, 2026-12-11).
void slot_mouse_moved(SlotList& l, int button) noexcept;
// A click on a list row (a shown row plus top): lights that slot; `clicks` 2 or more, after a
// click on the same row, plays it; one on "+ NEW SLOT" starts naming a new slot.
SlotAction slot_click_row(SlotList& l, int row, int clicks);
// The mouse on a dialog's choice lights it.
void slot_point_choice(SlotList& l, int choice) noexcept;
// A click on a dialog's choice.
SlotAction slot_choose(SlotList& l, int choice);

} // namespace wof
