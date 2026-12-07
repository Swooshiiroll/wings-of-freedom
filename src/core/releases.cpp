#include "core/releases.hpp"

#include <algorithm>

#include "core/json.hpp"

namespace wof {
namespace {

constexpr std::string_view kGamePrefix = "wings-of-freedom-";
constexpr std::string_view kLauncherPrefix = "wings-of-freedom-launcher-";
constexpr std::string_view kWindowsZip = "-windows-x64.zip";
constexpr std::string_view kWindowsSetup = "-setup.exe";
constexpr std::string_view kLinuxTar = "-linux-x86_64.tar.gz";

// The version between a prefix and a suffix, if that's what the name is.
bool middle_version(std::string_view name, std::string_view prefix, std::string_view suffix,
                    Version& out) noexcept {
    if (name.size() <= prefix.size() + suffix.size() || !name.starts_with(prefix) ||
        !name.ends_with(suffix)) {
        return false;
    }
    return parse_version(name.substr(prefix.size(), name.size() - prefix.size() - suffix.size()),
                         out);
}

const ReleaseAsset* find_asset(const Release& r, std::string_view prefix,
                               std::string_view suffix) noexcept {
    for (const ReleaseAsset& a : r.assets) {
        Version v;
        if (middle_version(a.name, prefix, suffix, v)) {
            return &a;
        }
    }
    return nullptr;
}

bool is_installed(const std::vector<std::string>& installed, std::string_view tag) {
    return std::find(installed.begin(), installed.end(), tag) != installed.end();
}

// The newest installed version, if any parses.
bool newest_installed(const std::vector<std::string>& installed, Version& out) {
    bool any = false;
    for (const std::string& tag : installed) {
        Version v;
        if (parse_version(tag, v) && (!any || compare_versions(v, out) > 0)) {
            out = v;
            any = true;
        }
    }
    return any;
}

bool listed(const Release& r, bool show_test, bool all_builds) noexcept {
    return (show_test || !r.test) && (all_builds || has_launcher(r));
}

} // namespace

bool parse_releases(std::string_view json, std::vector<Release>& out, std::string& error) {
    Json doc;
    if (!parse_json(json, doc, error)) {
        return false;
    }
    if (doc.kind != Json::Kind::Array) {
        error = "not a list of releases";
        return false;
    }
    std::vector<Release> releases;
    for (const Json& item : doc.items) {
        if (item.kind != Json::Kind::Object || item.flag("draft")) {
            continue;
        }
        Release r;
        r.tag = std::string(item.text("tag_name"));
        if (!parse_version(r.tag, r.version)) {
            continue;
        }
        r.test = item.flag("prerelease");
        r.date = std::string(item.text("published_at").substr(0, 10));
        r.notes = std::string(item.text("body"));
        if (const Json* assets = item.get("assets");
            assets != nullptr && assets->kind == Json::Kind::Array) {
            for (const Json& a : assets->items) {
                if (a.kind == Json::Kind::Object) {
                    r.assets.push_back({std::string(a.text("name")),
                                        std::string(a.text("browser_download_url")),
                                        static_cast<std::int64_t>(a.num("size"))});
                }
            }
        }
        releases.push_back(std::move(r));
    }
    std::stable_sort(releases.begin(), releases.end(), [](const Release& a, const Release& b) {
        return compare_versions(a.version, b.version) > 0;
    });
    out = std::move(releases);
    error.clear();
    return true;
}

const ReleaseAsset* game_download(const Release& r, Platform p) noexcept {
    // The launcher's names start the same way: skip them.
    for (const ReleaseAsset& a : r.assets) {
        Version v;
        if (!a.name.starts_with(kLauncherPrefix) &&
            middle_version(a.name, kGamePrefix, p == Platform::Windows ? kWindowsZip : kLinuxTar,
                           v)) {
            return &a;
        }
    }
    return nullptr;
}

const ReleaseAsset* launcher_download(const Release& r, Platform p) noexcept {
    if (p == Platform::Linux) {
        return find_asset(r, kLauncherPrefix, kLinuxTar);
    }
    const ReleaseAsset* setup = find_asset(r, kLauncherPrefix, kWindowsSetup);
    return setup != nullptr ? setup : find_asset(r, kLauncherPrefix, kWindowsZip);
}

bool launcher_version_of(std::string_view asset_name, Version& out) noexcept {
    for (const std::string_view suffix : {kWindowsSetup, kWindowsZip, kLinuxTar}) {
        if (middle_version(asset_name, kLauncherPrefix, suffix, out)) {
            return true;
        }
    }
    return false;
}

bool has_launcher(const Release& r) noexcept {
    return launcher_download(r, Platform::Windows) != nullptr ||
           launcher_download(r, Platform::Linux) != nullptr;
}

std::vector<VersionEntry> version_list(const std::vector<Release>& releases,
                                       const std::vector<std::string>& installed, bool show_test,
                                       bool all_builds) {
    Version newest{};
    const bool any_installed = newest_installed(installed, newest);
    std::vector<VersionEntry> rows;
    for (const Release& r : releases) {
        const bool mine = is_installed(installed, r.tag);
        if (!mine && !listed(r, show_test, all_builds)) {
            continue;
        }
        VersionEntry e;
        e.tag = r.tag;
        e.version = r.version;
        e.test = r.test;
        e.installed = mine;
        e.fresh = !mine && any_installed && compare_versions(r.version, newest) > 0;
        e.release = &r;
        rows.push_back(std::move(e));
    }
    // Installed versions GitHub doesn't list (gone, or offline with no copy of the list).
    for (const std::string& tag : installed) {
        const bool known = std::any_of(rows.begin(), rows.end(),
                                       [&](const VersionEntry& e) { return e.tag == tag; });
        Version v;
        if (known || !parse_version(tag, v)) {
            continue;
        }
        VersionEntry e;
        e.tag = tag;
        e.version = v;
        e.test = is_test_build(v);
        e.installed = true;
        rows.push_back(std::move(e));
    }
    std::stable_sort(rows.begin(), rows.end(), [](const VersionEntry& a, const VersionEntry& b) {
        return compare_versions(a.version, b.version) > 0;
    });
    return rows;
}

const Release* update_available(const std::vector<Release>& releases,
                                const std::vector<std::string>& installed, bool show_test,
                                bool all_builds) {
    Version newest{};
    const bool any_installed = newest_installed(installed, newest);
    const Release* best = nullptr;
    for (const Release& r : releases) {
        if (!listed(r, show_test, all_builds) ||
            (any_installed && compare_versions(r.version, newest) <= 0)) {
            continue;
        }
        if (best == nullptr || compare_versions(r.version, best->version) > 0) {
            best = &r;
        }
    }
    return best;
}

const Release* launcher_update(const std::vector<Release>& releases, Platform p,
                               const Version& current) {
    const bool any_stable =
        std::any_of(releases.begin(), releases.end(), [](const Release& r) { return !r.test; });
    const Release* best = nullptr;
    Version best_version{};
    for (const Release& r : releases) {
        if (r.test && any_stable) {
            continue; // test builds never update the launcher once a stable release exists
        }
        const ReleaseAsset* a = launcher_download(r, p);
        Version v;
        if (a == nullptr || !launcher_version_of(a->name, v) || compare_versions(v, current) <= 0) {
            continue;
        }
        if (best == nullptr || compare_versions(v, best_version) > 0) {
            best = &r;
            best_version = v;
        }
    }
    return best;
}

} // namespace wof
