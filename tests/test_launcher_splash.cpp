#include <doctest/doctest.h>

#include <string>

#include "core/launcher_splash.hpp"

using namespace wof;

TEST_CASE("Only an installed launcher checks for its update in the splash") {
    CHECK(splash_shown(InstallMode::JustMe));
    CHECK(splash_shown(InstallMode::AllUsers));
    CHECK_FALSE(splash_shown(InstallMode::Portable)); // opens at once
}

TEST_CASE("The splash's steps: checking, downloading, installing") {
    LauncherSplash s;
    s.version = "1.0.1";
    CHECK(s.step == SplashStep::Checking);
    CHECK(splash_status(s) == "CHECKING FOR UPDATES...");
    CHECK(splash_can_skip(s));

    splash_tick(s, 3.0f);
    splash_download(s, "1.0.2");
    CHECK(s.step == SplashStep::Downloading);
    CHECK(splash_status(s) == "UPDATING TO 1.0.2");
    CHECK(s.seconds == 0.0f); // its own time
    CHECK(splash_can_skip(s));
    splash_progress(s, 0.4f, "1.2 OF 3.1 MB");
    CHECK(s.progress == doctest::Approx(0.4f));
    CHECK(s.detail == "1.2 OF 3.1 MB");
    splash_progress(s, 1.7f, "");
    CHECK(s.progress == 1.0f); // kept in range

    splash_tick(s, 30.0f);
    splash_install(s);
    CHECK(s.step == SplashStep::Installing);
    CHECK(splash_status(s) == "INSTALLING 1.0.2...");
    CHECK_FALSE(splash_can_skip(s)); // the installer is running
}

TEST_CASE("INSTALLING is shown for a moment before the installer starts") {
    LauncherSplash s;
    splash_tick(s, 5.0f);
    CHECK_FALSE(splash_install_ready(s)); // still checking
    splash_download(s, "1.0.2");
    splash_tick(s, 5.0f);
    CHECK_FALSE(splash_install_ready(s)); // still downloading
    splash_install(s);
    CHECK_FALSE(splash_install_ready(s)); // its own time starts again
    splash_tick(s, kSplashInstallSeconds - 0.25f);
    CHECK_FALSE(splash_install_ready(s));
    splash_tick(s, 0.25f);
    CHECK(splash_install_ready(s));
}

TEST_CASE("The check gives up after 10 seconds without an answer, not the download") {
    LauncherSplash s;
    splash_tick(s, 9.9f);
    CHECK_FALSE(splash_gives_up(s));
    splash_tick(s, 0.1f);
    CHECK(splash_gives_up(s));
    splash_tick(s, -5.0f); // time never runs back
    CHECK(splash_gives_up(s));

    splash_download(s, "1.0.2");
    splash_tick(s, 60.0f); // a slow download is shown, with SKIP, not given up on
    CHECK_FALSE(splash_gives_up(s));
}

TEST_CASE("SKIP lights under the mouse and skips with a click, until the installer runs") {
    LauncherSplash s;
    const float x = kSplashSkip.x + 4.0f;
    const float y = kSplashSkip.y + 4.0f;
    splash_point(s, x, y);
    CHECK(s.skip_lit);
    CHECK(splash_click(s, x, y));
    splash_point(s, 4.0f, 4.0f);
    CHECK_FALSE(s.skip_lit);
    CHECK_FALSE(splash_click(s, 4.0f, 4.0f));

    splash_download(s, "1.0.2");
    CHECK(splash_click(s, x, y));
    splash_point(s, x, y);
    splash_install(s);
    CHECK_FALSE(s.skip_lit);
    CHECK_FALSE(splash_click(s, x, y));
    splash_point(s, x, y);
    CHECK_FALSE(s.skip_lit);
}

TEST_CASE("The splash fits its view") {
    CHECK(kSplashSkip.x + kSplashSkip.w <= static_cast<float>(kSplashW) - kSplashMargin + 0.5f);
    CHECK(kSplashSkip.y + kSplashSkip.h <= static_cast<float>(kSplashH));
    CHECK(kSplashBar.y + kSplashBar.h < kSplashSkip.y);
    // The longest status line across the bar; the download's detail under it, left of SKIP.
    CHECK(static_cast<float>(std::string("UPDATING TO 10.10.10").size() * 8) <= kSplashBar.w);
    CHECK(kSplashMargin + static_cast<float>(std::string("10.2 OF 10.3 MB").size() * 8) <
          kSplashSkip.x);
    CHECK(kSplashDetailY + 8.0f <= kSplashSkip.y + kSplashSkip.h);
}
