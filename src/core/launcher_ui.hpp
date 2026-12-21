#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/releases.hpp"
#include "core/version.hpp"
#include "core/view.hpp"

namespace wof {

// The launcher's screens (design/launcher.md): the main screen, its dialogs and the Saves page.
// What they show, which part has the keys, and what keys and the mouse do. No SDL and no files:
// the launcher's front end (src/launcher) draws it and does what it asks.

// A row of the version list.
struct LauncherRow {
    std::string tag;                        // "v0.1.0-pre.81"
    ReleaseType type = ReleaseType::Stable; // marked STABLE, FIX or TEST (#386)
    bool installed = false;                 // marked with a tick
    bool fresh = false;                     // marked NEW (VersionEntry::fresh)
    bool installable = false;               // there's a download for this computer
    std::string remark;   // by the notes' heading: "NO LINUX BUILD", "NOT ON GITHUB"
    std::string released; // "2026-12-07"; empty when unknown
    std::string notes;    // the release's notes (Markdown)
};

// A slot backup on the Saves page (design/saves.md, Backups).
struct BackupRow {
    std::string name;    // the slot's
    std::string version; // the backup's stamp: "0.1.0-pre.77"
    std::string saved;   // "2026-12-07 14:32"
    bool slot = true;    // false: the slot itself is gone, and Restore brings it back
};

enum class LauncherMode : std::uint8_t {
    Main,
    ConfirmDelete,  // "Delete v0.1.0? Your saves are kept."
    Busy,           // installing: a bar and Cancel
    Message,        // a message with OK (and Open logs after the game failed)
    Saves,          // the Saves page: the slots' backups
    ConfirmRestore, // "Restore <slot>'s backup?"
};

// Where the keys are on the main screen: the update banner, the version list, the type boxes
// under it (#386), the notes, or the buttons.
enum class LauncherFocus : std::uint8_t { Banner, List, Types, Notes, Buttons };

// The type boxes under the list, left to right (#386): `[x] STABLE  [ ] FIX  [ ] TEST`.
inline constexpr int kTypeStable = 0;
inline constexpr int kTypeFix = 1;
inline constexpr int kTypeTest = 2;
inline constexpr int kTypeBoxes = 3;
inline constexpr std::array<ReleaseType, kTypeBoxes> kTypeOfBox = {
    ReleaseType::Stable, ReleaseType::Fix, ReleaseType::Test};

// The buttons along the bottom; Play is on the right. On the Saves page the first two are
// Restore and Back.
enum LauncherButton : int {
    kLauncherInstall,
    kLauncherDelete,
    kLauncherSaves,
    kLauncherPlay,
    kLauncherButtons
};
inline constexpr int kSavesRestore = 0;
inline constexpr int kSavesBack = 1;

struct LauncherScreen {
    std::string launcher_version; // "1.0.0"
    int view_w = 480;             // the view it's laid out for (launcher_fit)
    int view_h = 270;

    // The version list.
    std::vector<LauncherRow> rows;
    int row = 0;             // the lit row
    int top = 0;             // the first row shown
    ShownTypes shown;        // the type boxes' ticks (#386)
    int type_box = 0;        // the lit box, with the keys on them (kTypeStable...)
    bool online = false;     // the list is GitHub's own, just read: installing is possible
    std::string last_played; // launcher.txt's
    std::string play;        // the version Play starts: the lit one if installed, else the last
                             // played (launcher_refresh). With an uninstalled version lit, Play
                             // installs that one instead (launcher_play_installs, #412).

    // The update banner: the version offered ("v0.1.0-pre.82"); empty: no banner.
    std::string update;
    bool first_install = false; // nothing installed yet: "Install the game"
    bool not_now = false;       // Not now pressed: hidden until the launcher next opens
    int banner_button = 0;      // 0 Install, 1 Not now
    std::string line;           // where the banner goes when there's none (offline, no builds yet)

    // The lit version's notes, wrapped to the panel (launcher_refresh).
    std::string released;
    std::string remark;
    std::vector<std::string> notes;
    int notes_top = 0;

    LauncherFocus focus = LauncherFocus::List;
    int button = kLauncherPlay;
    // The mouse lights only the button it's over (#278): once it moves off every button, none is
    // drawn lit (the bottom buttons, the banner's, a dialog's, the Saves page's) until it's over
    // one again or a key is pressed, which shows the keys' place again. The lit version in the
    // list is the selection, not a button: it stays lit.
    bool unlit = false;

    // Dialogs.
    LauncherMode mode = LauncherMode::Main;
    int choice = 0;             // a dialog's lit button: 0 the first, 1 the second
    std::string message;        // Message's text, ConfirmDelete's and Busy's tag
    bool message_logs = false;  // Message offers Open logs
    std::string busy_title;     // "INSTALLING v0.1.0-pre.82"
    std::string busy_detail;    // "1.2 OF 1.8 MB", "UNPACKING"
    float busy_progress = 0.0f; // 0 to 1

    // The Saves page.
    std::vector<BackupRow> backups;
    int backup_row = 0;
    int backup_top = 0;
    int saves_button = kSavesRestore;
};

// What the front end has to do.
enum class LauncherDo : std::uint8_t {
    None,
    ToggleTypes, // a type box changed (`shown`): keep it in launcher.txt and list again
    Install,     // install `tag` (launcher_busy, then launcher_done)
    Delete,      // delete `tag` (confirmed), then list again
    Play,        // play `tag` (it's now the last played: keep it in launcher.txt)
    OpenSaves,   // read the backups and show the Saves page (launcher_open_saves)
    Restore,     // swap slot `tag` and its backup (confirmed), then read the backups again
    OpenLogs,    // open the logs folder
    OpenNotes,   // open `tag`'s page on GitHub, with its release notes
    Cancel,      // stop the install
};

struct LauncherAction {
    LauncherDo what = LauncherDo::None;
    std::string tag;     // the version, or the slot for Restore
    bool banner = false; // Install from the banner: the version becomes the one Play starts
};

// The keys, as the front end reads them (Tab is forward, BackTab Shift+Tab).
enum class LauncherKey : std::uint8_t {
    Up,
    Down,
    Left,
    Right,
    Tab,
    BackTab,
    Enter,
    Back,
    PageUp,
    PageDown,
    ToggleStable, // S, F and T tick the type boxes (#386)
    ToggleFix,
    ToggleTest,
};

// --- Where things are, in view pixels ----------------------------------------------------------

// The view is 480 x 270 or larger (core/view.hpp): the panels grow with it, the header and
// buttons keep their size.
struct LauncherLayout {
    float margin = 8.0f;
    float icon_y = 4.0f; // the header: the 32 x 32 app icon (#278), the title centred beside it
    float icon_size = 32.0f;
    float title_y = 12.0f;
    float banner_y = 40.0f;
    float banner_h = 18.0f;
    float banner_button_w = 64.0f;
    float panel_y = 64.0f;
    float panel_h = 0.0f;
    float list_x = 8.0f;
    float list_w = 200.0f;
    float rows_y = 0.0f;
    float row_h = 12.0f;
    int rows = 0;         // how many fit
    float check_y = 0.0f; // the type boxes' line (#386)
    // Each type box's left edge, and its width with its word (an 8 px box, 6 px, the word); a
    // click anywhere on that ticks it. 12 px between them, from the list's text edge: 170 px in
    // all, clear of the list's "V" at its right.
    std::array<float, kTypeBoxes> type_x{};
    std::array<float, kTypeBoxes> type_w{};
    float notes_x = 0.0f;
    float notes_w = 0.0f;
    float notes_y = 0.0f; // the first line of the notes themselves
    float line_h = 10.0f;
    int lines = 0;       // notes lines that fit
    float link_y = 0.0f; // the link to the release notes, at the panel's foot
    int chars = 0;       // characters a notes line holds
    float buttons_y = 0.0f;
    float button_h = 18.0f;
    float button_w = 64.0f;
    float button_gap = 6.0f;
    float play_w = 184.0f; // "INSTALL v0.1.0-pre.100" (176 px, #412) with room each side
    int backup_rows = 0;   // Saves page rows that fit (the panel is full width, a note under them)
    float box_x = 0.0f;    // a dialog's box
    float box_y = 0.0f;
    float box_w = 320.0f;
    float box_h = 92.0f;
    float choice_w = 80.0f; // its buttons, near its bottom: one centred, or two side by side
    float choice_h = 16.0f;
    float choice_y = 0.0f;
    float choice_x0 = 0.0f;
    float choice_x1 = 0.0f;
    float choice_mid = 0.0f; // a lone button's x
};
[[nodiscard]] LauncherLayout launcher_layout(int view_w, int view_h) noexcept;

// --- The text size (design/launcher.md, Look and window) -----------------------------------------

// The launcher's text is sized for a 640 x 360 view: about 3/4 of the game's (480 x 270), in the
// same whole steps, so it grows and shrinks with the window and stays pixel-sharp.
inline constexpr int kLauncherAimW = 640;
inline constexpr int kLauncherAimH = 360;

// For a window of out_w x out_h real pixels: the whole scale aimed at above, `step` steps bigger
// (+) or smaller (-) (launcher.txt's text_size), never under 1 nor over the largest that still
// shows 480 x 270; the view is the window divided by it, rounded up. 1080p gives 3x at 640x360,
// 1440p 4x at 640x360, the Steam Deck 2x at 640x400.
[[nodiscard]] ViewFit launcher_view_fit(int out_w, int out_h, int step) noexcept;
// `step` moved by `by` (+1 bigger, -1 smaller) from what this window shows now, so it stops where
// launcher_view_fit stops instead of counting on past the end.
[[nodiscard]] int launcher_text_step(int out_w, int out_h, int step, int by) noexcept;

// --- Setting it up -------------------------------------------------------------------------------

// A new view size: the notes are wrapped again and the scrolls kept in range.
void launcher_fit(LauncherScreen& s, int view_w, int view_h);
// A new list. The row called `keep` stays lit if it's there; otherwise the last played, otherwise
// the first.
void launcher_set_rows(LauncherScreen& s, std::vector<LauncherRow> rows, std::string_view keep);
// Lights a row and shows its notes from the top.
void launcher_light(LauncherScreen& s, int row);
// Works out what follows from the rows and the lit one: the version Play starts, the notes, and
// a focus or button that no longer makes sense moved on.
void launcher_refresh(LauncherScreen& s);

[[nodiscard]] const LauncherRow* launcher_lit(const LauncherScreen& s) noexcept;
[[nodiscard]] bool launcher_button_enabled(const LauncherScreen& s, int button) noexcept;
// The big button reads INSTALL, not LAUNCH (#412): the lit version isn't installed, so pressing
// it installs that version (greyed when Install is), rather than starting the last played.
[[nodiscard]] bool launcher_play_installs(const LauncherScreen& s) noexcept;
[[nodiscard]] bool launcher_banner_shown(const LauncherScreen& s) noexcept;

// An install has started (Busy, with the version's tag), moved on, or finished. `title` is
// what the dialog says: "INSTALLING <tag>" unless another is given (the launcher's own update).
void launcher_busy(LauncherScreen& s, std::string tag, std::string title = {});
void launcher_progress(LauncherScreen& s, float done, std::string detail);
void launcher_done(LauncherScreen& s);
// A message over the main screen (with Open logs if `logs`), dismissed with OK.
void launcher_message(LauncherScreen& s, std::string text, bool logs = false);
// The Saves page, with these backups (in their order). The lit one stays lit when it's still
// there.
void launcher_open_saves(LauncherScreen& s, std::vector<BackupRow> backups);

// --- Input ---------------------------------------------------------------------------------------

LauncherAction launcher_key(LauncherScreen& s, LauncherKey k);

// The mouse, in view pixels. Pointing lights buttons (not rows: they change the notes); a click
// presses what's under it, a double click on an installed version plays it; the wheel scrolls
// what it's over (`notches` up is positive).
void launcher_point(LauncherScreen& s, float x, float y);
LauncherAction launcher_click(LauncherScreen& s, float x, float y, bool double_click);
void launcher_wheel(LauncherScreen& s, float x, float y, int notches);

} // namespace wof
