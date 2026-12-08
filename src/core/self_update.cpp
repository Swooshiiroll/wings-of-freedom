#include "core/self_update.hpp"

namespace wof {
namespace {

std::string_view trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) {
        s.remove_prefix(1);
    }
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) {
        s.remove_suffix(1);
    }
    return s;
}

} // namespace

InstallMode install_mode_of(std::string_view installed_txt) {
    InstallMode mode = InstallMode::Portable;
    while (!installed_txt.empty()) {
        const std::size_t end = installed_txt.find('\n');
        const std::string_view line = trim(
            installed_txt.substr(0, end == std::string_view::npos ? installed_txt.size() : end));
        installed_txt.remove_prefix(end == std::string_view::npos ? installed_txt.size() : end + 1);
        const std::size_t eq = line.find('=');
        if (line.empty() || line.front() == '#' || eq == std::string_view::npos ||
            trim(line.substr(0, eq)) != "mode") {
            continue;
        }
        const std::string_view value = trim(line.substr(eq + 1));
        mode = value == "user"  ? InstallMode::JustMe
               : value == "all" ? InstallMode::AllUsers
                                : InstallMode::Portable;
    }
    return mode;
}

const ReleaseAsset* self_update_download(const Release& r, Platform p) noexcept {
    const ReleaseAsset* a = launcher_download(r, p);
    if (a == nullptr) {
        return nullptr;
    }
    const std::string_view name = a->name;
    const bool fits =
        p == Platform::Windows ? name.ends_with("-setup.exe") : name.ends_with(".tar.gz");
    return fits ? a : nullptr;
}

const ReleaseAsset* launcher_update(const Release& latest, Platform p,
                                    const Version& current) noexcept {
    if (!latest.tag.starts_with(kLauncherTagPrefix)) {
        return nullptr;
    }
    const ReleaseAsset* a = self_update_download(latest, p);
    Version v;
    if (a == nullptr || !launcher_version_of(a->name, v) || compare_versions(v, current) <= 0) {
        return nullptr;
    }
    return a;
}

std::vector<std::string> self_update_command(Platform p, InstallMode m, const std::string& download,
                                             const std::string& unpacked) {
    if (p == Platform::Windows) {
        // Inno Setup: silent, the same install as before, then the launcher again
        // (tools/installer/launcher.iss, /RELAUNCH). For all users Windows asks for admin.
        return {download,
                "/VERYSILENT",
                "/SUPPRESSMSGBOXES",
                "/NORESTART",
                m == InstallMode::AllUsers ? "/ALLUSERS" : "/CURRENTUSER",
                "/RELAUNCH"};
    }
    return {"/bin/sh", unpacked + "install.sh", "--quiet", "--relaunch"};
}

} // namespace wof
