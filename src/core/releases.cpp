#include "core/releases.hpp"

#include <algorithm>
#include <utility>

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

// The newest installed version, if any parses; with `skip_tests`, the newest STABLE or FIX build.
bool newest_installed(const std::vector<std::string>& installed, Version& out, bool skip_tests) {
    bool any = false;
    for (const std::string& tag : installed) {
        Version v;
        if (parse_version(tag, v) && !(skip_tests && release_type(v) == ReleaseType::Test) &&
            (!any || compare_versions(v, out) > 0)) {
            out = v;
            any = true;
        }
    }
    return any;
}

// What a STABLE or FIX must be newer than to be offered, and marked NEW (owner, #386): the newest
// installed STABLE or FIX, so installed test builds don't count; but with none of those
// installed, the newest installed test build, so an older stable is never offered over it. False
// with nothing installed.
bool update_floor(const std::vector<std::string>& installed, Version& out) {
    return newest_installed(installed, out, true) || newest_installed(installed, out, false);
}

bool listed(const Release& r, const ShownTypes& shown, bool all_builds) noexcept {
    return shows(shown, r.type) && (all_builds || compare_versions(r.version, kOldestListed) >= 0);
}

// One release object, whatever its tag (the version is left to the caller). False for a draft.
bool read_release(const Json& item, Release& r) {
    if (item.kind != Json::Kind::Object || item.flag("draft")) {
        return false;
    }
    r.tag = std::string(item.text("tag_name"));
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
    return true;
}

} // namespace

bool parse_release(std::string_view json, Release& out, std::string& error) {
    Json doc;
    if (!parse_json(json, doc, error)) {
        return false;
    }
    Release r;
    if (doc.kind != Json::Kind::Object || !read_release(doc, r)) {
        error = "not a release";
        return false;
    }
    std::string_view tag = r.tag;
    if (tag.starts_with(kLauncherTagPrefix)) {
        tag.remove_prefix(kLauncherTagPrefix.size() - 1); // keep the "v"
    }
    if (!parse_version(tag, r.version)) {
        error = "the release's tag isn't a version: " + r.tag;
        return false;
    }
    r.type = release_type(r.version);
    out = std::move(r);
    error.clear();
    return true;
}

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
        Release r;
        if (!read_release(item, r) || !parse_version(r.tag, r.version)) {
            continue;
        }
        // A tag already read is left out (#386): pages joined from GitHub can repeat one when a
        // release comes out between them, and a short read is topped up from the kept copy.
        if (std::any_of(releases.begin(), releases.end(),
                        [&](const Release& seen) { return seen.tag == r.tag; })) {
            continue;
        }
        // The type is the tag's (#386): a fix is a full release, and a test build is tagged -pre.N
        // whatever GitHub's pre-release flag says.
        r.type = release_type(r.version);
        releases.push_back(std::move(r));
    }
    std::stable_sort(releases.begin(), releases.end(), [](const Release& a, const Release& b) {
        return compare_versions(a.version, b.version) > 0;
    });
    out = std::move(releases);
    error.clear();
    return true;
}

int releases_on_page(std::string_view json) {
    Json doc;
    std::string error;
    if (!parse_json(json, doc, error) || doc.kind != Json::Kind::Array) {
        return -1;
    }
    return static_cast<int>(doc.items.size());
}

std::string join_release_pages(const std::vector<std::string>& pages) {
    std::string out = "[";
    bool any = false;
    for (const std::string& page : pages) {
        if (releases_on_page(page) <= 0) {
            continue; // not a list, or an empty one
        }
        // Between the page's own brackets: its releases, as GitHub wrote them.
        const auto open = page.find('[');
        const auto close = page.rfind(']');
        out += any ? "," : "";
        out += page.substr(open + 1, close - open - 1);
        any = true;
    }
    out += "]";
    return out;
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

std::vector<VersionEntry> version_list(const std::vector<Release>& releases,
                                       const std::vector<std::string>& installed,
                                       const ShownTypes& shown, bool all_builds) {
    Version newest{};
    const bool any_installed = newest_installed(installed, newest, false);
    Version floor{}; // what a STABLE or FIX must be newer than (update_floor)
    const bool any_floor = update_floor(installed, floor);
    std::vector<VersionEntry> rows;
    for (const Release& r : releases) {
        const bool mine = is_installed(installed, r.tag);
        if (!mine && !listed(r, shown, all_builds)) {
            continue;
        }
        VersionEntry e;
        e.tag = r.tag;
        e.version = r.version;
        e.type = r.type;
        e.installed = mine;
        e.fresh = !mine && (r.type == ReleaseType::Test
                                ? any_installed && compare_versions(r.version, newest) > 0
                                : any_floor && compare_versions(r.version, floor) > 0);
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
        e.type = release_type(v);
        e.installed = true;
        rows.push_back(std::move(e));
    }
    std::stable_sort(rows.begin(), rows.end(), [](const VersionEntry& a, const VersionEntry& b) {
        return compare_versions(a.version, b.version) > 0;
    });
    return rows;
}

const Release* update_available(const std::vector<Release>& releases,
                                const std::vector<std::string>& installed, const ShownTypes& shown,
                                bool all_builds) {
    Version floor{};
    const bool any_floor = update_floor(installed, floor);
    const Release* best = nullptr;
    for (const Release& r : releases) {
        if (r.type == ReleaseType::Test || !listed(r, shown, all_builds) ||
            (any_floor && compare_versions(r.version, floor) <= 0)) {
            continue;
        }
        if (best == nullptr || compare_versions(r.version, best->version) > 0) {
            best = &r;
        }
    }
    return best;
}

} // namespace wof
