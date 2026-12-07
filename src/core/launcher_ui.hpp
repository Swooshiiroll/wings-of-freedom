#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace wof {

// The launcher's main screen (design/launcher.md, Look and window): what it shows and where. No
// SDL and no files; the launcher's front end (src/launcher) draws it.

// A row of the version list.
struct LauncherRow {
    std::string tag;        // "v0.1.0-pre.81"
    bool test = false;      // a test build: marked TEST
    bool installed = false; // marked with a tick
    bool fresh = false;     // newer than anything installed: marked NEW
};

// Where the keys are: the update banner, the version list, the notes, or the buttons.
enum class LauncherFocus : std::uint8_t { Banner, List, Notes, Buttons };

// The buttons along the bottom; Play is on the right.
enum LauncherButton : int {
    kLauncherInstall,
    kLauncherDelete,
    kLauncherSaves,
    kLauncherPlay,
    kLauncherButtons
};

struct LauncherScreen {
    std::string launcher_version; // "1.0.0"
    std::vector<LauncherRow> rows;
    int row = 0; // the lit row
    int top = 0; // the first row shown
    bool show_test = false;
    std::string update;    // the update banner's version ("v0.1.0-pre.82"); empty: no banner
    int banner_button = 0; // 0 Install, 1 Not now
    std::string play;      // the version Play starts (the last played)
    std::string released;  // the lit version's release date
    std::vector<std::string> notes; // its notes, wrapped to the panel
    int notes_top = 0;              // the first line shown
    LauncherFocus focus = LauncherFocus::List;
    int button = kLauncherPlay;
    std::string line; // a line where the banner goes when there's none (offline, no builds yet)
};

// Where things are, in view pixels. The view is 480 x 270 or larger (core/view.hpp): the panels
// grow with it, the header and buttons keep their size.
struct LauncherLayout {
    float margin = 8.0f;
    float banner_y = 28.0f;
    float banner_h = 18.0f;
    float banner_button_w = 64.0f;
    float panel_y = 52.0f;
    float panel_h = 0.0f;
    float list_x = 8.0f;
    float list_w = 200.0f;
    float rows_y = 0.0f;
    float row_h = 12.0f;
    int rows = 0;         // how many fit
    float check_y = 0.0f; // the Show test builds box
    float notes_x = 0.0f;
    float notes_w = 0.0f;
    float notes_y = 0.0f; // the first line of the notes themselves
    float line_h = 10.0f;
    int lines = 0; // notes lines that fit
    int chars = 0; // characters a notes line holds
    float buttons_y = 0.0f;
    float button_h = 18.0f;
    float button_w = 64.0f;
    float button_gap = 6.0f;
    float play_w = 160.0f;
};
[[nodiscard]] LauncherLayout launcher_layout(int view_w, int view_h) noexcept;

} // namespace wof
