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

// The three slots with "Mine" picked, as after a click on it.
SlotList three_mine() {
    SlotList l = three();
    slot_select(l, "Mine");
    return l;
}

void type(SlotList& l, const char* text) {
    slot_type(l, text);
}

} // namespace

TEST_CASE("The list opens with nothing lit, the slot played last first, and ends with + NEW SLOT") {
    const SlotList l = three();
    CHECK(slot_rows(l) == 4);
    CHECK(l.slots.front().name == "Mine");
    CHECK(l.row == -1);
    CHECK(slot_lit(l) == nullptr);
    CHECK_FALSE(slot_on_new(l));
    const SlotList empty = open_slot_list({}, "0.1.0");
    CHECK(slot_rows(empty) == 1);
    CHECK(empty.row == -1);
    CHECK_FALSE(slot_on_new(empty));
}

TEST_CASE("Selecting a name that isn't there leaves nothing lit; a name that is lights it") {
    // The game reads the list again with "" (a fresh open, after a delete) or a name.
    SlotList l = three();
    slot_select(l, "");
    CHECK(l.row == -1);
    CHECK(slot_lit(l) == nullptr);
    slot_select(l, "Gone");
    CHECK(l.row == -1);
    CHECK(slot_lit(l) == nullptr);
    slot_select(l, "newer"); // any case
    REQUIRE(slot_lit(l) != nullptr);
    CHECK(slot_lit(l)->name == "Newer");
    slot_select(l, "Gone"); // a later miss leaves the lit slot where it is
    REQUIRE(slot_lit(l) != nullptr);
    CHECK(slot_lit(l)->name == "Newer");
}

TEST_CASE("The buttons are Play, Rename, Copy and Delete, grey until a slot is picked, and Back") {
    static_assert(kSlotButtons == 5);
    SlotList l = three();
    for (int b = 0; b < kSlotBack; ++b) {
        CHECK_FALSE(slot_button_enabled(l, b));
        CHECK_FALSE(slot_button_lit(l, b));
        CHECK(slot_press(l, b).what == SlotDo::None);
        CHECK(l.mode == SlotMode::Browse);
    }
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None); // nothing to press
    CHECK(l.mode == SlotMode::Browse);
    // Back always works, but nothing is lit when the list opens.
    CHECK(slot_button_enabled(l, kSlotBack));
    CHECK_FALSE(slot_button_lit(l, kSlotBack));
    slot_input(l, MenuInput::Down); // the first slot
    for (int b = 0; b < kSlotButtons; ++b) {
        CHECK(slot_button_enabled(l, b));
    }
    CHECK(l.button == kSlotPlay);
    CHECK(slot_button_lit(l, kSlotPlay));
    slot_input(l, MenuInput::Up); // wraps to + NEW SLOT
    CHECK(slot_on_new(l));
    for (int b = 0; b < kSlotBack; ++b) {
        CHECK_FALSE(slot_button_enabled(l, b)); // + NEW SLOT isn't a save
    }
    CHECK(slot_press(l, kSlotBack).what == SlotDo::Back);
}

TEST_CASE("From nothing, Down lights the first slot and Up lights + NEW SLOT") {
    SlotList l = three();
    slot_input(l, MenuInput::Down);
    CHECK(l.row == 0);
    REQUIRE(slot_lit(l) != nullptr);
    CHECK(slot_lit(l)->name == "Mine");
    SlotList up = three();
    slot_input(up, MenuInput::Up);
    CHECK(slot_on_new(up));
    CHECK(up.row == slot_rows(up) - 1);
    SlotList empty = open_slot_list({}, "0.1.0");
    slot_input(empty, MenuInput::Down); // + NEW SLOT is the only row
    CHECK(slot_on_new(empty));
}

TEST_CASE("While no slot is lit, Left and Right reach only Back, and Enter on it leaves") {
    SlotList l = three();
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    slot_input(l, MenuInput::Right);
    CHECK(l.button == kSlotBack);
    CHECK(slot_button_lit(l, kSlotBack));
    slot_input(l, MenuInput::Left);
    CHECK(l.button == kSlotBack); // nothing else can be pressed
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::Back);
}

TEST_CASE("No key but Esc acts on the list: Delete (Clear) does nothing") {
    SlotList l = three_mine();
    CHECK(slot_input(l, MenuInput::Clear).what == SlotDo::None);
    CHECK(l.mode == SlotMode::Browse); // no delete question
    CHECK(slot_input(l, MenuInput::Back).what == SlotDo::Back);
}

TEST_CASE("Playing this version's slot opens it at once") {
    SlotList l = three_mine();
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
    slot_begin_new(l);
    type(l, "abcdefghijklmnopqrstuvwxyz");
    CHECK(l.text.size() == kSlotNameMax);
    slot_input(l, MenuInput::Back);
    CHECK(l.mode == SlotMode::Browse);
    CHECK(l.text.empty());
}

TEST_CASE("Rename and copy start from the slot's name; a rename may change only the case") {
    SlotList l = three_mine();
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
    SlotList l = three_mine();
    CHECK(slot_press(l, kSlotDelete).what == SlotDo::None);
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
    CHECK_FALSE(slot_button_enabled(l, kSlotDelete)); // nothing lit yet
    slot_input(l, MenuInput::Down);
    CHECK_FALSE(slot_button_enabled(l, kSlotPlay));
    CHECK_FALSE(slot_button_enabled(l, kSlotRename));
    CHECK_FALSE(slot_button_enabled(l, kSlotCopy));
    CHECK(slot_button_enabled(l, kSlotDelete));
    CHECK(l.button == kSlotDelete); // all it can do
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::None);
    CHECK(l.mode == SlotMode::ConfirmDelete);
}

TEST_CASE("Left and right go round the buttons that can be pressed; Esc leaves") {
    SlotList l = three_mine();
    CHECK(l.button == kSlotPlay);
    slot_input(l, MenuInput::Right);
    CHECK(l.button == kSlotRename);
    slot_input(l, MenuInput::Right);
    slot_input(l, MenuInput::Right);
    CHECK(l.button == kSlotDelete);
    slot_input(l, MenuInput::Right);
    CHECK(l.button == kSlotBack);
    slot_input(l, MenuInput::Right); // round to the first
    CHECK(l.button == kSlotPlay);
    slot_input(l, MenuInput::Left);
    CHECK(l.button == kSlotBack);
    // A slot that can't be read has only Delete, and Back.
    SlotInfo bad = slot("Broken", "", "");
    bad.readable = false;
    SlotList broken = open_slot_list({bad}, "0.1.0");
    slot_input(broken, MenuInput::Down);
    CHECK(broken.button == kSlotDelete);
    slot_input(broken, MenuInput::Right);
    CHECK(broken.button == kSlotBack);
    slot_input(broken, MenuInput::Right);
    CHECK(broken.button == kSlotDelete);
    CHECK(slot_input(l, MenuInput::Back).what == SlotDo::Back);
}

TEST_CASE("A long list scrolls to keep the lit row in sight") {
    std::vector<SlotInfo> many;
    for (int i = 0; i < 20; ++i) {
        many.push_back(slot(("Slot " + std::to_string(i + 10)).c_str(), "", ""));
    }
    SlotList l = open_slot_list(many, "0.1.0");
    for (int i = 0; i < 13; ++i) { // the first Down lights row 0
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
    CHECK(s.buttons_y + s.button_h < 262.0f); // on screen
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
    CHECK(slot_click_row(l, 1, 1).what == SlotDo::None); // Mine, Newer, Older: by last played
    CHECK(slot_lit(l)->name == "Newer");
    slot_press(l, kSlotDelete);
    slot_point_choice(l, 0);
    CHECK(slot_choose(l, 0).what == SlotDo::Delete);
}

TEST_CASE("With the mouse, a slot lights only when clicked and a button only under the pointer") {
    SlotList l = three();
    // Pointing at nothing, or at a grey button, lights nothing.
    slot_mouse_moved(l, -1);
    CHECK(l.row == -1);
    slot_mouse_moved(l, kSlotPlay);
    CHECK_FALSE(slot_button_lit(l, kSlotPlay));
    // A click lights the slot; the buttons light as the pointer passes over them, and none is
    // lit once it's off them.
    slot_click_row(l, 0, 1);
    REQUIRE(slot_lit(l) != nullptr);
    CHECK(slot_lit(l)->name == "Mine");
    for (int b = 0; b < kSlotButtons; ++b) {
        CHECK_FALSE(slot_button_lit(l, b));
    }
    slot_mouse_moved(l, kSlotRename);
    CHECK(slot_button_lit(l, kSlotRename));
    CHECK_FALSE(slot_button_lit(l, kSlotPlay));
    slot_mouse_moved(l, -1);
    for (int b = 0; b < kSlotButtons; ++b) {
        CHECK_FALSE(slot_button_lit(l, b));
    }
    CHECK(slot_lit(l) != nullptr); // the clicked slot stays lit
}

TEST_CASE("The mouse clears what the keys lit; a key brings the keys' button back") {
    SlotList l = three();
    slot_input(l, MenuInput::Down);
    slot_input(l, MenuInput::Down);
    slot_input(l, MenuInput::Right); // Newer, Rename
    CHECK(slot_button_lit(l, kSlotRename));
    slot_mouse_moved(l, -1);
    CHECK(l.row == -1);
    CHECK(slot_lit(l) == nullptr);
    for (int b = 0; b < kSlotButtons; ++b) {
        CHECK_FALSE(slot_button_lit(l, b));
    }
    // Clicked, then moved over the buttons: the slot stays lit.
    slot_click_row(l, 2, 1);
    slot_mouse_moved(l, kSlotPlay);
    REQUIRE(slot_lit(l) != nullptr);
    CHECK(slot_lit(l)->name == "Older");
    // A key: the keys' lit button again, from the clicked slot.
    slot_input(l, MenuInput::Up);
    CHECK(slot_lit(l)->name == "Newer");
    CHECK(slot_button_lit(l, l.button));
}

TEST_CASE("Enter presses a lit BACK, also on + NEW SLOT") {
    SlotList l = three();
    slot_input(l, MenuInput::Up); // + NEW SLOT
    slot_input(l, MenuInput::Right);
    CHECK(slot_button_lit(l, kSlotBack));
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::Back);
    CHECK(l.mode == SlotMode::Browse); // no name box
    slot_input(l, MenuInput::Left);    // BACK is all there is: it stays
    slot_input(l, MenuInput::Down);
    slot_input(l, MenuInput::Up); // round to + NEW SLOT with BACK still lit
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::Back);
}

TEST_CASE("The mouse taking over clears a BACK the keys lit, so a click then Enter plays") {
    SlotList l = three_mine();
    slot_input(l, MenuInput::Left); // round to BACK
    CHECK(l.button == kSlotBack);
    slot_mouse_moved(l, -1);
    CHECK_FALSE(slot_button_lit(l, kSlotBack));
    slot_click_row(l, 0, 1);
    CHECK(slot_input(l, MenuInput::Select).what == SlotDo::Play);
    // A click with no move before it clears it too.
    SlotList k = three_mine();
    slot_input(k, MenuInput::Left);
    slot_click_row(k, 0, 1);
    CHECK(k.button == kSlotPlay);
}

TEST_CASE("The mouse leaves naming and the dialogs alone") {
    SlotList l = three_mine();
    slot_press(l, kSlotRename);
    REQUIRE(l.mode == SlotMode::Naming);
    slot_mouse_moved(l, kSlotPlay);
    CHECK(slot_click_row(l, 2, 2).what == SlotDo::None);
    CHECK(l.mode == SlotMode::Naming);
    REQUIRE(slot_lit(l) != nullptr);
    CHECK(slot_lit(l)->name == "Mine"); // the rename is still about it
    slot_input(l, MenuInput::Back);
    slot_press(l, kSlotDelete);
    REQUIRE(l.mode == SlotMode::ConfirmDelete);
    slot_mouse_moved(l, -1);
    slot_click_row(l, 1, 1);
    CHECK(l.mode == SlotMode::ConfirmDelete);
    CHECK(slot_choose(l, 0).name == "Mine");
}

TEST_CASE("A double click counts only as two clicks on one row of the list") {
    SlotList l = three();
    // The second press of a double click on the title's button lands on the list: ignored.
    CHECK(slot_click_row(l, 0, 2).what == SlotDo::None);
    CHECK(l.row == -1);
    SlotList n = three();
    CHECK(slot_click_row(n, slot_rows(n) - 1, 2).what == SlotDo::None);
    CHECK(n.mode == SlotMode::Browse); // no new-slot box
    // A click on one row, then a quick one on another, only lights the second.
    CHECK(slot_click_row(l, 1, 1).what == SlotDo::None);
    CHECK(slot_click_row(l, 0, 2).what == SlotDo::None);
    CHECK(slot_lit(l)->name == "Mine");
    // Two on the same row play it.
    CHECK(slot_click_row(l, 0, 2).what == SlotDo::Play);
}

TEST_CASE("A double click plays a slot; a click on + NEW SLOT names a new one") {
    SlotList l = three_mine();
    l.button = kSlotDelete; // whatever the keys had lit, a double click plays
    CHECK(slot_click_row(l, 0, 1).what == SlotDo::None);
    const SlotAction a = slot_click_row(l, 0, 2);
    CHECK(a.what == SlotDo::Play);
    CHECK(a.name == "Mine");
    SlotList n = three();
    CHECK(slot_click_row(n, slot_rows(n) - 1, 1).what == SlotDo::None);
    CHECK(n.mode == SlotMode::Naming);
    CHECK(n.naming == Naming::New);
    // A slot that can't be read isn't played.
    SlotInfo bad = slot("Broken", "", "");
    bad.readable = false;
    SlotList broken = open_slot_list({bad}, "0.1.0");
    slot_click_row(broken, 0, 1);
    CHECK(slot_click_row(broken, 0, 2).what == SlotDo::None);
    CHECK(broken.mode == SlotMode::Browse);
}

TEST_CASE("A slot's name can be highlighted: typing replaces it, Backspace clears it (#456)") {
    SlotList l = open_slot_list({}, "0.1.1");
    slot_select_all(l);
    CHECK_FALSE(l.selected); // nothing is being named
    slot_begin_new(l);
    REQUIRE(l.mode == SlotMode::Naming);
    REQUIRE_FALSE(l.text.empty()); // a suggested name

    slot_select_all(l);
    CHECK(l.selected);
    const std::string kept = l.text;
    slot_type(l, "@#/"); // none of it allowed: the name and its highlight stay
    CHECK(l.text == kept);
    CHECK(l.selected);
    slot_type(l, "Battle of Britain");
    CHECK(l.text == "Battle of Britain");
    CHECK_FALSE(l.selected);
    slot_type(l, " 2"); // on the end again
    CHECK(l.text == "Battle of Britain 2");

    slot_backspace(l);
    CHECK(l.text == "Battle of Britain ");
    slot_select_all(l);
    slot_backspace(l);
    CHECK(l.text.empty());
    CHECK_FALSE(l.selected);
    slot_select_all(l);
    CHECK_FALSE(l.selected); // an empty name has nothing to highlight

    // A paste past the limit keeps what fits; Esc drops the highlight with the name.
    slot_type(l, std::string(40, 'x'));
    CHECK(l.text.size() == kSlotNameMax);
    slot_select_all(l);
    (void)slot_input(l, MenuInput::Back);
    CHECK_FALSE(l.selected);
    CHECK(l.mode == SlotMode::Browse);
}
