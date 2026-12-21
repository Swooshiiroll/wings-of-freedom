#include <doctest/doctest.h>

#include <string>
#include <utility>
#include <vector>

#include "core/launcher_ui.hpp"

using namespace wof;

namespace {

LauncherRow row(const char* tag, bool installed, bool installable = true) {
    LauncherRow r;
    r.tag = tag;
    r.type = ReleaseType::Test;
    r.installed = installed;
    r.installable = installable;
    r.released = "2026-12-07";
    r.notes = std::string("Notes of ") + tag + ".";
    return r;
}

// pre.82 new and not installed, pre.81 and pre.80 installed, pre.79 not installed.
LauncherScreen screen(const char* last_played = "v0.1.0-pre.80") {
    LauncherScreen s;
    s.online = true;
    s.last_played = last_played;
    launcher_set_rows(s,
                      {row("v0.1.0-pre.82", false), row("v0.1.0-pre.81", true),
                       row("v0.1.0-pre.80", true), row("v0.1.0-pre.79", false)},
                      {});
    return s;
}

// The middle of a button, a row, a dialog's choice.
struct Point {
    float x;
    float y;
};
Point button_at(const LauncherScreen& s, int b) {
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    if (b == kLauncherPlay) {
        return {static_cast<float>(s.view_w) - l.margin - l.play_w / 2.0f,
                l.buttons_y + l.button_h / 2.0f};
    }
    return {l.margin + static_cast<float>(b) * (l.button_w + l.button_gap) + l.button_w / 2.0f,
            l.buttons_y + l.button_h / 2.0f};
}
Point row_at(const LauncherScreen& s, int shown) {
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    return {l.list_x + 20.0f, l.rows_y + static_cast<float>(shown) * l.row_h + 3.0f};
}

} // namespace

TEST_CASE("The launcher opens on the last played version, and Play starts it") {
    const LauncherScreen s = screen();
    CHECK(s.row == 2);
    CHECK(s.play == "v0.1.0-pre.80");
    CHECK(s.released == "2026-12-07");
    CHECK(s.notes == std::vector<std::string>{"Notes of v0.1.0-pre.80."});

    // Gone or never played: the first row; Play falls back to the newest installed version.
    const LauncherScreen fresh = screen("");
    CHECK(fresh.row == 0);
    CHECK(fresh.play == "v0.1.0-pre.81");

    LauncherScreen none;
    launcher_set_rows(none, {row("v0.1.0-pre.82", false)}, {});
    CHECK(none.play.empty());
    CHECK_FALSE(launcher_button_enabled(none, kLauncherPlay));
    CHECK(none.notes == std::vector<std::string>{"Notes of v0.1.0-pre.82."});
}

TEST_CASE("Play follows the lit version when it's installed, else stays on the last played") {
    LauncherScreen s = screen();
    launcher_light(s, 1);
    CHECK(s.play == "v0.1.0-pre.81");
    launcher_light(s, 3); // not installed
    CHECK(s.play == "v0.1.0-pre.80");
    CHECK(launcher_button_enabled(s, kLauncherInstall));
    CHECK_FALSE(launcher_button_enabled(s, kLauncherDelete));

    launcher_light(s, 1);
    s.focus = LauncherFocus::Buttons;
    s.button = kLauncherPlay;
    const LauncherAction a = launcher_key(s, LauncherKey::Enter);
    CHECK(a.what == LauncherDo::Play);
    CHECK(a.tag == "v0.1.0-pre.81");
    CHECK(s.last_played == "v0.1.0-pre.81");
}

TEST_CASE("With an uninstalled version lit, the big button reads INSTALL and installs it (#412)") {
    LauncherScreen s = screen();
    CHECK_FALSE(launcher_play_installs(s)); // pre.80, installed: LAUNCH
    launcher_light(s, 0);                   // pre.82, not installed
    CHECK(launcher_play_installs(s));
    CHECK(launcher_button_enabled(s, kLauncherPlay));

    s.focus = LauncherFocus::Buttons;
    s.button = kLauncherPlay;
    const LauncherAction a = launcher_key(s, LauncherKey::Enter);
    CHECK(a.what == LauncherDo::Install);
    CHECK(a.tag == "v0.1.0-pre.82");
    CHECK_FALSE(a.banner);
    CHECK(s.last_played == "v0.1.0-pre.80"); // installing isn't playing

    // The mouse too.
    const Point p = button_at(s, kLauncherPlay);
    const LauncherAction clicked = launcher_click(s, p.x, p.y, false);
    CHECK(clicked.what == LauncherDo::Install);
    CHECK(clicked.tag == "v0.1.0-pre.82");

    // Enter on an uninstalled version goes to the big button, as on an installed one.
    s.focus = LauncherFocus::List;
    launcher_key(s, LauncherKey::Enter);
    CHECK(s.focus == LauncherFocus::Buttons);
    CHECK(s.button == kLauncherPlay);

    // Can't install (offline, or no download for this computer): greyed, never the last played.
    s.online = false;
    CHECK(launcher_play_installs(s));
    CHECK_FALSE(launcher_button_enabled(s, kLauncherPlay));
    CHECK(launcher_click(s, p.x, p.y, false).what == LauncherDo::None);
    s.online = true;
    std::vector<LauncherRow> rows = s.rows;
    rows[0].installable = false;
    launcher_set_rows(s, rows, "v0.1.0-pre.82");
    CHECK(launcher_play_installs(s));
    CHECK_FALSE(launcher_button_enabled(s, kLauncherPlay));

    // Installed now: LAUNCH again, and it plays it.
    rows[0].installable = true;
    rows[0].installed = true;
    launcher_set_rows(s, rows, "v0.1.0-pre.82");
    CHECK_FALSE(launcher_play_installs(s));
    CHECK(s.play == "v0.1.0-pre.82");
    s.focus = LauncherFocus::Buttons;
    s.button = kLauncherPlay;
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::Play);

    LauncherScreen empty; // no versions at all: LAUNCH, greyed
    CHECK_FALSE(launcher_play_installs(empty));
    CHECK_FALSE(launcher_button_enabled(empty, kLauncherPlay));
}

TEST_CASE("Arrows walk the list, the type boxes, then the buttons; Enter on a version goes to its "
          "button") {
    LauncherScreen s = screen();
    s.update = "v0.1.0-pre.82";
    launcher_light(s, 0);
    CHECK(launcher_key(s, LauncherKey::Up).what == LauncherDo::None);
    CHECK(s.focus == LauncherFocus::Banner); // above the first row
    launcher_key(s, LauncherKey::Down);
    CHECK(s.focus == LauncherFocus::List);
    launcher_key(s, LauncherKey::Down);
    launcher_key(s, LauncherKey::Down);
    launcher_key(s, LauncherKey::Down);
    CHECK(s.row == 3);
    launcher_key(s, LauncherKey::Down); // past the last row: the type boxes (#386)
    CHECK(s.focus == LauncherFocus::Types);
    launcher_key(s, LauncherKey::Down);
    CHECK(s.focus == LauncherFocus::Buttons);
    CHECK(s.button == kLauncherPlay);
    launcher_key(s, LauncherKey::Left); // Delete is off (pre.79 isn't installed): skipped
    CHECK(s.button == kLauncherSaves);
    launcher_key(s, LauncherKey::Left);
    CHECK(s.button == kLauncherInstall);
    const LauncherAction a = launcher_key(s, LauncherKey::Enter);
    CHECK(a.what == LauncherDo::Install);
    CHECK(a.tag == "v0.1.0-pre.79");
    CHECK_FALSE(a.banner);

    launcher_key(s, LauncherKey::Up);
    CHECK(s.focus == LauncherFocus::Types);
    launcher_key(s, LauncherKey::Up);
    CHECK(s.focus == LauncherFocus::List);
    launcher_light(s, 1);
    launcher_key(s, LauncherKey::Enter);
    CHECK(s.focus == LauncherFocus::Buttons);
    CHECK(s.button == kLauncherPlay);
}

TEST_CASE("Tab goes round the parts, skipping the banner when there's none") {
    LauncherScreen s = screen();
    CHECK(s.focus == LauncherFocus::List);
    launcher_key(s, LauncherKey::Tab);
    CHECK(s.focus == LauncherFocus::Types); // the type boxes under the list (#386)
    launcher_key(s, LauncherKey::Tab);
    CHECK(s.focus == LauncherFocus::Notes);
    launcher_key(s, LauncherKey::Tab);
    CHECK(s.focus == LauncherFocus::Buttons);
    launcher_key(s, LauncherKey::Tab);
    CHECK(s.focus == LauncherFocus::List);
    s.update = "v0.1.0-pre.82";
    launcher_key(s, LauncherKey::BackTab);
    CHECK(s.focus == LauncherFocus::Banner);
}

TEST_CASE("The banner: Install says it came from the banner; Not now hides it for good") {
    LauncherScreen s = screen();
    s.update = "v0.1.0-pre.82";
    s.focus = LauncherFocus::Banner;
    const LauncherAction a = launcher_key(s, LauncherKey::Enter);
    CHECK(a.what == LauncherDo::Install);
    CHECK(a.tag == "v0.1.0-pre.82");
    CHECK(a.banner);

    s.online = false; // offline: nothing to install from
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::None);
    s.online = true;

    launcher_key(s, LauncherKey::Right);
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::None);
    CHECK_FALSE(launcher_banner_shown(s));
    CHECK(s.focus == LauncherFocus::List);
    s.update = "v0.1.0-pre.83"; // listed again later: still hidden
    CHECK_FALSE(launcher_banner_shown(s));
}

TEST_CASE("S, F and T tick the type boxes; Page Up and Down scroll the notes") {
    LauncherScreen s = screen();
    REQUIRE(s.shown == ShownTypes{true, false, false});
    CHECK(launcher_key(s, LauncherKey::ToggleTest).what == LauncherDo::ToggleTypes);
    CHECK(s.shown == ShownTypes{true, false, true});
    CHECK(launcher_key(s, LauncherKey::ToggleFix).what == LauncherDo::ToggleTypes);
    CHECK(s.shown == ShownTypes{true, true, true});
    CHECK(launcher_key(s, LauncherKey::ToggleStable).what == LauncherDo::ToggleTypes);
    CHECK(s.shown == ShownTypes{false, true, true});
    CHECK(s.focus == LauncherFocus::List); // the keys stay where they were

    std::vector<LauncherRow> rows = s.rows;
    std::string long_notes;
    for (int i = 0; i < 60; ++i) {
        long_notes += "- Line " + std::to_string(i) + "\n";
    }
    rows[2].notes = long_notes;
    launcher_set_rows(s, rows, "v0.1.0-pre.80");
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    REQUIRE(static_cast<int>(s.notes.size()) == 60);
    launcher_key(s, LauncherKey::PageDown);
    CHECK(s.notes_top == l.lines - 1);
    for (int i = 0; i < 20; ++i) {
        launcher_key(s, LauncherKey::PageDown);
    }
    CHECK(s.notes_top == 60 - l.lines); // no further than the last line
    launcher_key(s, LauncherKey::PageUp);
    CHECK(s.notes_top == 60 - l.lines - (l.lines - 1));
    launcher_light(s, 1); // another version: its notes from the top
    CHECK(s.notes_top == 0);
}

TEST_CASE("Delete asks first, Cancel lit; Esc cancels") {
    LauncherScreen s = screen();
    s.focus = LauncherFocus::Buttons;
    s.button = kLauncherDelete;
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::None);
    CHECK(s.mode == LauncherMode::ConfirmDelete);
    CHECK(s.message == "v0.1.0-pre.80");
    CHECK(s.choice == 1);
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::None); // Cancel
    CHECK(s.mode == LauncherMode::Main);

    launcher_key(s, LauncherKey::Enter);
    CHECK(launcher_key(s, LauncherKey::Back).what == LauncherDo::None);
    CHECK(s.mode == LauncherMode::Main);

    launcher_key(s, LauncherKey::Enter);
    launcher_key(s, LauncherKey::Left);
    const LauncherAction a = launcher_key(s, LauncherKey::Enter);
    CHECK(a.what == LauncherDo::Delete);
    CHECK(a.tag == "v0.1.0-pre.80");
}

TEST_CASE("Installing: a bar, Esc cancels; the end goes back to the main screen") {
    LauncherScreen s = screen();
    launcher_busy(s, "v0.1.0-pre.82");
    CHECK(s.mode == LauncherMode::Busy);
    CHECK(s.busy_title == "INSTALLING v0.1.0-pre.82");
    launcher_progress(s, 1.7f, "1.2 OF 1.8 MB");
    CHECK(s.busy_progress == 1.0f);
    CHECK(launcher_key(s, LauncherKey::Down).what == LauncherDo::None);
    CHECK(launcher_key(s, LauncherKey::Back).what == LauncherDo::Cancel);
    launcher_done(s);
    CHECK(s.mode == LauncherMode::Main);

    // The launcher's own update says so instead.
    launcher_busy(s, "", "UPDATING THE LAUNCHER TO 1.0.1");
    CHECK(s.busy_title == "UPDATING THE LAUNCHER TO 1.0.1");
    CHECK(launcher_key(s, LauncherKey::Back).what == LauncherDo::Cancel);
}

TEST_CASE("A message after the game failed offers its logs") {
    LauncherScreen s = screen();
    launcher_message(s, "THE GAME CLOSED UNEXPECTEDLY (CODE 3).", true);
    CHECK(s.choice == 0);
    launcher_key(s, LauncherKey::Right);
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::OpenLogs);
    CHECK(s.mode == LauncherMode::Main);

    launcher_message(s, "NO CURL.");
    launcher_key(s, LauncherKey::Right); // one button only
    CHECK(s.choice == 0);
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::None);
    CHECK(s.mode == LauncherMode::Main);
}

TEST_CASE("The Saves page: Restore asks, then swaps; Esc goes back") {
    LauncherScreen s = screen();
    s.focus = LauncherFocus::Buttons;
    s.button = kLauncherSaves;
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::OpenSaves);
    launcher_open_saves(s, {{"Alpha", "0.1.0-pre.77", "2026-12-07 10:00", true},
                            {"Gone", "0.1.0-pre.76", "2026-12-06 09:00", false}});
    CHECK(s.mode == LauncherMode::Saves);
    launcher_key(s, LauncherKey::Down);
    CHECK(s.backup_row == 1);
    launcher_key(s, LauncherKey::Enter); // Restore
    CHECK(s.mode == LauncherMode::ConfirmRestore);
    CHECK(s.choice == 1);
    CHECK(launcher_key(s, LauncherKey::Back).what == LauncherDo::None);
    CHECK(s.mode == LauncherMode::Saves);
    launcher_key(s, LauncherKey::Enter);
    launcher_key(s, LauncherKey::Left);
    const LauncherAction a = launcher_key(s, LauncherKey::Enter);
    CHECK(a.what == LauncherDo::Restore);
    CHECK(a.tag == "Gone");
    CHECK(s.mode == LauncherMode::Saves);

    // Read again: the lit backup stays lit.
    launcher_open_saves(s, {{"Alpha", "0.1.0-pre.77", "x", true}, {"Gone", "0.1.0", "y", true}});
    CHECK(s.backup_row == 1);
    launcher_key(s, LauncherKey::Back);
    CHECK(s.mode == LauncherMode::Main);

    // No backups: only Back.
    launcher_open_saves(s, {});
    CHECK(s.saves_button == kSavesBack);
    launcher_key(s, LauncherKey::Left);
    CHECK(s.saves_button == kSavesBack);
    launcher_key(s, LauncherKey::Enter);
    CHECK(s.mode == LauncherMode::Main);
}

TEST_CASE("The mouse: a click lights a version, a double click plays it; buttons light") {
    LauncherScreen s = screen();
    Point p = row_at(s, 1);
    CHECK(launcher_click(s, p.x, p.y, false).what == LauncherDo::None);
    CHECK(s.row == 1);
    CHECK(s.focus == LauncherFocus::List);
    const LauncherAction a = launcher_click(s, p.x, p.y, true);
    CHECK(a.what == LauncherDo::Play);
    CHECK(a.tag == "v0.1.0-pre.81");

    p = row_at(s, 0); // not installed: a double click only lights it
    CHECK(launcher_click(s, p.x, p.y, true).what == LauncherDo::None);
    CHECK(s.row == 0);

    p = button_at(s, kLauncherDelete); // off for pre.82
    launcher_point(s, p.x, p.y);
    CHECK(s.focus != LauncherFocus::Buttons);
    CHECK(launcher_click(s, p.x, p.y, false).what == LauncherDo::None);
    p = button_at(s, kLauncherInstall);
    launcher_point(s, p.x, p.y);
    CHECK(s.focus == LauncherFocus::Buttons);
    CHECK(s.button == kLauncherInstall);
    CHECK(launcher_click(s, p.x, p.y, false).what == LauncherDo::Install);

    // A type box, or its word, ticks it (#386).
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    CHECK(launcher_click(s, l.type_x[kTypeTest] + 30.0f, l.check_y + 3.0f, false).what ==
          LauncherDo::ToggleTypes);
    CHECK(s.shown.test);
    CHECK(s.focus == LauncherFocus::Types);
    CHECK(s.type_box == kTypeTest);
    CHECK(launcher_click(s, l.type_x[kTypeFix] + 3.0f, l.check_y + 3.0f, false).what ==
          LauncherDo::ToggleTypes);
    CHECK(s.shown.fix);
    CHECK(launcher_click(s, l.type_x[kTypeStable] + 3.0f, l.check_y + 3.0f, false).what ==
          LauncherDo::ToggleTypes);
    CHECK_FALSE(s.shown.stable);
    // Between the boxes: nothing.
    CHECK(launcher_click(s, l.type_x[kTypeFix] - 6.0f, l.check_y + 3.0f, false).what ==
          LauncherDo::None);
}

TEST_CASE("The type boxes: reached from the list, moved along, ticked with Enter (#386)") {
    LauncherScreen s = screen();
    s.focus = LauncherFocus::List;
    launcher_light(s, 3); // the last row
    launcher_key(s, LauncherKey::Down);
    CHECK(s.focus == LauncherFocus::Types);
    CHECK(s.type_box == kTypeStable);
    launcher_key(s, LauncherKey::Left); // stays on the first
    CHECK(s.type_box == kTypeStable);
    launcher_key(s, LauncherKey::Right);
    CHECK(s.type_box == kTypeFix);
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::ToggleTypes);
    CHECK(s.shown == ShownTypes{true, true, false});
    launcher_key(s, LauncherKey::Right);
    launcher_key(s, LauncherKey::Right); // stays on the last
    CHECK(s.type_box == kTypeTest);
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::ToggleTypes);
    CHECK(s.shown.test);

    // Up goes back to the list, its lit version unchanged; Down to the buttons, and Up from
    // the buttons comes back here.
    launcher_key(s, LauncherKey::Up);
    CHECK(s.focus == LauncherFocus::List);
    CHECK(s.row == 3);
    launcher_key(s, LauncherKey::Down);
    REQUIRE(s.focus == LauncherFocus::Types);
    launcher_key(s, LauncherKey::Down);
    CHECK(s.focus == LauncherFocus::Buttons);
    launcher_key(s, LauncherKey::Up);
    CHECK(s.focus == LauncherFocus::Types);

    // Tab: the list, the boxes, the notes, the buttons.
    s.focus = LauncherFocus::List;
    launcher_key(s, LauncherKey::Tab);
    CHECK(s.focus == LauncherFocus::Types);
    launcher_key(s, LauncherKey::Tab);
    CHECK(s.focus == LauncherFocus::Notes);
    launcher_key(s, LauncherKey::BackTab);
    launcher_key(s, LauncherKey::BackTab);
    CHECK(s.focus == LauncherFocus::List);
}

TEST_CASE("The type boxes fit in the list's width, side by side, at the smallest view") {
    const LauncherLayout l = launcher_layout(480, 270);
    for (int b = 0; b + 1 < kTypeBoxes; ++b) {
        const auto i = static_cast<std::size_t>(b);
        CHECK(l.type_x[i] + l.type_w[i] < l.type_x[i + 1]);
    }
    const auto last = static_cast<std::size_t>(kTypeBoxes - 1);
    // Clear of the list's "V" (8 px at its right, 6 px in).
    CHECK(l.type_x[last] + l.type_w[last] <= l.list_x + l.list_w - 6.0f - 8.0f - 4.0f);
    CHECK(l.type_x[0] == l.list_x + 6.0f);
}

TEST_CASE("The mouse over a type box lights it like a button") {
    LauncherScreen s = screen();
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    launcher_point(s, l.type_x[kTypeFix] + 3.0f, l.check_y + 3.0f);
    CHECK(s.focus == LauncherFocus::Types);
    CHECK(s.type_box == kTypeFix);
    CHECK_FALSE(s.unlit);
    launcher_point(s, 1.0f, 1.0f); // off it
    CHECK(s.unlit);
}

TEST_CASE("A button is lit only while the mouse is over it; a key shows the focus again") {
    LauncherScreen s = screen();
    const int row = s.row;
    Point p = button_at(s, kLauncherPlay);
    launcher_point(s, p.x, p.y);
    CHECK(s.focus == LauncherFocus::Buttons);
    CHECK(s.button == kLauncherPlay);
    CHECK_FALSE(s.unlit);

    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    launcher_point(s, l.notes_x + 20.0f, l.notes_y + 20.0f); // off every button
    CHECK(s.unlit);
    CHECK(s.focus == LauncherFocus::Buttons); // the keys' place is kept, not shown
    CHECK(s.row == row);                      // the lit version is the selection: kept

    p = button_at(s, kLauncherDelete); // greyed out for pre.80? Then it lights nothing either
    launcher_point(s, p.x, p.y);
    CHECK(s.unlit == !launcher_button_enabled(s, kLauncherDelete));

    launcher_point(s, l.notes_x + 20.0f, l.notes_y + 20.0f);
    CHECK(s.unlit);
    launcher_key(s, LauncherKey::Left);
    CHECK_FALSE(s.unlit);
    CHECK(s.focus == LauncherFocus::Buttons);

    // A dialog's buttons, and the banner's, work the same.
    launcher_point(s, l.notes_x + 20.0f, l.notes_y + 20.0f);
    s.button = kLauncherDelete;
    launcher_key(s, LauncherKey::Enter);
    REQUIRE(s.mode == LauncherMode::ConfirmDelete);
    CHECK_FALSE(s.unlit);
    launcher_point(s, l.choice_x1 + 4.0f, l.choice_y + 4.0f);
    CHECK(s.choice == 1);
    CHECK_FALSE(s.unlit);
    launcher_point(s, 2.0f, 2.0f);
    CHECK(s.unlit);
    CHECK(s.choice == 1); // Enter still presses the last one
}

TEST_CASE("The header fits the 32 x 32 icon, and LAUNCH fits its button") {
    for (const auto& [w, h] : {std::pair{480, 270}, std::pair{640, 360}}) {
        const LauncherLayout l = launcher_layout(w, h);
        CHECK(l.icon_y + l.icon_size <= l.banner_y);
        CHECK(l.title_y + 16.0f <= l.icon_y + l.icon_size); // the 2x title beside the icon
        CHECK(l.banner_y + l.banner_h < l.panel_y);
        // The longest label, a margin each side, and clear of SAVES on the left.
        CHECK(static_cast<float>(std::string("LAUNCH v0.1.0-pre.100").size() * 8) + 8.0f <=
              l.play_w);
        CHECK(l.margin + 3.0f * l.button_w + 2.0f * l.button_gap + l.button_gap <=
              static_cast<float>(w) - l.margin - l.play_w);
    }
}

TEST_CASE("The mouse in dialogs presses their choices; the wheel scrolls what it's over") {
    LauncherScreen s = screen();
    s.focus = LauncherFocus::Buttons;
    s.button = kLauncherDelete;
    launcher_key(s, LauncherKey::Enter);
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    const float cy = l.choice_y + 4.0f;
    launcher_point(s, l.choice_x0 + 4.0f, cy);
    CHECK(s.choice == 0);
    CHECK(launcher_click(s, l.choice_x0 + 4.0f, cy, false).what == LauncherDo::Delete);

    launcher_busy(s, "v0.1.0-pre.82");
    CHECK(launcher_click(s, l.choice_x0 + 4.0f, cy, false).what == LauncherDo::None);
    CHECK(launcher_click(s, l.choice_mid + 4.0f, cy, false).what == LauncherDo::Cancel);
    launcher_done(s);

    std::vector<LauncherRow> rows;
    for (int i = 0; i < 40; ++i) {
        rows.push_back(row("v0.1.0-pre.1", false));
    }
    rows[0].notes = std::string(4000, 'x');
    launcher_set_rows(s, rows, {});
    launcher_wheel(s, l.notes_x + 10.0f, l.notes_y + 10.0f, -1);
    CHECK(s.notes_top == 3);
    launcher_wheel(s, l.list_x + 10.0f, l.rows_y + 10.0f, -2);
    CHECK(s.top == 2);
    CHECK(s.row == 0); // the wheel scrolls the list, it doesn't move the lit row
    launcher_wheel(s, l.list_x + 10.0f, l.rows_y + 10.0f, 50);
    CHECK(s.top == 0);
}

TEST_CASE("The layout fits the view: rows above the box, buttons inside, panels growing") {
    for (const auto& [w, h] : {std::pair{480, 270}, std::pair{640, 360}, std::pair{480, 300}}) {
        CAPTURE(w);
        CAPTURE(h);
        const LauncherLayout l = launcher_layout(w, h);
        CHECK(l.rows >= 7);
        CHECK(l.rows_y + static_cast<float>(l.rows) * l.row_h <= l.check_y);
        CHECK(l.buttons_y + l.button_h <= static_cast<float>(h));
        CHECK(l.notes_x + l.notes_w <= static_cast<float>(w) - l.margin);
        CHECK(l.notes_y + static_cast<float>(l.lines) * l.line_h <= l.panel_y + l.panel_h);
        CHECK(l.box_x >= 0.0f);
        CHECK(l.choice_x1 + l.choice_w <= l.box_x + l.box_w);
    }
    CHECK(launcher_layout(640, 360).chars > launcher_layout(480, 270).chars);
}

TEST_CASE("A new view size wraps the notes again") {
    LauncherScreen s = screen();
    std::vector<LauncherRow> rows = s.rows;
    rows[2].notes = std::string(200, 'a') + " b";
    launcher_set_rows(s, rows, {});
    const std::size_t narrow = s.notes.size();
    launcher_fit(s, 960, 540);
    CHECK(s.notes.size() < narrow);
}

TEST_CASE("The text follows the window in whole steps, about 3/4 of the game's") {
    // 1080p: 3x at 640 x 360 (the game is 4x at 480 x 270).
    CHECK(launcher_view_fit(1920, 1080, 0) == ViewFit{3, 640, 360});
    CHECK(launcher_view_fit(2560, 1440, 0) == ViewFit{4, 640, 360});
    CHECK(launcher_view_fit(1280, 800, 0) == ViewFit{2, 640, 400}); // the Steam Deck
    // Apollyon's window, which opened at 5x: now 3x.
    CHECK(launcher_view_fit(2400, 1350, 0).scale == 3);
    // Small windows never go under 1x; the view is the window, rounded up.
    CHECK(launcher_view_fit(600, 300, 0) == ViewFit{1, 600, 300});
    CHECK(launcher_view_fit(0, 0, 0) == ViewFit{1, 1, 1});
}

TEST_CASE("Ctrl + and - step the text, stopping at 1x and at what shows 480 x 270") {
    // 1080p: 3x by default, 4x is the most (480 x 270), 1x the least.
    CHECK(launcher_view_fit(1920, 1080, 1).scale == 4);
    CHECK(launcher_view_fit(1920, 1080, 5).scale == 4);
    CHECK(launcher_view_fit(1920, 1080, -1) == ViewFit{2, 960, 540});
    CHECK(launcher_view_fit(1920, 1080, -9).scale == 1);
    CHECK(launcher_text_step(1920, 1080, 0, 1) == 1);
    CHECK(launcher_text_step(1920, 1080, 1, 1) == 1); // already the most: stays
    CHECK(launcher_text_step(1920, 1080, 0, -1) == -1);
    CHECK(launcher_text_step(1920, 1080, -2, -1) == -2); // already 1x: stays
    // A step remembered past the end counts from what's shown.
    CHECK(launcher_text_step(1920, 1080, 6, -1) == 0);
}

TEST_CASE("The link at the foot of the notes opens the lit version's page") {
    LauncherScreen s = screen();
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    const LauncherAction a = launcher_click(s, l.notes_x + 10.0f, l.link_y + 4.0f, false);
    CHECK(a.what == LauncherDo::OpenNotes);
    CHECK(a.tag == "v0.1.0-pre.80");
    s.focus = LauncherFocus::Notes;
    CHECK(launcher_key(s, LauncherKey::Enter).what == LauncherDo::OpenNotes);
}
