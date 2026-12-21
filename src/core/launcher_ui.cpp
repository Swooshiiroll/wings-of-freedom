#include "core/launcher_ui.hpp"

#include <algorithm>
#include <array>
#include <utility>

#include "core/notes_text.hpp"

namespace wof {
namespace {

constexpr int kWheelLines = 3; // notes lines a wheel notch scrolls

int clamp_int(int v, int lo, int hi) noexcept {
    return std::max(lo, std::min(v, hi));
}

bool inside(float x, float y, float bx, float by, float bw, float bh) noexcept {
    return x >= bx && x < bx + bw && y >= by && y < by + bh;
}

int row_count(const LauncherScreen& s) noexcept {
    return static_cast<int>(s.rows.size());
}
int backup_count(const LauncherScreen& s) noexcept {
    return static_cast<int>(s.backups.size());
}

void keep_row_shown(LauncherScreen& s, const LauncherLayout& l) noexcept {
    const int n = row_count(s);
    s.row = clamp_int(s.row, 0, std::max(0, n - 1));
    if (s.row < s.top) {
        s.top = s.row;
    }
    if (s.row >= s.top + l.rows) {
        s.top = s.row - l.rows + 1;
    }
    s.top = clamp_int(s.top, 0, std::max(0, n - l.rows));
}

void keep_backup_shown(LauncherScreen& s, const LauncherLayout& l) noexcept {
    const int n = backup_count(s);
    s.backup_row = clamp_int(s.backup_row, 0, std::max(0, n - 1));
    if (s.backup_row < s.backup_top) {
        s.backup_top = s.backup_row;
    }
    if (s.backup_row >= s.backup_top + l.backup_rows) {
        s.backup_top = s.backup_row - l.backup_rows + 1;
    }
    s.backup_top = clamp_int(s.backup_top, 0, std::max(0, n - l.backup_rows));
}

int notes_most(const LauncherScreen& s, const LauncherLayout& l) noexcept {
    return std::max(0, static_cast<int>(s.notes.size()) - l.lines);
}

void scroll_notes(LauncherScreen& s, const LauncherLayout& l, int by) noexcept {
    s.notes_top = clamp_int(s.notes_top + by, 0, notes_most(s, l));
}

// The next enabled button from `from`, going `step`; `from` if there's none.
int next_button(const LauncherScreen& s, int from, int step) noexcept {
    for (int b = from + step; b >= 0 && b < kLauncherButtons; b += step) {
        if (launcher_button_enabled(s, b)) {
            return b;
        }
    }
    return from;
}

// `want` if it's enabled, else the nearest enabled one from Play leftwards (Saves always is).
int pick_button(const LauncherScreen& s, int want) noexcept {
    if (launcher_button_enabled(s, want)) {
        return want;
    }
    for (int b = kLauncherButtons - 1; b >= 0; --b) {
        if (launcher_button_enabled(s, b)) {
            return b;
        }
    }
    return kLauncherSaves;
}

void focus_buttons(LauncherScreen& s, int want) noexcept {
    s.focus = LauncherFocus::Buttons;
    s.button = pick_button(s, want);
}

// Tab's order: the banner (when shown), the list, the type boxes under it, the notes, the
// buttons.
void cycle_focus(LauncherScreen& s, int step) noexcept {
    constexpr std::array<LauncherFocus, 5> kOrder = {LauncherFocus::Banner, LauncherFocus::List,
                                                     LauncherFocus::Types, LauncherFocus::Notes,
                                                     LauncherFocus::Buttons};
    constexpr int kCount = static_cast<int>(kOrder.size());
    int at = 0;
    for (int i = 0; i < kCount; ++i) {
        if (kOrder[static_cast<std::size_t>(i)] == s.focus) {
            at = i;
        }
    }
    for (int k = 0; k < kCount; ++k) {
        at = (at + step + kCount) % kCount;
        const LauncherFocus f = kOrder[static_cast<std::size_t>(at)];
        if (f != LauncherFocus::Banner || launcher_banner_shown(s)) {
            if (f == LauncherFocus::Buttons) {
                focus_buttons(s, s.button);
            } else {
                s.focus = f;
            }
            return;
        }
    }
}

// Ticks or unticks a type box (#386): the front end keeps it in launcher.txt and lists again.
LauncherAction toggle_type(LauncherScreen& s, int box) noexcept {
    switch (kTypeOfBox[static_cast<std::size_t>(clamp_int(box, 0, kTypeBoxes - 1))]) {
    case ReleaseType::Stable:
        s.shown.stable = !s.shown.stable;
        break;
    case ReleaseType::Fix:
        s.shown.fix = !s.shown.fix;
        break;
    case ReleaseType::Test:
        s.shown.test = !s.shown.test;
        break;
    }
    return {LauncherDo::ToggleTypes, {}, false};
}

LauncherAction press(LauncherScreen& s, int button) {
    if (!launcher_button_enabled(s, button)) {
        return {};
    }
    s.focus = LauncherFocus::Buttons;
    s.button = button;
    const LauncherRow* lit = launcher_lit(s);
    switch (button) {
    case kLauncherInstall:
        return {LauncherDo::Install, lit->tag, false};
    case kLauncherDelete:
        s.mode = LauncherMode::ConfirmDelete;
        s.message = lit->tag;
        s.choice = 1; // Cancel
        return {};
    case kLauncherSaves:
        return {LauncherDo::OpenSaves, {}, false};
    case kLauncherPlay: {
        if (launcher_play_installs(s)) {
            return {LauncherDo::Install, lit->tag, false}; // reads INSTALL (#412)
        }
        s.last_played = s.play;
        LauncherAction a{LauncherDo::Play, s.play, false};
        launcher_refresh(s);
        return a;
    }
    default:
        return {};
    }
}

LauncherAction banner_press(LauncherScreen& s, int which) {
    if (!launcher_banner_shown(s)) {
        return {};
    }
    if (which == 0) {
        s.banner_button = 0;
        return s.online ? LauncherAction{LauncherDo::Install, s.update, true} : LauncherAction{};
    }
    s.not_now = true;
    s.focus = LauncherFocus::List;
    return {};
}

bool two_choices(const LauncherScreen& s) noexcept {
    return s.mode == LauncherMode::ConfirmDelete || s.mode == LauncherMode::ConfirmRestore ||
           (s.mode == LauncherMode::Message && s.message_logs);
}

LauncherAction dialog_choose(LauncherScreen& s, int choice) {
    switch (s.mode) {
    case LauncherMode::Busy:
        return {LauncherDo::Cancel, s.message, false};
    case LauncherMode::Message:
        s.mode = LauncherMode::Main;
        return choice == 1 && s.message_logs ? LauncherAction{LauncherDo::OpenLogs, {}, false}
                                             : LauncherAction{};
    case LauncherMode::ConfirmDelete:
        s.mode = LauncherMode::Main;
        return choice == 0 ? LauncherAction{LauncherDo::Delete, s.message, false}
                           : LauncherAction{};
    case LauncherMode::ConfirmRestore: {
        s.mode = LauncherMode::Saves;
        const bool any = !s.backups.empty();
        return choice == 0 && any
                   ? LauncherAction{LauncherDo::Restore,
                                    s.backups[static_cast<std::size_t>(s.backup_row)].name, false}
                   : LauncherAction{};
    }
    case LauncherMode::Main:
    case LauncherMode::Saves:
        return {};
    }
    return {};
}

LauncherAction saves_press(LauncherScreen& s, int button) {
    if (button == kSavesRestore) {
        if (s.backups.empty()) {
            return {};
        }
        s.saves_button = kSavesRestore;
        s.mode = LauncherMode::ConfirmRestore;
        s.choice = 1; // Cancel
        return {};
    }
    s.mode = LauncherMode::Main;
    return {};
}

LauncherAction saves_key(LauncherScreen& s, LauncherKey k, const LauncherLayout& l) {
    switch (k) {
    case LauncherKey::Up:
    case LauncherKey::Down:
        s.backup_row += k == LauncherKey::Up ? -1 : 1;
        keep_backup_shown(s, l);
        return {};
    case LauncherKey::Left:
    case LauncherKey::Right:
    case LauncherKey::Tab:
    case LauncherKey::BackTab:
        s.saves_button =
            s.saves_button == kSavesRestore || s.backups.empty() ? kSavesBack : kSavesRestore;
        return {};
    case LauncherKey::Enter:
        return saves_press(s, s.saves_button);
    case LauncherKey::Back:
        s.mode = LauncherMode::Main;
        return {};
    case LauncherKey::PageUp:
    case LauncherKey::PageDown:
    case LauncherKey::ToggleStable:
    case LauncherKey::ToggleFix:
    case LauncherKey::ToggleTest:
        return {};
    }
    return {};
}

LauncherAction main_key(LauncherScreen& s, LauncherKey k, const LauncherLayout& l) {
    switch (k) {
    case LauncherKey::ToggleStable:
        return toggle_type(s, kTypeStable);
    case LauncherKey::ToggleFix:
        return toggle_type(s, kTypeFix);
    case LauncherKey::ToggleTest:
        return toggle_type(s, kTypeTest);
    case LauncherKey::PageUp:
    case LauncherKey::PageDown:
        scroll_notes(s, l, (k == LauncherKey::PageUp ? -1 : 1) * std::max(1, l.lines - 1));
        return {};
    case LauncherKey::Tab:
    case LauncherKey::BackTab:
        cycle_focus(s, k == LauncherKey::Tab ? 1 : -1);
        return {};
    case LauncherKey::Back:
        return {}; // the main screen has nothing to go back to
    default:
        break;
    }
    const int n = row_count(s);
    switch (s.focus) {
    case LauncherFocus::Banner:
        if (k == LauncherKey::Left || k == LauncherKey::Right) {
            s.banner_button = k == LauncherKey::Left ? 0 : 1;
        } else if (k == LauncherKey::Down) {
            s.focus = LauncherFocus::List;
        } else if (k == LauncherKey::Enter) {
            return banner_press(s, s.banner_button);
        }
        return {};
    case LauncherFocus::List:
        if (k == LauncherKey::Up) {
            if (s.row > 0) {
                launcher_light(s, s.row - 1);
            } else if (launcher_banner_shown(s)) {
                s.focus = LauncherFocus::Banner;
            }
        } else if (k == LauncherKey::Down) {
            if (s.row < n - 1) {
                launcher_light(s, s.row + 1);
            } else {
                s.focus = LauncherFocus::Types; // the type boxes under the list (#386)
            }
        } else if (k == LauncherKey::Right) {
            s.focus = LauncherFocus::Notes;
        } else if (k == LauncherKey::Enter && n > 0) {
            // Choosing a version goes to what's to be done with it: the big button, which
            // launches an installed one and installs one that isn't (#412).
            focus_buttons(s, kLauncherPlay);
        }
        return {};
    case LauncherFocus::Types:
        // The type boxes (#386): Left and Right move between them, Enter ticks the lit one. Up
        // goes back to the list, its lit version unchanged; Down to the buttons.
        if (k == LauncherKey::Left || k == LauncherKey::Right) {
            s.type_box =
                clamp_int(s.type_box + (k == LauncherKey::Left ? -1 : 1), 0, kTypeBoxes - 1);
        } else if (k == LauncherKey::Up) {
            s.focus = LauncherFocus::List;
        } else if (k == LauncherKey::Down) {
            focus_buttons(s, s.button);
        } else if (k == LauncherKey::Enter) {
            return toggle_type(s, s.type_box);
        }
        return {};
    case LauncherFocus::Notes:
        if (k == LauncherKey::Up) {
            scroll_notes(s, l, -1);
        } else if (k == LauncherKey::Down) {
            if (s.notes_top >= notes_most(s, l)) {
                focus_buttons(s, s.button);
            } else {
                scroll_notes(s, l, 1);
            }
        } else if (k == LauncherKey::Left) {
            s.focus = LauncherFocus::List;
        } else if (k == LauncherKey::Enter && launcher_lit(s) != nullptr) {
            return {LauncherDo::OpenNotes, launcher_lit(s)->tag, false};
        }
        return {};
    case LauncherFocus::Buttons:
        if (k == LauncherKey::Left || k == LauncherKey::Right) {
            s.button = next_button(s, s.button, k == LauncherKey::Left ? -1 : 1);
        } else if (k == LauncherKey::Up) {
            s.focus = LauncherFocus::Types;
        } else if (k == LauncherKey::Enter) {
            return press(s, s.button);
        }
        return {};
    }
    return {};
}

// What's under a view position.
enum class Spot : std::uint8_t { None, Banner, Row, Check, Notes, Link, Button, Choice, Backup };
struct Hit {
    Spot spot = Spot::None;
    int index = 0;
};

Hit hit(const LauncherScreen& s, const LauncherLayout& l, float x, float y) noexcept {
    const auto w = static_cast<float>(s.view_w);
    switch (s.mode) {
    case LauncherMode::Busy:
    case LauncherMode::Message:
    case LauncherMode::ConfirmDelete:
    case LauncherMode::ConfirmRestore:
        if (two_choices(s)) {
            if (inside(x, y, l.choice_x0, l.choice_y, l.choice_w, l.choice_h)) {
                return {Spot::Choice, 0};
            }
            if (inside(x, y, l.choice_x1, l.choice_y, l.choice_w, l.choice_h)) {
                return {Spot::Choice, 1};
            }
        } else if (inside(x, y, l.choice_mid, l.choice_y, l.choice_w, l.choice_h)) {
            return {Spot::Choice, 0};
        }
        return {};
    case LauncherMode::Saves: {
        for (int b = 0; b < 2; ++b) {
            const float bx = l.margin + static_cast<float>(b) * (l.button_w + l.button_gap);
            if (inside(x, y, bx, l.buttons_y, l.button_w, l.button_h)) {
                return {Spot::Button, b};
            }
        }
        const float top = l.rows_y - 2.0f;
        if (inside(x, y, l.margin, top, w - 2.0f * l.margin,
                   static_cast<float>(l.backup_rows) * l.row_h)) {
            const int i = s.backup_top + static_cast<int>((y - top) / l.row_h);
            return i < backup_count(s) ? Hit{Spot::Backup, i} : Hit{};
        }
        return {};
    }
    case LauncherMode::Main:
        break;
    }
    if (launcher_banner_shown(s)) {
        const float right = w - l.margin - 2.0f;
        const float by = l.banner_y + 2.0f;
        const float bh = l.banner_h - 4.0f;
        if (inside(x, y, right - l.banner_button_w, by, l.banner_button_w, bh)) {
            return {Spot::Banner, 1};
        }
        if (inside(x, y, right - 2.0f * l.banner_button_w - 4.0f, by, l.banner_button_w, bh)) {
            return {Spot::Banner, 0};
        }
    }
    const float top = l.rows_y - 2.0f;
    if (inside(x, y, l.list_x, top, l.list_w, static_cast<float>(l.rows) * l.row_h)) {
        const int i = s.top + static_cast<int>((y - top) / l.row_h);
        return i < row_count(s) ? Hit{Spot::Row, i} : Hit{};
    }
    // The type boxes and their words (#386).
    for (int b = 0; b < kTypeBoxes; ++b) {
        const auto i = static_cast<std::size_t>(b);
        if (inside(x, y, l.type_x[i], l.check_y - 2.0f, l.type_w[i], 12.0f)) {
            return {Spot::Check, b};
        }
    }
    if (launcher_lit(s) != nullptr && inside(x, y, l.notes_x, l.link_y - 3.0f, l.notes_w, 14.0f)) {
        return {Spot::Link, 0};
    }
    if (inside(x, y, l.notes_x, l.panel_y, l.notes_w, l.panel_h)) {
        return {Spot::Notes, 0};
    }
    for (int b = 0; b < kLauncherPlay; ++b) {
        const float bx = l.margin + static_cast<float>(b) * (l.button_w + l.button_gap);
        if (inside(x, y, bx, l.buttons_y, l.button_w, l.button_h)) {
            return {Spot::Button, b};
        }
    }
    if (inside(x, y, w - l.margin - l.play_w, l.buttons_y, l.play_w, l.button_h)) {
        return {Spot::Button, kLauncherPlay};
    }
    return {};
}

} // namespace

LauncherLayout launcher_layout(int view_w, int view_h) noexcept {
    LauncherLayout l;
    const auto w = static_cast<float>(view_w);
    const auto h = static_cast<float>(view_h);
    l.buttons_y = h - 28.0f;
    l.panel_h = l.buttons_y - 6.0f - l.panel_y;
    l.rows_y = l.panel_y + 18.0f;
    l.check_y = l.panel_y + l.panel_h - 14.0f;
    // The type boxes, side by side: `[x] STABLE  [ ] FIX  [ ] TEST` (#386).
    float type_left = l.list_x + 6.0f;
    for (int b = 0; b < kTypeBoxes; ++b) {
        const auto i = static_cast<std::size_t>(b);
        const std::string_view word = release_type_name(kTypeOfBox[i]);
        l.type_x[i] = type_left;
        l.type_w[i] = 14.0f + 8.0f * static_cast<float>(word.size());
        type_left += l.type_w[i] + 12.0f;
    }
    l.rows = std::max(1, static_cast<int>((l.check_y - 4.0f - l.rows_y) / l.row_h));
    l.notes_x = l.list_x + l.list_w + 8.0f;
    l.notes_w = w - l.margin - l.notes_x;
    l.notes_y = l.panel_y + 32.0f;
    l.link_y = l.panel_y + l.panel_h - 13.0f;
    l.lines = std::max(1, static_cast<int>((l.link_y - 4.0f - l.notes_y) / l.line_h));
    // A little room on the right for the scroll bar.
    l.chars = std::max(1, static_cast<int>((l.notes_w - 20.0f) / 8.0f));
    l.backup_rows =
        std::max(1, static_cast<int>((l.panel_y + l.panel_h - 16.0f - l.rows_y) / l.row_h));
    l.box_x = static_cast<float>(static_cast<int>((w - l.box_w) / 2.0f));
    l.box_y = static_cast<float>(static_cast<int>((h - l.box_h) / 2.0f));
    l.choice_y = l.box_y + l.box_h - l.choice_h - 8.0f;
    l.choice_x0 = static_cast<float>(static_cast<int>(w / 2.0f)) - l.choice_w - 4.0f;
    l.choice_x1 = static_cast<float>(static_cast<int>(w / 2.0f)) + 4.0f;
    l.choice_mid = static_cast<float>(static_cast<int>((w - l.choice_w) / 2.0f));
    return l;
}

ViewFit launcher_view_fit(int out_w, int out_h, int step) noexcept {
    const int w = std::max(1, out_w);
    const int h = std::max(1, out_h);
    const int aim = std::max(1, std::min(w / kLauncherAimW, h / kLauncherAimH));
    const int most = std::max(1, std::min(w / kBaseViewW, h / kBaseViewH));
    const int scale = std::clamp(aim + step, 1, most);
    return {scale, (w + scale - 1) / scale, (h + scale - 1) / scale};
}

int launcher_text_step(int out_w, int out_h, int step, int by) noexcept {
    const int aim = launcher_view_fit(out_w, out_h, 0).scale;
    const int now = launcher_view_fit(out_w, out_h, step).scale;
    const int next = launcher_view_fit(out_w, out_h, now - aim + by).scale;
    return next - aim;
}

void launcher_fit(LauncherScreen& s, int view_w, int view_h) {
    s.view_w = view_w;
    s.view_h = view_h;
    launcher_refresh(s);
    keep_backup_shown(s, launcher_layout(view_w, view_h));
}

void launcher_set_rows(LauncherScreen& s, std::vector<LauncherRow> rows, std::string_view keep) {
    s.rows = std::move(rows);
    const auto find = [&](std::string_view tag) {
        for (int i = 0; i < row_count(s); ++i) {
            if (!tag.empty() && s.rows[static_cast<std::size_t>(i)].tag == tag) {
                return i;
            }
        }
        return -1;
    };
    int row = find(keep);
    if (row < 0) {
        row = find(s.last_played);
    }
    s.row = std::max(row, 0);
    s.notes_top = 0;
    launcher_refresh(s);
}

void launcher_light(LauncherScreen& s, int row) {
    s.row = row;
    s.notes_top = 0;
    launcher_refresh(s);
}

void launcher_refresh(LauncherScreen& s) {
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    keep_row_shown(s, l);
    const LauncherRow* lit = launcher_lit(s);
    s.released = lit != nullptr ? lit->released : std::string{};
    s.remark = lit != nullptr ? lit->remark : std::string{};
    s.notes.clear();
    if (lit != nullptr) {
        s.notes = notes_lines(change_log(lit->notes), l.chars);
        if (s.notes.empty()) {
            s.notes.emplace_back("NO NOTES FOR THIS VERSION.");
        }
    }
    scroll_notes(s, l, 0);

    // Play: the lit version if it's installed; else the last played; else the newest installed.
    s.play.clear();
    if (lit != nullptr && lit->installed) {
        s.play = lit->tag;
    } else {
        for (const LauncherRow& r : s.rows) {
            if (r.installed && r.tag == s.last_played) {
                s.play = r.tag;
            }
        }
        for (const LauncherRow& r : s.rows) {
            if (r.installed && s.play.empty()) {
                s.play = r.tag;
            }
        }
    }
    if (s.focus == LauncherFocus::Banner && !launcher_banner_shown(s)) {
        s.focus = LauncherFocus::List;
    }
    if (s.focus == LauncherFocus::Buttons) {
        s.button = pick_button(s, s.button);
    }
}

const LauncherRow* launcher_lit(const LauncherScreen& s) noexcept {
    return s.row >= 0 && s.row < row_count(s) ? &s.rows[static_cast<std::size_t>(s.row)] : nullptr;
}

bool launcher_button_enabled(const LauncherScreen& s, int button) noexcept {
    const LauncherRow* lit = launcher_lit(s);
    switch (button) {
    case kLauncherInstall:
        return lit != nullptr && !lit->installed && lit->installable && s.online;
    case kLauncherDelete:
        return lit != nullptr && lit->installed;
    case kLauncherSaves:
        return true;
    case kLauncherPlay:
        return launcher_play_installs(s) ? launcher_button_enabled(s, kLauncherInstall)
                                         : !s.play.empty();
    default:
        return false;
    }
}

bool launcher_play_installs(const LauncherScreen& s) noexcept {
    const LauncherRow* lit = launcher_lit(s);
    return lit != nullptr && !lit->installed;
}

bool launcher_banner_shown(const LauncherScreen& s) noexcept {
    return !s.update.empty() && !s.not_now;
}

void launcher_busy(LauncherScreen& s, std::string tag, std::string title) {
    s.mode = LauncherMode::Busy;
    s.busy_title = title.empty() ? "INSTALLING " + tag : std::move(title);
    s.message = std::move(tag);
    s.busy_progress = 0.0f;
    s.busy_detail = "STARTING";
    s.choice = 0;
}

void launcher_progress(LauncherScreen& s, float done, std::string detail) {
    s.busy_progress = std::max(0.0f, std::min(done, 1.0f));
    s.busy_detail = std::move(detail);
}

void launcher_done(LauncherScreen& s) {
    if (s.mode == LauncherMode::Busy) {
        s.mode = LauncherMode::Main;
    }
}

void launcher_message(LauncherScreen& s, std::string text, bool logs) {
    s.mode = LauncherMode::Message;
    s.message = std::move(text);
    s.message_logs = logs;
    s.choice = 0;
}

void launcher_open_saves(LauncherScreen& s, std::vector<BackupRow> backups) {
    const std::string lit = s.backup_row < backup_count(s)
                                ? s.backups[static_cast<std::size_t>(s.backup_row)].name
                                : std::string{};
    s.backups = std::move(backups);
    s.backup_row = 0;
    for (int i = 0; i < backup_count(s); ++i) {
        if (s.backups[static_cast<std::size_t>(i)].name == lit) {
            s.backup_row = i;
        }
    }
    s.mode = LauncherMode::Saves;
    if (s.backups.empty()) {
        s.saves_button = kSavesBack;
    }
    keep_backup_shown(s, launcher_layout(s.view_w, s.view_h));
}

LauncherAction launcher_key(LauncherScreen& s, LauncherKey k) {
    s.unlit = false; // a key shows the keys' place again
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    switch (s.mode) {
    case LauncherMode::Busy:
        return k == LauncherKey::Back || k == LauncherKey::Enter ? dialog_choose(s, 0)
                                                                 : LauncherAction{};
    case LauncherMode::Message:
    case LauncherMode::ConfirmDelete:
    case LauncherMode::ConfirmRestore:
        if ((k == LauncherKey::Left || k == LauncherKey::Right || k == LauncherKey::Tab ||
             k == LauncherKey::BackTab) &&
            two_choices(s)) {
            s.choice = k == LauncherKey::Left ? 0 : k == LauncherKey::Right ? 1 : 1 - s.choice;
        } else if (k == LauncherKey::Enter) {
            return dialog_choose(s, s.choice);
        } else if (k == LauncherKey::Back) {
            return dialog_choose(s, s.mode == LauncherMode::Message ? 0 : 1); // OK, or Cancel
        }
        return {};
    case LauncherMode::Saves:
        return saves_key(s, k, l);
    case LauncherMode::Main:
        return main_key(s, k, l);
    }
    return {};
}

void launcher_point(LauncherScreen& s, float x, float y) {
    const Hit h = hit(s, launcher_layout(s.view_w, s.view_h), x, y);
    // Off every button, or over a greyed-out one: none is lit until it's over one again (#278).
    s.unlit = true;
    if (h.spot == Spot::Choice) {
        s.choice = h.index;
        s.unlit = false;
    } else if (h.spot == Spot::Banner) {
        s.focus = LauncherFocus::Banner;
        s.banner_button = h.index;
        s.unlit = false;
    } else if (h.spot == Spot::Button && s.mode == LauncherMode::Saves) {
        if (h.index != kSavesRestore || !s.backups.empty()) {
            s.saves_button = h.index;
            s.unlit = false;
        }
    } else if (h.spot == Spot::Button && launcher_button_enabled(s, h.index)) {
        s.focus = LauncherFocus::Buttons;
        s.button = h.index;
        s.unlit = false;
    } else if (h.spot == Spot::Check) {
        s.focus = LauncherFocus::Types; // a type box lights like a button (#386)
        s.type_box = h.index;
        s.unlit = false;
    }
}

LauncherAction launcher_click(LauncherScreen& s, float x, float y, bool double_click) {
    const Hit h = hit(s, launcher_layout(s.view_w, s.view_h), x, y);
    switch (h.spot) {
    case Spot::None:
        return {};
    case Spot::Choice:
        return dialog_choose(s, h.index);
    case Spot::Banner:
        return banner_press(s, h.index);
    case Spot::Row:
        s.focus = LauncherFocus::List;
        if (h.index != s.row) {
            launcher_light(s, h.index);
        }
        if (double_click && launcher_lit(s)->installed) {
            return press(s, kLauncherPlay);
        }
        return {};
    case Spot::Check:
        s.focus = LauncherFocus::Types;
        s.type_box = h.index;
        return toggle_type(s, h.index);
    case Spot::Notes:
        s.focus = LauncherFocus::Notes;
        return {};
    case Spot::Link:
        return {LauncherDo::OpenNotes, launcher_lit(s)->tag, false};
    case Spot::Button:
        return s.mode == LauncherMode::Saves ? saves_press(s, h.index) : press(s, h.index);
    case Spot::Backup:
        s.backup_row = h.index;
        return {};
    }
    return {};
}

void launcher_wheel(LauncherScreen& s, float x, float y, int notches) {
    const LauncherLayout l = launcher_layout(s.view_w, s.view_h);
    if (s.mode == LauncherMode::Saves) {
        s.backup_top =
            clamp_int(s.backup_top - notches, 0, std::max(0, backup_count(s) - l.backup_rows));
        return;
    }
    if (s.mode != LauncherMode::Main) {
        return;
    }
    if (inside(x, y, l.notes_x, l.panel_y, l.notes_w, l.panel_h)) {
        scroll_notes(s, l, -notches * kWheelLines);
    } else if (inside(x, y, l.list_x, l.panel_y, l.list_w, l.panel_h)) {
        s.top = clamp_int(s.top - notches, 0, std::max(0, row_count(s) - l.rows));
    }
}

} // namespace wof
