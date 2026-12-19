#include "game/asset_path.hpp"

#include <SDL3/SDL.h>

#include <algorithm>

namespace wof::game {

std::string asset_file(const std::string& base, std::string_view folder, std::string_view name) {
    const std::string at = std::string(folder) + "/" + std::string(name);
    const std::string custom = base + "custom/" + at;
    if (SDL_GetPathInfo(custom.c_str(), nullptr)) {
        return custom;
    }
    return base + "assets/" + at;
}

std::vector<std::string> asset_names(const std::string& base, std::string_view folder,
                                     std::string_view ending) {
    std::vector<std::string> names;
    const std::string dir = base + "assets/" + std::string(folder);
    const std::string pattern = "*" + std::string(ending);
    int count = 0;
    char** found = SDL_GlobDirectory(dir.c_str(), pattern.c_str(), 0, &count);
    if (found == nullptr) {
        return names; // no such folder: nothing in it
    }
    for (int i = 0; i < count; ++i) {
        const std::string_view file = found[i];
        // (only the folder's own files, not those in folders inside it)
        if (file.size() > ending.size() && file.ends_with(ending) &&
            file.find_first_of("/\\") == std::string_view::npos) {
            names.emplace_back(file.substr(0, file.size() - ending.size()));
        }
    }
    SDL_free(found);
    std::sort(names.begin(), names.end());
    return names;
}

} // namespace wof::game
