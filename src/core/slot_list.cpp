#include "core/slot_list.hpp"

#include <algorithm>
#include <utility>

namespace wof {
namespace {

// Keeps the lit row on screen.
void keep_visible(SlotList& l) noexcept {
    if (l.row < l.top) {
        l.top = l.row;
    } else if (l.row >= l.top + kSlotVisibleRows) {
        l.top = l.row - kSlotVisibleRows + 1;
    }
    l.top = std::clamp(l.top, 0, std::max(0, slot_rows(l) - kSlotVisibleRows));
}

// The lit button stays if it can be pressed; otherwise Play, or Delete for a slot that can't be
// read (all it can do). With no slot lit only BACK can be: if it isn't lit, Play stays marked (not
// drawn lit).
void fix_button(SlotList& l) noexcept {
    if (!slot_button_enabled(l, l.button)) {
        l.button = slot_button_enabled(l, kSlotDelete) && !slot_button_enabled(l, kSlotPlay)
                       ? kSlotDelete
                       : kSlotPlay;
    }
}

std::vector<std::string> names_except(const SlotList& l, std::string_view skip) {
    std::vector<std::string> names;
    for (const SlotInfo& s : l.slots) {
        if (skip.empty() || !same_name(s.name, skip)) {
            names.push_back(s.name);
        }
    }
    return names;
}

std::vector<std::string> all_names(const SlotList& l) {
    return names_except(l, {});
}

void start_naming(SlotList& l, Naming what, std::string text) {
    l.mode = SlotMode::Naming;
    l.naming = what;
    l.text = std::move(text);
    l.selected = false;
    l.problem = NameProblem::None;
}

// Enter on the name: checked, then done.
SlotAction finish_naming(SlotList& l) {
    const SlotInfo* lit = slot_lit(l);
    const std::string own = l.naming == Naming::Rename && lit != nullptr ? lit->name : "";
    // A rename may change only the case of the slot's own name.
    l.problem =
        check_slot_name(l.text, l.naming == Naming::Rename ? names_except(l, own) : all_names(l));
    if (l.problem != NameProblem::None) {
        return {};
    }
    SlotAction a;
    if (l.naming == Naming::New) {
        a.what = SlotDo::Create;
        a.name = l.text;
    } else if (lit != nullptr) {
        a.what = l.naming == Naming::Rename ? SlotDo::Rename : SlotDo::Copy;
        a.name = lit->name;
        a.to = l.text;
        if (a.what == SlotDo::Rename && a.name == a.to) {
            a = {}; // nothing changed
        }
    }
    l.mode = SlotMode::Browse;
    l.text.clear();
    return a;
}

SlotAction play(SlotList& l) {
    const SlotInfo* lit = slot_lit(l);
    if (lit == nullptr || !lit->readable) {
        return {};
    }
    switch (slot_open(l.game_version, lit->version)) {
    case SlotOpen::Open:
        return {SlotDo::Play, lit->name, {}, false};
    case SlotOpen::WarnOlder:
        l.mode = SlotMode::WarnOlder;
        l.choice = 0;
        return {};
    case SlotOpen::Block:
        l.mode = SlotMode::Blocked;
        l.choice = 0;
        return {};
    }
    return {};
}

bool inside(float x, float y, float left, float top, float w, float h) noexcept {
    return x >= left && x < left + w && y >= top && y < top + h;
}

} // namespace

SlotList open_slot_list(std::vector<SlotInfo> slots, std::string game_version) {
    SlotList l;
    sort_slots(slots);
    l.slots = std::move(slots);
    l.game_version = std::move(game_version);
    fix_button(l);
    return l;
}

void slot_select(SlotList& l, std::string_view name) {
    for (std::size_t i = 0; i < l.slots.size(); ++i) {
        if (same_name(l.slots[i].name, name)) {
            l.row = static_cast<int>(i);
            break;
        }
    }
    l.row = std::min(l.row, slot_rows(l) - 1); // -1 stays: none lit
    keep_visible(l);
    fix_button(l);
}

int slot_rows(const SlotList& l) noexcept {
    return static_cast<int>(l.slots.size()) + 1;
}

bool slot_on_new(const SlotList& l) noexcept {
    return l.row >= static_cast<int>(l.slots.size());
}

const SlotInfo* slot_lit(const SlotList& l) noexcept {
    return slot_on_new(l) || l.row < 0 ? nullptr : &l.slots[static_cast<std::size_t>(l.row)];
}

bool slot_button_enabled(const SlotList& l, int button) noexcept {
    const SlotInfo* lit = slot_lit(l);
    switch (button) {
    case kSlotPlay:
    case kSlotRename:
    case kSlotCopy:
        return lit != nullptr && lit->readable;
    case kSlotDelete:
        return lit != nullptr;
    case kSlotBack:
        return true;
    default:
        return false;
    }
}

bool slot_button_lit(const SlotList& l, int button) noexcept {
    return l.mode == SlotMode::Browse && slot_button_enabled(l, button) &&
           button == (l.mouse ? l.hover : l.button);
}

void slot_begin_new(SlotList& l) {
    if (l.mode == SlotMode::Browse) {
        start_naming(l, Naming::New, next_slot_name(all_names(l), l.new_base));
    }
}

SlotAction slot_press(SlotList& l, int button) {
    if (l.mode != SlotMode::Browse || !slot_button_enabled(l, button)) {
        return {};
    }
    l.button = button;
    const SlotInfo* lit = slot_lit(l);
    switch (button) {
    case kSlotPlay:
        return play(l);
    case kSlotRename:
        start_naming(l, Naming::Rename, lit->name);
        return {};
    case kSlotCopy:
        start_naming(l, Naming::Copy, copy_slot_name(lit->name));
        return {};
    case kSlotDelete:
        l.mode = SlotMode::ConfirmDelete;
        l.choice = 1; // NO, so a stray Enter keeps it
        return {};
    case kSlotBack:
        return {SlotDo::Back, {}, {}, false};
    default:
        return {};
    }
}

SlotAction slot_choose(SlotList& l, int choice) {
    const SlotInfo* lit = slot_lit(l);
    const SlotMode was = l.mode;
    l.mode = SlotMode::Browse;
    l.hover = -1; // the pointer is on the dialog's button, not the list's
    if (choice != 0 || lit == nullptr) {
        return {};
    }
    if (was == SlotMode::ConfirmDelete) {
        return {SlotDo::Delete, lit->name, {}, false};
    }
    if (was == SlotMode::WarnOlder) {
        return {SlotDo::Play, lit->name, {}, true};
    }
    return {};
}

SlotAction slot_input(SlotList& l, MenuInput in) {
    l.mouse = false; // the keys' lit button is drawn again
    l.hover = -1;
    l.clicked = -1;
    switch (l.mode) {
    case SlotMode::Browse:
        switch (in) {
        case MenuInput::Up:
        case MenuInput::Down: {
            const int rows = slot_rows(l);
            if (l.row < 0) { // none lit: Down starts at the top, Up at "+ NEW SLOT"
                l.row = in == MenuInput::Up ? rows - 1 : 0;
            } else {
                l.row = (l.row + (in == MenuInput::Up ? -1 : 1) + rows) % rows;
            }
            keep_visible(l);
            fix_button(l);
            return {};
        }
        case MenuInput::Left:
        case MenuInput::Right: {
            // The next button that can be pressed: only BACK while no slot is lit.
            const int step = in == MenuInput::Left ? -1 : 1;
            int b = l.button;
            for (int tried = 0; tried < kSlotButtons; ++tried) {
                b = (b + step + kSlotButtons) % kSlotButtons;
                if (slot_button_enabled(l, b)) {
                    l.button = b;
                    break;
                }
            }
            return {};
        }
        case MenuInput::Select:
            // A lit BACK is pressed, also on "+ NEW SLOT": Enter does what's drawn lit.
            if (slot_on_new(l) && l.button != kSlotBack) {
                slot_begin_new(l);
                return {};
            }
            return slot_press(l, l.button);
        case MenuInput::Back:
            return {SlotDo::Back, {}, {}, false};
        case MenuInput::Clear:
            return {}; // no key deletes a slot: it takes the DELETE button
        }
        return {};
    case SlotMode::Naming:
        l.selected = false;
        if (in == MenuInput::Select) {
            return finish_naming(l);
        }
        if (in == MenuInput::Back) {
            l.mode = SlotMode::Browse;
            l.text.clear();
            l.problem = NameProblem::None;
        }
        return {};
    case SlotMode::ConfirmDelete:
    case SlotMode::WarnOlder:
        if (in == MenuInput::Left || in == MenuInput::Right) {
            l.choice = 1 - l.choice;
            return {};
        }
        if (in == MenuInput::Select) {
            return slot_choose(l, l.choice);
        }
        if (in == MenuInput::Back) {
            l.mode = SlotMode::Browse;
        }
        return {};
    case SlotMode::Blocked:
        if (in == MenuInput::Select || in == MenuInput::Back) {
            l.mode = SlotMode::Browse;
        }
        return {};
    }
    return {};
}

void slot_type(SlotList& l, std::string_view text) {
    if (l.mode != SlotMode::Naming) {
        return;
    }
    std::string name = l.selected ? std::string{} : l.text;
    bool any = false;
    for (const char c : text) {
        if (slot_name_char(c) && name.size() < kSlotNameMax) {
            name.push_back(c);
            any = true;
        }
    }
    if (any) {
        l.text = std::move(name);
        l.selected = false;
        l.problem = NameProblem::None;
    }
}

void slot_backspace(SlotList& l) noexcept {
    if (l.mode == SlotMode::Naming && !l.text.empty()) {
        if (l.selected) {
            l.text.clear();
        } else {
            l.text.pop_back();
        }
        l.selected = false;
        l.problem = NameProblem::None;
    }
}

void slot_select_all(SlotList& l) noexcept {
    l.selected = l.mode == SlotMode::Naming && !l.text.empty();
}

SlotLayout slot_layout(int view_w, int view_h) noexcept {
    SlotLayout s;
    const auto w = static_cast<float>(view_w);
    const auto h = static_cast<float>(view_h);
    // Centred in the view: a 270-high block of heading, rows and buttons.
    const float top = static_cast<float>(static_cast<int>((h - 270.0f) * 0.5f));
    s.list_x = static_cast<float>(static_cast<int>((w - s.list_w) * 0.5f));
    s.list_y = top + 36.0f;
    s.buttons_y = s.list_y + static_cast<float>(kSlotVisibleRows) * s.row_h + 8.0f;
    const float buttons_w = static_cast<float>(kSlotButtons) * s.button_w +
                            static_cast<float>(kSlotButtons - 1) * s.button_gap;
    s.button_x0 = static_cast<float>(static_cast<int>((w - buttons_w) * 0.5f));
    s.box_x = static_cast<float>(static_cast<int>((w - s.box_w) * 0.5f));
    s.box_y = static_cast<float>(static_cast<int>((h - s.box_h) * 0.5f));
    s.choice_y = s.box_y + s.box_h - 22.0f;
    s.choice_x0 = s.box_x + s.box_w * 0.5f - s.choice_w - 8.0f;
    s.choice_x1 = s.box_x + s.box_w * 0.5f + 8.0f;
    return s;
}

int slot_row_at(const SlotList& l, int view_w, int view_h, float x, float y) noexcept {
    const SlotLayout s = slot_layout(view_w, view_h);
    if (!inside(x, y, s.list_x, s.list_y, s.list_w,
                s.row_h * static_cast<float>(kSlotVisibleRows))) {
        return -1;
    }
    const int row = l.top + static_cast<int>((y - s.list_y) / s.row_h);
    return row < slot_rows(l) ? row : -1;
}

int slot_button_at(int view_w, int view_h, float x, float y) noexcept {
    const SlotLayout s = slot_layout(view_w, view_h);
    for (int b = 0; b < kSlotButtons; ++b) {
        const float bx = s.button_x0 + static_cast<float>(b) * (s.button_w + s.button_gap);
        if (inside(x, y, bx, s.buttons_y, s.button_w, s.button_h)) {
            return b;
        }
    }
    return -1;
}

int slot_choice_at(int view_w, int view_h, float x, float y) noexcept {
    const SlotLayout s = slot_layout(view_w, view_h);
    if (inside(x, y, s.choice_x0, s.choice_y, s.choice_w, s.button_h)) {
        return 0;
    }
    if (inside(x, y, s.choice_x1, s.choice_y, s.choice_w, s.button_h)) {
        return 1;
    }
    return -1;
}

void slot_mouse_moved(SlotList& l, int button) noexcept {
    if (l.mode != SlotMode::Browse) {
        return;
    }
    if (!l.mouse) { // from the keys: what they lit goes, BACK too
        l.mouse = true;
        l.row = -1;
        l.button = kSlotPlay;
        fix_button(l);
    }
    l.hover = button;
}

SlotAction slot_click_row(SlotList& l, int row, int clicks) {
    if (l.mode != SlotMode::Browse || row < 0 || row >= slot_rows(l)) {
        return {};
    }
    if (clicks >= 2 && l.clicked < 0) {
        // The second press of a double click that began before the list: on the button that
        // opened it. It used to open the new-slot box or play a slot (owner, 2026-12-10).
        return {};
    }
    if (!l.mouse) {
        l.button = kSlotPlay; // the keys' lit button goes, BACK too
    }
    // A double click is two on one row: a quick click on another row only lights it.
    const bool twice = clicks >= 2 && l.clicked == row;
    l.clicked = row;
    l.mouse = true;
    l.hover = -1;
    l.row = row;
    keep_visible(l);
    fix_button(l);
    if (slot_on_new(l)) {
        slot_begin_new(l);
        return {};
    }
    return twice ? slot_press(l, kSlotPlay) : SlotAction{};
}

void slot_point_choice(SlotList& l, int choice) noexcept {
    if ((l.mode == SlotMode::ConfirmDelete || l.mode == SlotMode::WarnOlder) &&
        (choice == 0 || choice == 1)) {
        l.choice = choice;
    }
}

} // namespace wof
