#pragma once

#include <cstdint>
#include <string>

#include "core/self_update.hpp"

namespace wof {

// The update check at start (design/launcher.md, The update check at start, #276): an installed
// launcher first opens a small splash window, looks for its own update (GitHub's Latest release),
// installs it straight away if there is one, and only then opens its main window. What the splash
// shows and what its keys and mouse do; no SDL and no files (launcher/splash.cpp runs it).

enum class SplashStep : std::uint8_t {
    Checking,    // reading GitHub's Latest release
    Downloading, // a newer launcher: its setup (Windows) or tar.gz (Linux)
    Installing,  // its installer is starting: the launcher closes for it
};

// No answer from GitHub by then: the launcher opens as it is and tries again next start (owner).
inline constexpr float kSplashCheckSeconds = 10.0f;
// "INSTALLING 1.0.2..." stays up this long before the installer starts and the launcher closes,
// so it can be read.
inline constexpr float kSplashInstallSeconds = 0.75f;

// The splash's view, in view pixels: shown at the whole scale the main window would use on the
// same screen (launcher_view_fit), so the text is the same size.
inline constexpr int kSplashW = 256;
inline constexpr int kSplashH = 96;

struct LauncherSplash {
    SplashStep step = SplashStep::Checking;
    std::string version;   // this launcher's: "1.0.1"
    std::string next;      // the update's: "1.0.2" (Downloading, Installing)
    float progress = 0.0f; // the download, 0 to 1
    std::string detail;    // "1.2 OF 3.1 MB"
    float seconds = 0.0f;  // spent in this step
    bool skip_lit = false; // the mouse is over SKIP
};

// Only an installed launcher has the splash: a portable copy can't install an update, so it opens
// at once (owner).
[[nodiscard]] bool splash_shown(InstallMode m) noexcept;

// The status line: "CHECKING FOR UPDATES...", "UPDATING TO 1.0.2", "INSTALLING 1.0.2...".
[[nodiscard]] std::string splash_status(const LauncherSplash& s);
// SKIP (Esc, or closing the window) opens this launcher, just this time: while checking or
// downloading, not once the installer runs.
[[nodiscard]] bool splash_can_skip(const LauncherSplash& s) noexcept;
// The check has had its time: open the launcher as it is.
[[nodiscard]] bool splash_gives_up(const LauncherSplash& s) noexcept;
// "INSTALLING" has been shown: start the installer.
[[nodiscard]] bool splash_install_ready(const LauncherSplash& s) noexcept;

// The next step, its time starting again.
void splash_download(LauncherSplash& s, std::string next);
void splash_progress(LauncherSplash& s, float done, std::string detail);
void splash_install(LauncherSplash& s);
void splash_tick(LauncherSplash& s, float dt) noexcept;

// Where things are, in view pixels.
struct SplashBox {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
};
inline constexpr float kSplashMargin = 12.0f;
inline constexpr SplashBox kSplashIcon{kSplashMargin, 12.0f, 32.0f, 32.0f};
inline constexpr float kSplashTitleX = 52.0f;
inline constexpr float kSplashTitleY = 17.0f;
inline constexpr float kSplashStatusY = 54.0f;
inline constexpr SplashBox kSplashBar{kSplashMargin, 66.0f,
                                      static_cast<float>(kSplashW) - 2.0f * kSplashMargin, 8.0f};
inline constexpr SplashBox kSplashSkip{static_cast<float>(kSplashW) - kSplashMargin - 56.0f, 78.0f,
                                       56.0f, 14.0f};
inline constexpr float kSplashDetailY = kSplashSkip.y + 3.0f; // under the bar, left of SKIP

// The mouse over SKIP (lights it), and a click: true when it skips.
void splash_point(LauncherSplash& s, float x, float y) noexcept;
[[nodiscard]] bool splash_click(const LauncherSplash& s, float x, float y) noexcept;

} // namespace wof
