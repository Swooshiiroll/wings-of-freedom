#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "core/releases.hpp"

using namespace wof;

namespace {

// A trimmed copy of GitHub's releases API answer (fields the launcher doesn't read left out),
// with made-up later releases: the launcher arrives in pre.78.
constexpr const char* kReleases = R"([
  {"tag_name": "v0.1.0-pre.80", "draft": false, "prerelease": true,
   "published_at": "2026-12-09T08:00:00Z", "body": "### Fly and fight\n- More.",
   "assets": [
     {"name": "wings-of-freedom-0.1.0-linux-x86_64.tar.gz", "size": 2800495,
      "browser_download_url": "https://example.test/pre80-linux.tar.gz"},
     {"name": "wings-of-freedom-0.1.0-windows-x64.zip", "size": 1874776,
      "browser_download_url": "https://example.test/pre80-win.zip"},
     {"name": "wings-of-freedom-launcher-1.0.1-windows-x64.zip", "size": 900000,
      "browser_download_url": "https://example.test/l101-win.zip"},
     {"name": "wings-of-freedom-launcher-1.0.1-linux-x86_64.tar.gz", "size": 950000,
      "browser_download_url": "https://example.test/l101-linux.tar.gz"}]},
  {"tag_name": "v0.1.0-pre.79", "draft": true, "prerelease": true,
   "published_at": "2026-12-08T08:00:00Z", "body": "", "assets": []},
  {"tag_name": "v0.1.0-pre.78", "draft": false, "prerelease": true,
   "published_at": "2026-12-08T09:30:00Z", "body": "Launcher!",
   "assets": [
     {"name": "wings-of-freedom-0.1.0-windows-x64.zip", "size": 1,
      "browser_download_url": "https://example.test/pre78-win.zip"},
     {"name": "wings-of-freedom-launcher-1.0.0-windows-x64.zip", "size": 2,
      "browser_download_url": "https://example.test/l100-win.zip"}]},
  {"tag_name": "v0.1.0-pre.77", "draft": false, "prerelease": true,
   "published_at": "2026-12-07T16:51:00Z", "body": "Save slots.",
   "assets": [
     {"name": "wings-of-freedom-0.1.0-linux-x86_64.tar.gz", "size": 2800495,
      "browser_download_url": "https://example.test/pre77-linux.tar.gz"},
     {"name": "wings-of-freedom-0.1.0-windows-x64.zip", "size": 1874776,
      "browser_download_url": "https://example.test/pre77-win.zip"}]},
  {"tag_name": "nightly", "draft": false, "prerelease": true, "published_at": "", "assets": []}
])";

std::vector<Release> releases() {
    std::vector<Release> out;
    std::string error;
    REQUIRE_MESSAGE(parse_releases(kReleases, out, error), error);
    return out;
}

std::vector<std::string> tags(const std::vector<VersionEntry>& rows) {
    std::vector<std::string> out;
    for (const VersionEntry& e : rows) {
        out.push_back(e.tag);
    }
    return out;
}

Release stable(const char* tag, const char* launcher_asset) {
    Release r;
    r.tag = tag;
    REQUIRE(parse_version(tag, r.version));
    r.test = is_test_build(r.version);
    if (launcher_asset != nullptr) {
        r.assets.push_back({launcher_asset, "https://example.test/x", 1});
    }
    return r;
}

} // namespace

TEST_CASE("GitHub's list reads into releases, newest first, without drafts or odd tags") {
    const std::vector<Release> r = releases();
    REQUIRE(r.size() == 3);
    CHECK(r[0].tag == "v0.1.0-pre.80");
    CHECK(r[1].tag == "v0.1.0-pre.78");
    CHECK(r[2].tag == "v0.1.0-pre.77");
    CHECK(r[0].test);
    CHECK(r[0].date == "2026-12-09");
    CHECK(r[0].notes == "### Fly and fight\n- More.");
    REQUIRE(r[0].assets.size() == 4);
    CHECK(r[0].assets[1].size == 1874776);

    std::vector<Release> out;
    std::string error;
    CHECK_FALSE(parse_releases("{\"message\": \"API rate limit exceeded\"}", out, error));
    CHECK_FALSE(error.empty());
    CHECK_FALSE(parse_releases("<html>", out, error));
}

TEST_CASE("The right download for each platform, and none where there's none") {
    const std::vector<Release> r = releases();
    REQUIRE(game_download(r[0], Platform::Windows) != nullptr);
    CHECK(game_download(r[0], Platform::Windows)->url == "https://example.test/pre80-win.zip");
    CHECK(game_download(r[0], Platform::Linux)->url == "https://example.test/pre80-linux.tar.gz");
    CHECK(game_download(r[1], Platform::Linux) == nullptr); // "No Linux build"
    CHECK(launcher_download(r[0], Platform::Linux)->url ==
          "https://example.test/l101-linux.tar.gz");
    CHECK(launcher_download(r[2], Platform::Windows) == nullptr);

    Version v;
    CHECK(launcher_version_of("wings-of-freedom-launcher-1.0.1-windows-x64.zip", v));
    CHECK(v == Version{1, 0, 1, BuildStage::Release, 0});
    CHECK(launcher_version_of("wings-of-freedom-launcher-1.2.0-setup.exe", v));
    CHECK(v.minor == 2);
    CHECK_FALSE(launcher_version_of("wings-of-freedom-0.1.0-windows-x64.zip", v));
    CHECK_FALSE(launcher_version_of("wings-of-freedom-launcher--setup.exe", v));
}

TEST_CASE("Setup programs are preferred to the portable zip on Windows") {
    Release r = stable("v0.2.0", "wings-of-freedom-launcher-1.1.0-windows-x64.zip");
    r.assets.push_back({"wings-of-freedom-launcher-1.1.0-setup.exe", "https://example.test/s", 1});
    CHECK(launcher_download(r, Platform::Windows)->name ==
          "wings-of-freedom-launcher-1.1.0-setup.exe");
}

TEST_CASE("The list: past the cut-off, test builds when shown, installed ones always") {
    const std::vector<Release> r = releases();
    // No stable releases yet: nothing until test builds are shown.
    CHECK(version_list(r, {}, false, false).empty());
    CHECK(tags(version_list(r, {}, true, false)) ==
          std::vector<std::string>{"v0.1.0-pre.80", "v0.1.0-pre.78"}); // pre.77 has no launcher
    CHECK(tags(version_list(r, {}, true, true)) ==
          std::vector<std::string>{"v0.1.0-pre.80", "v0.1.0-pre.78", "v0.1.0-pre.77"});

    // Installed: always listed, even before the cut-off, hidden channels or gone from GitHub.
    const std::vector<VersionEntry> rows =
        version_list(r, {"v0.1.0-pre.77", "v0.1.0-pre.78", "v0.1.0-pre.60"}, false, false);
    CHECK(tags(rows) ==
          std::vector<std::string>{"v0.1.0-pre.78", "v0.1.0-pre.77", "v0.1.0-pre.60"});
    CHECK(rows[0].installed);
    CHECK(rows[0].test);
    CHECK(rows[2].release == nullptr); // not on GitHub's list
    CHECK(rows[2].test);
}

TEST_CASE("NEW marks what's newer than every installed version") {
    const std::vector<Release> r = releases();
    const std::vector<VersionEntry> rows = version_list(r, {"v0.1.0-pre.78"}, true, false);
    REQUIRE(rows.size() == 2);
    CHECK(rows[0].fresh);
    CHECK_FALSE(rows[1].fresh);
    CHECK(rows[1].installed);
    // Nothing installed: nothing is marked; the banner offers the game.
    for (const VersionEntry& e : version_list(r, {}, true, false)) {
        CHECK_FALSE(e.fresh);
    }
}

TEST_CASE("Update available: newer than every installed version, in the channels shown") {
    const std::vector<Release> r = releases();
    const Release* u = update_available(r, {"v0.1.0-pre.78"}, true, false);
    REQUIRE(u != nullptr);
    CHECK(u->tag == "v0.1.0-pre.80");
    CHECK(update_available(r, {"v0.1.0-pre.80"}, true, false) == nullptr);
    CHECK(update_available(r, {"v0.1.0-pre.78"}, false, false) == nullptr); // test builds hidden
    REQUIRE(update_available(r, {}, true, false) != nullptr);               // "Install the game"
    CHECK(update_available(r, {}, true, false)->tag == "v0.1.0-pre.80");

    std::vector<Release> with_stable = r;
    with_stable.insert(with_stable.begin(),
                       stable("v0.1.0", "wings-of-freedom-launcher-1.0.1-windows-x64.zip"));
    REQUIRE(update_available(with_stable, {"v0.1.0-pre.80"}, false, false) != nullptr);
    CHECK(update_available(with_stable, {"v0.1.0-pre.80"}, false, false)->tag == "v0.1.0");
}

TEST_CASE("The launcher updates from test builds until a stable release exists, then stable only") {
    const std::vector<Release> r = releases();
    const Version current{1, 0, 0, BuildStage::Release, 0};
    const Release* u = launcher_update(r, Platform::Windows, current);
    REQUIRE(u != nullptr);
    CHECK(u->tag == "v0.1.0-pre.80");
    CHECK(launcher_update(r, Platform::Windows, {1, 0, 1, BuildStage::Release, 0}) == nullptr);

    std::vector<Release> with_stable = r;
    with_stable.push_back(stable("v0.0.9", "wings-of-freedom-launcher-1.0.0-windows-x64.zip"));
    // A stable release exists (with an older launcher): test builds no longer count.
    CHECK(launcher_update(with_stable, Platform::Windows, current) == nullptr);
    with_stable.push_back(stable("v0.1.0", "wings-of-freedom-launcher-1.0.2-windows-x64.zip"));
    REQUIRE(launcher_update(with_stable, Platform::Windows, current) != nullptr);
    CHECK(launcher_update(with_stable, Platform::Windows, current)->tag == "v0.1.0");
    CHECK(launcher_update(with_stable, Platform::Linux, current) == nullptr); // none for Linux
}
