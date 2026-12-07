#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/releases.hpp"

namespace wof::launcher {

// The launcher's files in the game directory (design/launcher.md, The game directory):
// versions/<tag>/ for each installed version, logs/, launcher.txt and releases.json.

// This computer's: "Windows" from SDL_GetPlatform picks the Windows downloads, anything else Linux.
[[nodiscard]] Platform this_platform();
// The game's program in a version's folder.
[[nodiscard]] const char* game_program(Platform p) noexcept;
// The launcher's own program.
[[nodiscard]] const char* launcher_program(Platform p) noexcept;

[[nodiscard]] bool path_exists(const std::string& path);
// A file's size in bytes, -1 if there's none.
[[nodiscard]] std::int64_t file_size(const std::string& path);
bool read_file(const std::string& path, std::string& out);
// Writes beside it first, then moves it into place.
bool write_file(const std::string& path, const std::string& text);

// The names of what's directly in a folder.
[[nodiscard]] std::vector<std::string> folder_entries(const std::string& folder);
// Deletes a file, or a folder and everything in it. (Only for the launcher's own folders: the
// versions it unpacked.)
bool remove_tree(const std::string& path);

// The tags of the installed versions: folders in `versions` (ending in a separator) that hold
// the game's program. A folder broken by hand, without it, isn't one.
[[nodiscard]] std::vector<std::string> installed_versions(const std::string& versions, Platform p);
// What an interrupted install or delete left: versions/*.part.
void clean_parts(const std::string& versions);

// Before a run: logs/latest.txt becomes 1.txt, 1.txt 2.txt and so on; the last 5 runs are kept.
void rotate_logs(const std::string& logs);

// A folder as a file:/// address for SDL_OpenURL.
[[nodiscard]] std::string file_url(const std::string& path);

// `path` from the launcher's working folder, if it isn't absolute already: the game runs from
// its own folder, and is handed paths that must still mean the same place.
[[nodiscard]] std::string absolute_path(const std::string& path);

} // namespace wof::launcher
