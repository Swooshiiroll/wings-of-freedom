#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace wof::game {

// The game's files beside it (design/sound.md, Everything is synthesized): the build copies
// assets/ next to the executable, and a file of the same name in custom/ takes its place
// (custom/damage/, custom/sound/, custom/music/), so the owner's tweaks live there and updates
// leave them alone. `base` is the executable's folder (SDL_GetBasePath, ending in its separator).

// The file to read for `name` in `folder` ("sound"): base/custom/folder/name if it's there, else
// base/assets/folder/name.
[[nodiscard]] std::string asset_file(const std::string& base, std::string_view folder,
                                     std::string_view name);

// The names of the files in base/assets/folder ending in `ending` (".txt"), sorted, without
// `ending`: "engine-default". Only assets/ is listed; a custom/ file only stands in for one.
[[nodiscard]] std::vector<std::string> asset_names(const std::string& base, std::string_view folder,
                                                   std::string_view ending);

} // namespace wof::game
