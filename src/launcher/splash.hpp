#pragma once

#include <string>

#include "core/self_update.hpp"

namespace wof::launcher {

// The update check at start (design/launcher.md, The update check at start, #276), before the
// main window opens. Only for an installed launcher (splash_shown).
struct SplashRun {
    // GitHub's Latest release: a URL (http, https or file, read with curl), or a file (--latest).
    std::string latest;
    std::string json_part; // where the URL's answer goes, deleted after
    std::string update;    // the update's folder (launcher-update/), ending in a separator
    Platform platform = Platform::Windows;
    InstallMode mode = InstallMode::JustMe;
    int text_step = 0; // launcher.txt's text_size: the splash is drawn at the main window's scale
};

// Shows the splash (core/launcher_splash.hpp) and looks for the launcher's update. True: open the
// main window (up to date, skipped, no answer within 10 seconds, or anything went wrong). False:
// the update's installer has started, and the launcher closes for it. SDL's video must be up.
[[nodiscard]] bool run_splash(const SplashRun& run);

} // namespace wof::launcher
