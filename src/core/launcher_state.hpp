#pragma once

#include <string>
#include <string_view>

#include "core/releases.hpp"

namespace wof {

// launcher.txt in the game directory (design/launcher.md, The game directory): the launcher's own
// choices, `key = value` lines like the game's files. Pure: the front end reads and writes it.
inline constexpr int kLauncherTextSteps = 8; // text_size is kept within +/- this

struct LauncherState {
    // The types the list shows (#386): show_stable (1 to start), show_fix and show_test (0). An
    // older file without the first two keeps those starting values.
    ShownTypes shown;
    std::string last_played; // the tag of the version Play starts ("v0.1.0-pre.81")
    bool fullscreen = false; // as the game's F11
    int text_size = 0;       // steps bigger (+) or smaller (-) than the window's own (Ctrl + / -)

    friend bool operator==(const LauncherState&, const LauncherState&) = default;
};

[[nodiscard]] std::string to_launcher_state(const LauncherState& s);
// Reads what it understands; bad lines and unknown keys are listed in `errors` ("line 2: ...")
// and skipped, keeping the value that was there. False if there were any.
bool from_launcher_state(std::string_view text, LauncherState& s, std::string& errors);

} // namespace wof
