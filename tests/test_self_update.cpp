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
