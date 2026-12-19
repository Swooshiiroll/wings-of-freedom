#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "core/self_update.hpp"

using namespace wof;

namespace {

Release with_assets(std::vector<std::string> names) {
    Release r;
    r.tag = "v0.1.0-pre.90";
    for (std::string& n : names) {
        r.assets.push_back({std::move(n), "https://example.org/x", 100});
    }
    return r;
}

} // namespace

TEST_CASE("installed.txt says how the launcher was installed") {
    CHECK(install_mode_of("") == InstallMode::Portable);
    CHECK(install_mode_of("mode = user\n") == InstallMode::JustMe);
    CHECK(install_mode_of("# Wings of Freedom Launcher\r\nmode = all\r\n") ==
          InstallMode::AllUsers);
    CHECK(install_mode_of("  mode=user  ") == InstallMode::JustMe);
    CHECK(install_mode_of("mode = everyone\n") == InstallMode::Portable);
    CHECK(install_mode_of("# mode = all\n") == InstallMode::Portable);
    CHECK(install_mode_of("model = all\n") == InstallMode::Portable);
}

TEST_CASE("an update installs from the setup on Windows and the tar.gz on Linux") {
    const Release both = with_assets({"wings-of-freedom-launcher-1.0.1-windows-x64.zip",
                                      "wings-of-freedom-launcher-1.0.1-setup.exe",
                                      "wings-of-freedom-launcher-1.0.1-linux-x86_64.tar.gz"});
    REQUIRE(self_update_download(both, Platform::Windows) != nullptr);
    CHECK(self_update_download(both, Platform::Windows)->name ==
          "wings-of-freedom-launcher-1.0.1-setup.exe");
    REQUIRE(self_update_download(both, Platform::Linux) != nullptr);
    CHECK(self_update_download(both, Platform::Linux)->name ==
          "wings-of-freedom-launcher-1.0.1-linux-x86_64.tar.gz");
    // A portable zip can't update an installed launcher.
    const Release zip_only = with_assets({"wings-of-freedom-launcher-1.0.0-windows-x64.zip"});
    CHECK(self_update_download(zip_only, Platform::Windows) == nullptr);
    CHECK(self_update_download(zip_only, Platform::Linux) == nullptr);
}

TEST_CASE("the update runs the installer silently and starts the launcher again") {
    const std::vector<std::string> me =
        self_update_command(Platform::Windows, InstallMode::JustMe, "C:/g/setup.exe", "");
    CHECK(me == std::vector<std::string>{"C:/g/setup.exe", "/VERYSILENT", "/SUPPRESSMSGBOXES",
                                         "/NORESTART", "/CURRENTUSER", "/RELAUNCH"});
    const std::vector<std::string> all =
        self_update_command(Platform::Windows, InstallMode::AllUsers, "C:/g/setup.exe", "");
    CHECK(all[4] == "/ALLUSERS");
    CHECK(
        self_update_command(Platform::Linux, InstallMode::JustMe, "", "/g/launcher-update/new/") ==
        std::vector<std::string>{"/bin/sh", "/g/launcher-update/new/install.sh", "--quiet",
                                 "--relaunch"});
}

TEST_CASE("the launcher updates from GitHub's Latest release when it's a newer launcher") {
    // /releases/latest: one object, the launcher's own release.
    constexpr const char* kLatest = R"({
      "tag_name": "launcher-v1.0.2", "draft": false, "prerelease": false,
      "published_at": "2026-12-10T10:00:00Z", "body": "### Fixed\n- Things.",
      "assets": [
        {"name": "wings-of-freedom-launcher-1.0.2-setup.exe", "size": 1500000,
         "browser_download_url": "https://example.test/l102-setup.exe"},
        {"name": "wings-of-freedom-launcher-1.0.2-linux-x86_64.tar.gz", "size": 950000,
         "browser_download_url": "https://example.test/l102-linux.tar.gz"}]})";
    Release latest;
    std::string error;
    REQUIRE_MESSAGE(parse_release(kLatest, latest, error), error);
    CHECK(latest.tag == "launcher-v1.0.2");
    CHECK(latest.version == Version{1, 0, 2, BuildStage::Release, 0});
    CHECK(latest.type == ReleaseType::Stable);
    CHECK(latest.date == "2026-12-10");

    const Version v101{1, 0, 1, BuildStage::Release, 0};
    REQUIRE(launcher_update(latest, Platform::Windows, v101) != nullptr);
    CHECK(launcher_update(latest, Platform::Windows, v101)->url ==
          "https://example.test/l102-setup.exe");
    CHECK(launcher_update(latest, Platform::Linux, v101)->url ==
          "https://example.test/l102-linux.tar.gz");
    // The same or newer already: nothing to do.
    CHECK(launcher_update(latest, Platform::Windows, latest.version) == nullptr);
    CHECK(launcher_update(latest, Platform::Windows, {1, 1, 0, BuildStage::Release, 0}) == nullptr);
    // None for this platform.
    Release no_linux = latest;
    no_linux.assets.pop_back();
    CHECK(launcher_update(no_linux, Platform::Linux, v101) == nullptr);
    // Only a launcher release counts, even if a game release carrying a launcher is Latest.
    Release game = latest;
    game.tag = "v0.1.0";
    CHECK(launcher_update(game, Platform::Windows, v101) == nullptr);
}

TEST_CASE("GitHub's Latest release: what isn't a release is refused") {
    Release r;
    std::string error;
    CHECK_FALSE(parse_release("[]", r, error)); // a list, not one release
    CHECK_FALSE(error.empty());
    CHECK_FALSE(parse_release(R"({"message": "Not Found"})", r, error)); // no Latest yet
    CHECK_FALSE(parse_release(R"({"tag_name": "launcher-v1.0.3", "draft": true})", r, error));
    CHECK_FALSE(parse_release(R"({"tag_name": "launcher-nightly"})", r, error));
    CHECK(parse_release(R"({"tag_name": "v0.2.0"})", r, error)); // a game's: read, never used
    CHECK(r.version == Version{0, 2, 0, BuildStage::Release, 0});
}
