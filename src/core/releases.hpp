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
    bool test = false; // a pre-release: a test build
    std::string date;  // "2026-12-07", from published_at
    std::string notes; // the release's Markdown body
    std::vector<ReleaseAsset> assets;
};

enum class Platform : std::uint8_t { Windows, Linux };

// GitHub's JSON (an array of releases) into releases, newest version first. Drafts and tags that
// aren't versions are left out. False, with a reason, if it isn't such a list.
[[nodiscard]] bool parse_releases(std::string_view json, std::vector<Release>& out,
                                  std::string& error);

// The game's download for the platform: wings-of-freedom-<version>-windows-x64.zip or
// -linux-x86_64.tar.gz. nullptr if the release has none ("No Linux build").
[[nodiscard]] const ReleaseAsset* game_download(const Release& r, Platform p) noexcept;
// The launcher's: wings-of-freedom-launcher-<launcher version>-setup.exe (from step 3) or
// -windows-x64.zip on Windows, -linux-x86_64.tar.gz on Linux. nullptr if none.
[[nodiscard]] const ReleaseAsset* launcher_download(const Release& r, Platform p) noexcept;
// The launcher version in a launcher download's name; false if it isn't one.
[[nodiscard]] bool launcher_version_of(std::string_view asset_name, Version& out) noexcept;
// The cut-off (design/launcher.md, The version list): the releases the launcher lists are the
// ones that carry a launcher download, for any platform. Older builds have no save slots.
[[nodiscard]] bool has_launcher(const Release& r) noexcept;

// A row of the version list.
struct VersionEntry {
    std::string tag;
    Version version;
    bool test = false;
    bool installed = false;
    bool fresh = false;               // newer than every installed version: NEW
    const Release* release = nullptr; // nullptr: installed, but not on GitHub's list
};

// The list, newest first: listed releases (stable always, test builds when `show_test`; only
// those past the cut-off unless `all_builds`), and every installed version whatever it is.
// `installed` holds tags ("v0.1.0-pre.81").
[[nodiscard]] std::vector<VersionEntry> version_list(const std::vector<Release>& releases,
                                                     const std::vector<std::string>& installed,
                                                     bool show_test, bool all_builds);

// The update the banner offers: the newest listed release newer than every installed version
// (with none installed, the newest listed: "Install the game"). nullptr if there's none.
[[nodiscard]] const Release* update_available(const std::vector<Release>& releases,
                                              const std::vector<std::string>& installed,
                                              bool show_test, bool all_builds);

// The launcher's own update (step 3): the release with the newest launcher among the stable
// releases, or, while there is no stable release at all, among the test builds (owner,
// 2026-12-07). nullptr unless that launcher is newer than `current` and has a download for the
// platform.
[[nodiscard]] const Release* launcher_update(const std::vector<Release>& releases, Platform p,
                                             const Version& current);

} // namespace wof
