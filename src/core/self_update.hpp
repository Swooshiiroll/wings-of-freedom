#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/releases.hpp"

namespace wof {

// The launcher updating itself (design/launcher.md, The launcher updates itself): only an
// installed launcher does, from its installer; a portable copy (unpacked from a zip, or run from
// the build) leaves that to whoever put it there.

enum class InstallMode : std::uint8_t {
    Portable, // no installed.txt beside the launcher
    JustMe,   // installed for one user: updates silently
    AllUsers, // installed for everyone: Windows asks for admin to update
};

// installed.txt, which the installers write beside the launcher: "mode = user" or "mode = all"
// (# comments and blank lines skipped). Anything else is Portable.
[[nodiscard]] InstallMode install_mode_of(std::string_view installed_txt);

// The download an update installs from: the setup on Windows, the tar.gz (with install.sh) on
// Linux. nullptr if the release has none (a portable zip can't update an installed launcher).
[[nodiscard]] const ReleaseAsset* self_update_download(const Release& r, Platform p) noexcept;

// The update to install, if any (design/launcher.md, The launcher's own releases): `latest` is
// GitHub's Latest release, which is always the launcher's. Its download (above) when it's a
// launcher release (launcher-vX.Y.Z) whose launcher is newer than `current`; nullptr when it
// isn't one, isn't newer, or has none for the platform.
[[nodiscard]] const ReleaseAsset* launcher_update(const Release& latest, Platform p,
                                                  const Version& current) noexcept;

// The command that installs the update and starts the new launcher, run detached while the
// launcher closes. `download` is the setup (Windows); `unpacked` is the folder the tar.gz went
// into, ending in a separator (Linux).
[[nodiscard]] std::vector<std::string> self_update_command(Platform p, InstallMode m,
                                                           const std::string& download,
                                                           const std::string& unpacked);

} // namespace wof
