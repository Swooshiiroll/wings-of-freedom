#include <doctest/doctest.h>

#include "core/slot_list.hpp"

using namespace wof;

namespace {

SlotInfo slot(const char* name, const char* version, const char* saved) {
    SlotInfo s;
    s.name = name;
    s.version = version;
    s.saved = saved;
    return s;
}

SlotList three(const char* game = "0.1.0-pre.80") {
    return open_slot_list({slot("Older", "0.1.0-pre.70", "2026-12-01 10:00"),
                           slot("Mine", "0.1.0-pre.80", "2026-12-07 10:00"),
                           slot("Newer", "0.1.0-pre.90", "2026-12-03 10:00")},
                          game);
}

void type(SlotList& l, const char* text) {
    slot_type(l, text);
}

} // namespace

TEST_CASE("The list opens on the slot played last, with Play lit, and ends with + NEW SLOT") {
    const SlotList l = three();
    CHECK(slot_rows(l) == 4);
    CHECK(l.row == 0);
    REQUIRE(slot_lit(l) != nullptr);
    CHECK(slot_lit(l)->name == "Mine");
    CHECK(l.button == kSlotPlay);
    const SlotList empty = open_slot_list({}, "0.1.0");
    CHECK(slot_rows(empty) == 1);
    CHECK(slot_on_new(empty));
    CHECK(empty.button == kSlotNew); // nothing to play
}

TEST_CASE("Playing this version's slot opens it at once") {
    SlotList l = three();
    const SlotAction a = slot_input(l, MenuInput::Select);
    CHECK(a.what == SlotDo::Play);
    CHECK(a.name == "Mine");
    CHECK_FALSE(a.backup);
}

TEST_CASE("An older slot warns first, and Play backs it up; Back keeps it closed") {
    SlotList l = three();
    slot_select(l, "Older");
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.mode == SlotMode::WarnOlder);
    CHECK(l.choice == 0); // PLAY lit
    slot_input(l, MenuInput::Right);
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None); // BACK
    CHECK(l.mode == SlotMode::Browse);
    slot_input(l, MenuInput::Select);
    const SlotAction a = slot_input(l, MenuInput::Select);
    CHECK(a.what == SlotDo::Play);
    CHECK(a.name == "Older");
    CHECK(a.backup);
}

TEST_CASE("A newer slot is blocked: only Back") {
    SlotList l = three();
    slot_select(l, "Newer");
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.mode == SlotMode::Blocked);
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.mode == SlotMode::Browse);
}

TEST_CASE("New slot: offers Campaign N, takes typing, refuses bad names, then creates it") {
    SlotList l = three();
    slot_input(l, MenuInput::Up); // round to + NEW SLOT
    CHECK(slot_on_new(l));
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.mode == SlotMode::Naming);
    CHECK(l.naming == Naming::New);
    CHECK(l.text == "Campaign 1");
    while (!l.text.empty()) {
        slot_backspace(l);
    }
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.problem == NameProblem::Empty);
    type(l, "mine");
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.problem == NameProblem::Taken);
    type(l, "/*?2"); // only the 2 is allowed
    CHECK(l.text == "mine2");
    const SlotAction a = slot_input(l, MenuInput::Select);
    CHECK(a.what == SlotDo::Create);
    CHECK(a.name == "mine2");
    CHECK(l.mode == SlotMode::Browse);
}

TEST_CASE("Typing stops at 24 characters; Esc gives up the name") {
    SlotList l = three();
    slot_press(l, kSlotNew);
    type(l, "abcdefghijklmnopqrstuvwxyz");
    CHECK(l.text.size() == kSlotNameMax);
    slot_input(l, MenuInput::Back);
    CHECK(l.mode == SlotMode::Browse);
    CHECK(l.text.empty());
}

TEST_CASE("Rename and copy start from the slot's name; a rename may change only the case") {
    SlotList l = three();
    CHECK(slot_press(l, kSlotRename).what == SlotDo::None);
    CHECK(l.text == "Mine");
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None); // unchanged: nothing to do
    slot_press(l, kSlotRename);
    l.text = "MINE";
    SlotAction a = slot_input(l, MenuInput::Select);
    CHECK(a.what == SlotDo::Rename);
    CHECK(a.name == "Mine");
    CHECK(a.to == "MINE");

    slot_press(l, kSlotCopy);
    CHECK(l.text == "Mine (copy)");
    a = slot_input(l, MenuInput::Select);
    CHECK(a.what == SlotDo::Copy);
    CHECK(a.name == "Mine");
    CHECK(a.to == "Mine (copy)");
}

TEST_CASE("Delete asks first, with No lit") {
    SlotList l = three();
    CHECK(slot_input(l, MenuInput::Clear).what == SlotDo::None); // the Delete key
    CHECK(l.mode == SlotMode::ConfirmDelete);
    CHECK(l.choice == 1);
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.mode == SlotMode::Browse);
    slot_press(l, kSlotDelete);
    slot_input(l, MenuInput::Left);
    const SlotAction a = slot_input(l, MenuInput::Select);
    CHECK(a.what == SlotDo::Delete);
    CHECK(a.name == "Mine");
}

TEST_CASE("A slot that can't be read can only be deleted") {
    SlotInfo bad = slot("Broken", "", "");
    bad.readable = false;
    SlotList l = open_slot_list({bad}, "0.1.0");
    CHECK_FALSE(slot_button_enabled(l, kSlotPlay));
    CHECK_FALSE(slot_button_enabled(l, kSlotRename));
    CHECK_FALSE(slot_button_enabled(l, kSlotCopy));
    CHECK(slot_button_enabled(l, kSlotDelete));
    CHECK(l.button == kSlotDelete); // all it can do
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.mode == SlotMode::ConfirmDelete);
}

TEST_CASE("Left and right skip buttons that can't be pressed; Esc and Back leave") {
    SlotList l = three();
    slot_input(l, MenuInput::Up); // + NEW SLOT: only New and Back
    CHECK(l.button == kSlotNew);
    slot_input(l, MenuInput::Right);
    CHECK(l.button == kSlotBack);
    slot_input(l, MenuInput::Right);
    CHECK(l.button == kSlotNew);
    CHECK(slot_input(l, MenuInput::Back).what == SlotDo::Back);
    CHECK(slot_press(l, kSlotBack).what == SlotDo::Back);
}

TEST_CASE("A long list scrolls to keep the lit row in sight") {
    std::vector<SlotInfo> many;
    for (int i = 0; i < 20; ++i) {
        many.push_back(slot(("Slot " + std::to_string(i + 10)).c_str(), "", ""));
    }
    SlotList l = open_slot_list(many, "0.1.0");
    for (int i = 0; i < 12; ++i) {
        slot_input(l, MenuInput::Down);
    }
    CHECK(l.row == 12);
    CHECK(l.top == 12 - kSlotVisibleRows + 1);
    slot_input(l, MenuInput::Up);
    slot_input(l, MenuInput::Up);
    CHECK(l.top <= l.row);
    slot_select(l, "Slot 10");
    CHECK(l.row == 0);
    CHECK(l.top == 0);
}

TEST_CASE("The mouse finds rows, buttons and a dialog's choices where they're drawn") {
    SlotList l = three();
    const SlotLayout s = slot_layout(480, 270);
    CHECK(s.buttons_y + s.button_h < 262.0f); // above the hint line
    for (int row = 0; row < slot_rows(l); ++row) {
        const float y = s.list_y + (static_cast<float>(row) + 0.5f) * s.row_h;
        CHECK(slot_row_at(l, 480, 270, 240.0f, y) == row);
    }
    CHECK(slot_row_at(l, 480, 270, 2.0f, s.list_y + 4.0f) == -1);
    for (int b = 0; b < kSlotButtons; ++b) {
        const float x = s.button_x0 + static_cast<float>(b) * (s.button_w + s.button_gap) + 4.0f;
        CHECK(slot_button_at(480, 270, x, s.buttons_y + 4.0f) == b);
    }
    CHECK(slot_choice_at(480, 270, s.choice_x0 + 4.0f, s.choice_y + 4.0f) == 0);
    CHECK(slot_choice_at(480, 270, s.choice_x1 + 4.0f, s.choice_y + 4.0f) == 1);
    slot_point_row(l, 1); // Mine, Newer, Older: by last played
    CHECK(slot_lit(l)->name == "Newer");
    slot_press(l, kSlotDelete);
    slot_point_choice(l, 0);
    CHECK(slot_choose(l, 0).what == SlotDo::Delete);
}
