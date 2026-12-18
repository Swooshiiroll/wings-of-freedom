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
  {"tag_name": "launcher-v1.0.1", "draft": false, "prerelease": false,
   "published_at": "2026-12-08T12:00:00Z", "body": "The launcher's own release.",
   "assets": [
     {"name": "wings-of-freedom-launcher-1.0.1-setup.exe", "size": 3,
      "browser_download_url": "https://example.test/l101-setup.exe"}]},
  {"tag_name": "v0.1.0-pre.76", "draft": false, "prerelease": true,
   "published_at": "2026-12-06T10:00:00Z", "body": "Before save slots.",
   "assets": [
     {"name": "wings-of-freedom-0.1.0-windows-x64.zip", "size": 1874000,
      "browser_download_url": "https://example.test/pre76-win.zip"}]},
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
    r.type = release_type(r.version);
    if (launcher_asset != nullptr) {
        r.assets.push_back({launcher_asset, "https://example.test/x", 1});
    }
    return r;
}

// The three release types (#386): a stable, its two fixes, and the next version's test builds.
std::vector<Release> typed() {
    return {stable("v0.1.1-pre.2", nullptr), stable("v0.1.1-pre.1", nullptr),
            stable("v0.1.0-2", nullptr), stable("v0.1.0-1", nullptr), stable("v0.1.0", nullptr)};
}

constexpr ShownTypes kNone{false, false, false};
constexpr ShownTypes kStableOnly{true, false, false};
constexpr ShownTypes kFixOnly{false, true, false};
constexpr ShownTypes kTestOnly{false, false, true};
constexpr ShownTypes kAll{true, true, true};

} // namespace

TEST_CASE("GitHub's list reads into releases, newest first, without drafts or odd tags") {
    // The launcher's own release (launcher-v1.0.1) isn't a game version: left out too.
    const std::vector<Release> r = releases();
    REQUIRE(r.size() == 4);
    CHECK(r[0].tag == "v0.1.0-pre.80");
    CHECK(r[1].tag == "v0.1.0-pre.78");
    CHECK(r[2].tag == "v0.1.0-pre.77");
    CHECK(r[3].tag == "v0.1.0-pre.76");
    CHECK(r[0].type == ReleaseType::Test);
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

TEST_CASE("Pages of GitHub's list: counted, and joined into one list in their order (#386)") {
    CHECK(releases_on_page(kReleases) == 7); // drafts and the launcher's own count
    CHECK(releases_on_page("[]") == 0);
    CHECK(releases_on_page("{\"message\": \"API rate limit exceeded\"}") == -1);
    CHECK(releases_on_page("<html>") == -1);

    constexpr const char* kPage2 = R"(
      [ {"tag_name": "v0.1.0", "draft": false, "prerelease": false, "assets": []},
        {"tag_name": "v0.1.0-pre.75", "draft": false, "prerelease": true, "assets": []} ]
    )";
    const std::string joined = join_release_pages({kReleases, kPage2, "[]", "<html>"});
    CHECK(releases_on_page(joined) == 9);
    std::vector<Release> r;
    std::string error;
    REQUIRE_MESSAGE(parse_releases(joined, r, error), error);
    REQUIRE(r.size() == 6);      // the four of page 1, and both of page 2
    CHECK(r[0].tag == "v0.1.0"); // newest version first, whichever page it was on
    CHECK(r[0].type == ReleaseType::Stable);
    CHECK(r[5].tag == "v0.1.0-pre.75");

    // A release on two pages (one came out between reads, or a short read was topped up from the
    // kept copy): listed once, as the first page has it.
    constexpr const char* kAgain = R"([
      {"tag_name": "v0.1.0", "draft": false, "prerelease": false, "body": "old copy",
       "assets": []}])";
    std::vector<Release> twice;
    REQUIRE(parse_releases(join_release_pages({kPage2, kAgain}), twice, error));
    REQUIRE(twice.size() == 2);
    CHECK(twice[0].tag == "v0.1.0");
    CHECK(twice[0].notes.empty()); // page 2's, not the copy's

    CHECK(join_release_pages({}) == "[]");
    CHECK(join_release_pages({"[]", "[ ]"}) == "[]");
    CHECK(releases_on_page(join_release_pages({kPage2})) == 2);
}

TEST_CASE("A release's type is its tag's, whatever GitHub's pre-release flag says (#386)") {
    constexpr const char* kTyped = R"([
      {"tag_name": "v0.1.0-1", "draft": false, "prerelease": true, "assets": []},
      {"tag_name": "v0.1.0", "draft": false, "prerelease": true, "assets": []},
      {"tag_name": "v0.1.1-pre.3", "draft": false, "prerelease": false, "assets": []}
    ])";
    std::vector<Release> r;
    std::string error;
    REQUIRE_MESSAGE(parse_releases(kTyped, r, error), error);
    REQUIRE(r.size() == 3);
    CHECK(r[0].tag == "v0.1.1-pre.3"); // newest version first: a stable's fixes just above it
    CHECK(r[0].type == ReleaseType::Test);
    CHECK(r[1].tag == "v0.1.0-1");
    CHECK(r[1].type == ReleaseType::Fix);
    CHECK(r[2].tag == "v0.1.0");
    CHECK(r[2].type == ReleaseType::Stable);
}

TEST_CASE("The list: from pre.77 on, test builds when shown, installed ones always") {
    const std::vector<Release> r = releases();
    // Only test builds on GitHub, and only STABLE ticked: nothing.
    CHECK(version_list(r, {}, kStableOnly, false).empty());
    // pre.77 has no launcher files but is listed (the first with save slots); pre.76 isn't.
    CHECK(tags(version_list(r, {}, kTestOnly, false)) ==
          std::vector<std::string>{"v0.1.0-pre.80", "v0.1.0-pre.78", "v0.1.0-pre.77"});
    CHECK(tags(version_list(r, {}, kTestOnly, true)) ==
          std::vector<std::string>{"v0.1.0-pre.80", "v0.1.0-pre.78", "v0.1.0-pre.77",
                                   "v0.1.0-pre.76"});

    // Installed: always listed, even before the cut-off, unticked or gone from GitHub.
    const std::vector<VersionEntry> rows =
        version_list(r, {"v0.1.0-pre.76", "v0.1.0-pre.78", "v0.1.0-pre.60"}, kNone, false);
    CHECK(tags(rows) ==
          std::vector<std::string>{"v0.1.0-pre.78", "v0.1.0-pre.76", "v0.1.0-pre.60"});
    CHECK(rows[0].installed);
    CHECK(rows[0].type == ReleaseType::Test);
    CHECK(rows[2].release == nullptr); // not on GitHub's list
    CHECK(rows[2].type == ReleaseType::Test);
}

TEST_CASE("The list shows each type only while its box is ticked; older fixes stay (#386)") {
    const std::vector<Release> r = typed();
    CHECK(tags(version_list(r, {}, kStableOnly, false)) == std::vector<std::string>{"v0.1.0"});
    CHECK(tags(version_list(r, {}, kFixOnly, false)) ==
          std::vector<std::string>{"v0.1.0-2", "v0.1.0-1"}); // the older fix too
    CHECK(tags(version_list(r, {}, kTestOnly, false)) ==
          std::vector<std::string>{"v0.1.1-pre.2", "v0.1.1-pre.1"});
    CHECK(
        tags(version_list(r, {}, kAll, false)) ==
        std::vector<std::string>{"v0.1.1-pre.2", "v0.1.1-pre.1", "v0.1.0-2", "v0.1.0-1", "v0.1.0"});
    CHECK(version_list(r, {}, kNone, false).empty());

    // Nothing ticked: the installed ones are still listed, with their types.
    const std::vector<VersionEntry> mine =
        version_list(r, {"v0.1.0-1", "v0.1.1-pre.1"}, kNone, false);
    REQUIRE(tags(mine) == std::vector<std::string>{"v0.1.1-pre.1", "v0.1.0-1"});
    CHECK(mine[0].type == ReleaseType::Test);
    CHECK(mine[1].type == ReleaseType::Fix);

    // An installed fix GitHub no longer lists is still a fix.
    const std::vector<VersionEntry> gone = version_list({}, {"v0.1.0-3"}, kNone, false);
    REQUIRE(gone.size() == 1);
    CHECK(gone[0].type == ReleaseType::Fix);
    CHECK(gone[0].release == nullptr);
}

TEST_CASE("NEW marks what's newer than every installed version") {
    const std::vector<Release> r = releases();
    const std::vector<VersionEntry> rows = version_list(r, {"v0.1.0-pre.78"}, kTestOnly, false);
    REQUIRE(rows.size() == 3);
    CHECK(rows[0].fresh);
    CHECK_FALSE(rows[1].fresh);
    CHECK(rows[1].installed);
    CHECK_FALSE(rows[2].fresh); // older
    // Nothing installed: nothing is marked; the banner offers the game.
    for (const VersionEntry& e : version_list(r, {}, kAll, false)) {
        CHECK_FALSE(e.fresh);
    }
}

TEST_CASE("NEW on a stable or fix ignores installed test builds; on a test build it doesn't") {
    const std::vector<Release> r = typed();
    // v0.1.0 and a later test build installed: v0.1.0-2 and -1 are newer than every installed
    // STABLE or FIX, so NEW; pre.2 is newer than everything, so NEW; pre.1 is installed.
    const std::vector<VersionEntry> rows = version_list(r, {"v0.1.0", "v0.1.1-pre.1"}, kAll, false);
    REQUIRE(tags(rows) == std::vector<std::string>{"v0.1.1-pre.2", "v0.1.1-pre.1", "v0.1.0-2",
                                                   "v0.1.0-1", "v0.1.0"});
    CHECK(rows[0].fresh);
    CHECK(rows[1].installed);
    CHECK(rows[2].fresh);
    CHECK(rows[3].fresh);
    CHECK_FALSE(rows[4].fresh); // installed

    // With -2 installed, the older fix isn't NEW.
    const std::vector<VersionEntry> later = version_list(r, {"v0.1.0-2"}, kAll, false);
    CHECK(later[0].fresh); // pre.2: newer than everything installed
    CHECK_FALSE(later[3].fresh);
    CHECK_FALSE(later[4].fresh);

    // Only test builds installed: a STABLE or FIX must be newer than them (owner), so none here.
    const std::vector<VersionEntry> tests_only = version_list(r, {"v0.1.1-pre.1"}, kAll, false);
    CHECK(tests_only[0].fresh);
    CHECK_FALSE(tests_only[2].fresh);
    CHECK_FALSE(tests_only[4].fresh);
    // An older test build installed: the stable and its fixes are newer, so NEW.
    const std::vector<VersionEntry> old_test = version_list(r, {"v0.1.0-pre.80"}, kAll, false);
    REQUIRE(old_test.size() == 6);
    CHECK(old_test[2].fresh); // v0.1.0-2
    CHECK(old_test[4].fresh); // v0.1.0
}

TEST_CASE("Update available: the newest ticked STABLE or FIX, never a test build (#386)") {
    const std::vector<Release> r = typed();
    // The newest fix, newer than the installed stable; the test builds above it never.
    REQUIRE(update_available(r, {"v0.1.0"}, kAll, false) != nullptr);
    CHECK(update_available(r, {"v0.1.0"}, kAll, false)->tag == "v0.1.0-2");
    // Installed test builds don't count: v0.1.1-pre.1 is newer than v0.1.0-2, which is offered.
    REQUIRE(update_available(r, {"v0.1.0", "v0.1.1-pre.1"}, kAll, false) != nullptr);
    CHECK(update_available(r, {"v0.1.0", "v0.1.1-pre.1"}, kAll, false)->tag == "v0.1.0-2");
    // FIX unticked: no fix offered, and the stable is installed.
    CHECK(update_available(r, {"v0.1.0"}, kStableOnly, false) == nullptr);
    // Only TEST ticked: never offered.
    CHECK(update_available(r, {"v0.1.0"}, kTestOnly, false) == nullptr);
    CHECK(update_available(r, {}, kTestOnly, false) == nullptr);
    // Nothing ticked: nothing.
    CHECK(update_available(r, {"v0.1.0"}, kNone, false) == nullptr);
    // Up to date: nothing.
    CHECK(update_available(r, {"v0.1.0-2"}, kAll, false) == nullptr);
    // Only test builds installed: never an older stable or fix over them (owner).
    CHECK(update_available(r, {"v0.1.1-pre.1"}, kAll, false) == nullptr);
    REQUIRE(update_available(r, {"v0.1.0-pre.80"}, kAll, false) != nullptr);
    CHECK(update_available(r, {"v0.1.0-pre.80"}, kAll, false)->tag == "v0.1.0-2");
    // Nothing installed ("Install the game"): the newest ticked STABLE or FIX.
    REQUIRE(update_available(r, {}, kStableOnly, false) != nullptr);
    CHECK(update_available(r, {}, kStableOnly, false)->tag == "v0.1.0");
    REQUIRE(update_available(r, {}, kAll, false) != nullptr);
    CHECK(update_available(r, {}, kAll, false)->tag == "v0.1.0-2");

    // Only test builds on GitHub: nothing to offer, whatever is installed.
    const std::vector<Release> tests = releases();
    CHECK(update_available(tests, {"v0.1.0-pre.78"}, kAll, false) == nullptr);
    CHECK(update_available(tests, {}, kAll, false) == nullptr);

    // A stable newer than an installed test build is offered.
    std::vector<Release> with_stable = tests;
    with_stable.insert(with_stable.begin(),
                       stable("v0.1.0", "wings-of-freedom-launcher-1.0.1-windows-x64.zip"));
    REQUIRE(update_available(with_stable, {"v0.1.0-pre.80"}, kStableOnly, false) != nullptr);
    CHECK(update_available(with_stable, {"v0.1.0-pre.80"}, kStableOnly, false)->tag == "v0.1.0");
}
