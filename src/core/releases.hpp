#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/version.hpp"

namespace wof {

// The game's releases, as GitHub's releases API lists them (design/launcher.md, The version list),
// and what the launcher makes of them: which are listed, which download suits this computer,
// whether an update is offered. Pure: the front end fetches the JSON and keeps the files.

struct ReleaseAsset {
    std::string name; // "wings-of-freedom-0.1.0-windows-x64.zip"
    std::string url;  // browser_download_url
    std::int64_t size = 0;
};

struct Release {
    std::string tag; // "v0.1.0-pre.81"
    Version version;
    ReleaseType type = ReleaseType::Stable; // from the tag (release_type), not GitHub's flag
    std::string date;                       // "2026-12-07", from published_at
    std::string notes;                      // the release's Markdown body
    std::vector<ReleaseAsset> assets;
};

enum class Platform : std::uint8_t { Windows, Linux };

// GitHub's JSON (an array of releases) into releases, newest version first. Drafts and tags that
// aren't game versions are left out: the launcher's own releases (launcher-vX.Y.Z) among them. A
// tag that comes again is left out too: the first is kept. False, with a reason, if it isn't such
// a list.
[[nodiscard]] bool parse_releases(std::string_view json, std::vector<Release>& out,
                                  std::string& error);

// GitHub gives the list a page at a time, 100 releases a page (#386): a full page means there may
// be more, so the launcher reads the next, up to 10 pages (1,000 releases, a request each, within
// GitHub's 60 an hour). Older stables and fixes would otherwise fall off the first page.
inline constexpr int kReleasesPerPage = 100;
inline constexpr int kMaxReleasePages = 10;
// How many releases (drafts and the launcher's own included) a page holds; -1 if it isn't a list.
[[nodiscard]] int releases_on_page(std::string_view json);
// The pages read, as one list (a JSON array) in their order: what releases.json keeps. A page
// that isn't a list is left out.
[[nodiscard]] std::string join_release_pages(const std::vector<std::string>& pages);

// The launcher's own releases are tagged launcher-vX.Y.Z (design/launcher.md, The launcher's own
// releases), apart from the game's.
inline constexpr std::string_view kLauncherTagPrefix = "launcher-v";
// One release, as GitHub's /releases/latest gives it (an object): the launcher's, as GitHub's
// Latest release is always the launcher. Its version is the tag's, without "launcher-" if it
// has that. False, with a reason, if it isn't a release, is a draft, or its tag isn't a version.
[[nodiscard]] bool parse_release(std::string_view json, Release& out, std::string& error);

// The game's download for the platform: wings-of-freedom-<version>-windows-x64.zip or
// -linux-x86_64.tar.gz. nullptr if the release has none ("No Linux build").
[[nodiscard]] const ReleaseAsset* game_download(const Release& r, Platform p) noexcept;
// The launcher's: wings-of-freedom-launcher-<launcher version>-setup.exe or -windows-x64.zip on
// Windows, -linux-x86_64.tar.gz on Linux. nullptr if none.
[[nodiscard]] const ReleaseAsset* launcher_download(const Release& r, Platform p) noexcept;
// The launcher version in a launcher download's name; false if it isn't one.
[[nodiscard]] bool launcher_version_of(std::string_view asset_name, Version& out) noexcept;
// The cut-off (design/launcher.md, The version list): the oldest game version the list shows,
// v0.1.0-pre.77, the first with save slots. Older builds are listed only when installed, or
// with --all-builds.
inline constexpr Version kOldestListed{0, 1, 0, BuildStage::Pre, 77};

// The types the list shows: the STABLE, FIX and TEST boxes (#386; launcher.txt's show_stable,
// show_fix and show_test). STABLE starts ticked, the others not.
struct ShownTypes {
    bool stable = true;
    bool fix = false;
    bool test = false;

    friend bool operator==(const ShownTypes&, const ShownTypes&) = default;
};
[[nodiscard]] constexpr bool shows(const ShownTypes& shown, ReleaseType t) noexcept {
    return t == ReleaseType::Stable ? shown.stable : t == ReleaseType::Fix ? shown.fix : shown.test;
}

// A row of the version list.
struct VersionEntry {
    std::string tag;
    Version version;
    ReleaseType type = ReleaseType::Stable;
    bool installed = false;
    // NEW: a STABLE or FIX newer than every installed STABLE and FIX build (installed test builds
    // don't count, as for the banner; with only test builds installed, newer than all of them);
    // a TEST build newer than every installed version.
    bool fresh = false;
    const Release* release = nullptr; // nullptr: installed, but not on GitHub's list
};

// The list, newest version first (a stable's fixes just above it): the releases whose type is
// ticked in `shown` (only those past the cut-off unless `all_builds`), and every installed version
// whatever it is. `installed` holds tags ("v0.1.0-pre.81").
[[nodiscard]] std::vector<VersionEntry> version_list(const std::vector<Release>& releases,
                                                     const std::vector<std::string>& installed,
                                                     const ShownTypes& shown, bool all_builds);

// The update the banner offers (#386): the newest STABLE or FIX release whose type is ticked,
// newer than every installed STABLE and FIX build. Test builds are never offered, and the
// installed ones don't count, unless they're all that's installed: then it must be newer than
// them, so an older stable is never offered over a test build (owner). With nothing installed,
// the newest ticked STABLE or FIX ("Install the game"). nullptr if there's none.
[[nodiscard]] const Release* update_available(const std::vector<Release>& releases,
                                              const std::vector<std::string>& installed,
                                              const ShownTypes& shown, bool all_builds);

} // namespace wof
