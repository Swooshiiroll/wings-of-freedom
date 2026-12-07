#include "launcher/files.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <string_view>

namespace wof::launcher {
namespace {

constexpr int kKeptLogs = 4; // numbered ones, besides latest.txt: the last 5 runs

SDL_EnumerationResult SDLCALL collect_entry(void* names, const char* /*folder*/, const char* name) {
    static_cast<std::vector<std::string>*>(names)->emplace_back(name);
    return SDL_ENUM_CONTINUE;
}

} // namespace

Platform this_platform() {
    return std::string_view(SDL_GetPlatform()) == "Windows" ? Platform::Windows : Platform::Linux;
}

const char* game_program(Platform p) noexcept {
    return p == Platform::Windows ? "WingsOfFreedom.exe" : "WingsOfFreedom";
}

const char* launcher_program(Platform p) noexcept {
    return p == Platform::Windows ? "WingsOfFreedomLauncher.exe" : "WingsOfFreedomLauncher";
}

bool path_exists(const std::string& path) {
    return SDL_GetPathInfo(path.c_str(), nullptr);
}

std::int64_t file_size(const std::string& path) {
    SDL_PathInfo info{};
    if (!SDL_GetPathInfo(path.c_str(), &info) || info.type != SDL_PATHTYPE_FILE) {
        return -1;
    }
    return static_cast<std::int64_t>(info.size);
}

bool read_file(const std::string& path, std::string& out) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr) {
        return false;
    }
    out.assign(static_cast<const char*>(data), size);
    SDL_free(data);
    return true;
}

bool write_file(const std::string& path, const std::string& text) {
    const std::string next = path + ".new";
    if (!SDL_SaveFile(next.c_str(), text.data(), text.size()) ||
        !SDL_RenamePath(next.c_str(), path.c_str())) {
        SDL_Log("can't write %s: %s", path.c_str(), SDL_GetError());
        return false;
    }
    return true;
}

std::vector<std::string> folder_entries(const std::string& folder) {
    std::vector<std::string> names;
    if (!SDL_EnumerateDirectory(folder.c_str(), collect_entry, &names)) {
        names.clear();
    }
    std::sort(names.begin(), names.end());
    return names;
}

bool remove_tree(const std::string& path) {
    SDL_PathInfo info{};
    if (!SDL_GetPathInfo(path.c_str(), &info)) {
        return true; // nothing there
    }
    bool ok = true;
    if (info.type == SDL_PATHTYPE_DIRECTORY) {
        for (const std::string& name : folder_entries(path)) {
            ok = remove_tree(path + "/" + name) && ok;
        }
    }
    if (!SDL_RemovePath(path.c_str())) {
        SDL_Log("can't delete %s: %s", path.c_str(), SDL_GetError());
        ok = false;
    }
    return ok;
}

std::vector<std::string> installed_versions(const std::string& versions, Platform p) {
    std::vector<std::string> tags;
    for (const std::string& name : folder_entries(versions)) {
        Version v;
        if (!name.ends_with(".part") && parse_version(name, v) &&
            file_size(versions + name + "/" + game_program(p)) >= 0) {
            tags.push_back(name);
        }
    }
    return tags;
}

void clean_parts(const std::string& versions) {
    for (const std::string& name : folder_entries(versions)) {
        if (name.ends_with(".part")) {
            SDL_Log("removing %s, left by an install or delete that didn't finish", name.c_str());
            remove_tree(versions + name);
        }
    }
}

void rotate_logs(const std::string& logs) {
    const auto numbered = [&](int n) { return logs + std::to_string(n) + ".txt"; };
    SDL_RemovePath(numbered(kKeptLogs).c_str());
    for (int n = kKeptLogs - 1; n >= 1; --n) {
        if (path_exists(numbered(n))) {
            SDL_RenamePath(numbered(n).c_str(), numbered(n + 1).c_str());
        }
    }
    if (path_exists(logs + "latest.txt")) {
        SDL_RenamePath((logs + "latest.txt").c_str(), numbered(1).c_str());
    }
}

std::string file_url(const std::string& path) {
    std::string url = "file://";
    if (!path.starts_with("/")) {
        url += "/"; // C:/...
    }
    for (const char c : path) {
        if (c == '\\') {
            url += '/';
        } else if (c == ' ') {
            url += "%20";
        } else {
            url += c;
        }
    }
    return url;
}

std::string absolute_path(const std::string& path) {
    const bool absolute = path.starts_with("/") || path.starts_with("\\") ||
                          (path.size() > 1 && path[1] == ':'); // C:\ or C:/
    if (absolute || path.empty()) {
        return path;
    }
    char* here = SDL_GetCurrentDirectory(); // ends in a separator
    if (here == nullptr) {
        return path;
    }
    std::string full = std::string(here) + path;
    SDL_free(here);
    return full;
}

} // namespace wof::launcher
