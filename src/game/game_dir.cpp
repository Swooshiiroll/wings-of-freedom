#include "game/game_dir.hpp"

#include <SDL3/SDL.h>

#include <cstdio>
#include <string_view>

namespace wof::game {
namespace {

constexpr const char* kAppFolder = "Wings of Freedom";

// A file's text, or false if it can't be read (or isn't text).
bool read_text(const std::string& path, std::string& out) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr) {
        return false;
    }
    out.assign(static_cast<const char*>(data), size);
    SDL_free(data);
    return out.find('\0') == std::string::npos;
}

bool exists(const std::string& path) {
    return SDL_GetPathInfo(path.c_str(), nullptr);
}

} // namespace

GameDir::GameDir(const std::string& override_dir) {
    if (!override_dir.empty()) {
        root_ = override_dir;
        if (root_.back() != '/' && root_.back() != '\\') {
            root_ += '/';
        }
    } else {
        // No organisation folder: the game directory is "Wings of Freedom" itself.
        char* pref = SDL_GetPrefPath("", kAppFolder);
        if (pref == nullptr) {
            SDL_Log("no game directory: %s", SDL_GetError());
            return;
        }
        root_ = pref;
        SDL_free(pref);
    }
    ok_ = SDL_CreateDirectory((root_ + "saves/backups").c_str());
    if (!ok_) {
        SDL_Log("can't make the game directory's saves folder in %s: %s", root_.c_str(),
                SDL_GetError());
    }
}

std::string GameDir::slot_path(const std::string& name) const {
    return root_ + "saves/" + name + ".txt";
}

std::string GameDir::backup_path(const std::string& name) const {
    return root_ + "saves/backups/" + name + ".txt";
}

void GameDir::copy_settings_once(const std::string& exe_dir) const {
    const std::string mine = settings_path();
    const std::string old = exe_dir + "settings.txt";
    if (!ok_ || exists(mine) || !exists(old)) {
        return;
    }
    if (SDL_CopyFile(old.c_str(), mine.c_str())) {
        SDL_Log("settings.txt copied from %s into the game directory", exe_dir.c_str());
    } else {
        SDL_Log("can't copy settings.txt into the game directory: %s", SDL_GetError());
    }
}

std::vector<SlotInfo> GameDir::list_slots() const {
    return list_in(root_ + "saves/");
}

std::vector<SlotInfo> GameDir::list_backups() const {
    return list_in(root_ + "saves/backups/");
}

bool GameDir::has_slot(const std::string& name) const {
    return exists(slot_path(name));
}

bool GameDir::restore(const std::string& name) const {
    const std::string slot = slot_path(name);
    const std::string kept = backup_path(name);
    if (!exists(slot)) {
        // The slot is gone: the backup brings it back.
        if (!SDL_RenamePath(kept.c_str(), slot.c_str())) {
            SDL_Log("can't restore slot %s: %s", name.c_str(), SDL_GetError());
            return false;
        }
        return true;
    }
    // A swap, so restoring again undoes it: the slot steps aside, the backup takes its place, and
    // the slot becomes the backup.
    const std::string aside = slot + ".swap";
    if (!SDL_RenamePath(slot.c_str(), aside.c_str())) {
        SDL_Log("can't restore slot %s: %s", name.c_str(), SDL_GetError());
        return false;
    }
    if (!SDL_RenamePath(kept.c_str(), slot.c_str())) {
        SDL_Log("can't restore slot %s: %s", name.c_str(), SDL_GetError());
        SDL_RenamePath(aside.c_str(), slot.c_str()); // put it back
        return false;
    }
    if (!SDL_RenamePath(aside.c_str(), kept.c_str())) {
        SDL_Log("slot %s restored, but its old state couldn't become the backup: %s", name.c_str(),
                SDL_GetError());
    }
    return true;
}

std::vector<SlotInfo> GameDir::list_in(const std::string& folder) const {
    std::vector<SlotInfo> slots;
    if (!ok_) {
        return slots;
    }
    int count = 0;
    char** files = SDL_GlobDirectory(folder.c_str(), "*.txt", 0, &count);
    if (files == nullptr) {
        return slots;
    }
    for (int i = 0; i < count; ++i) {
        const std::string_view file = files[i];
        if (file.find('/') != std::string_view::npos || file.size() <= 4) {
            continue; // only the folder's own files
        }
        SlotInfo info;
        info.name = std::string(file.substr(0, file.size() - 4));
        std::string text;
        info.readable = read_text(folder + std::string(file), text);
        if (info.readable) {
            Progress g;
            SlotStamp stamp;
            std::string errors;
            from_slot(text, g, stamp, errors); // the list shows what could be read
            info.version = stamp.version;
            info.saved = stamp.saved;
            for (std::size_t n = 0; n < info.points.size(); ++n) {
                info.points[n] = g.nations[n].points;
            }
        }
        slots.push_back(std::move(info));
    }
    SDL_free(files);
    return slots;
}

bool GameDir::load(const std::string& name, Progress& g, const Prices& prices,
                   SlotStamp* stamp_out) const {
    const std::string path = slot_path(name);
    std::string text;
    if (!read_text(path, text)) {
        SDL_Log("can't read %s", path.c_str());
        return false;
    }
    SlotStamp stamp;
    std::string errors;
    if (!from_slot(text, g, stamp, errors, prices)) {
        const std::string kept = path + ".bad";
        SDL_CopyFile(path.c_str(), kept.c_str());
        SDL_Log("slot %s has problems (a copy is kept as %s):\n%s", name.c_str(), kept.c_str(),
                errors.c_str());
    }
    if (stamp_out != nullptr) {
        *stamp_out = stamp;
    }
    return true;
}

bool GameDir::save(const std::string& name, const Progress& g, const std::string& version,
                   const GameRules& rules, bool rules_locked) const {
    const std::string path = slot_path(name);
    SlotStamp stamp;
    stamp.version = version;
    stamp.saved = now_stamp();
    stamp.rules = rules;
    stamp.has_rules = true;
    stamp.rules_locked = rules_locked;
    const std::string text = to_slot(g, stamp);
    const std::string next = path + ".new";
    if (!SDL_SaveFile(next.c_str(), text.data(), text.size()) ||
        !SDL_RenamePath(next.c_str(), path.c_str())) {
        SDL_Log("can't save %s: %s", path.c_str(), SDL_GetError());
        return false;
    }
    return true;
}

bool GameDir::read_file(const std::string& path, std::string& out) const {
    return read_text(path, out);
}

bool GameDir::write_file(const std::string& path, const std::string& text) const {
    const std::string next = path + ".new";
    if (!SDL_SaveFile(next.c_str(), text.data(), text.size()) ||
        !SDL_RenamePath(next.c_str(), path.c_str())) {
        SDL_Log("can't save %s: %s", path.c_str(), SDL_GetError());
        return false;
    }
    return true;
}

std::vector<GameDir::MpSaveFile> GameDir::read_mp_saves() const {
    std::vector<MpSaveFile> out;
    const std::string folder = mp_saves_dir();
    if (!ok_ || !SDL_CreateDirectory(folder.c_str())) {
        return out;
    }
    int count = 0;
    char** files = SDL_GlobDirectory(folder.c_str(), "*.txt", 0, &count);
    if (files == nullptr) {
        return out;
    }
    for (int i = 0; i < count; ++i) {
        const std::string_view file = files[i];
        std::string text;
        if (file.find('/') == std::string_view::npos &&
            read_text(folder + std::string(file), text)) {
            out.push_back({std::string(file), std::move(text)});
        }
    }
    SDL_free(files);
    return out;
}

bool GameDir::remove_mp_save(const std::string& file) const {
    return ok_ && SDL_RemovePath((mp_saves_dir() + file).c_str());
}

void GameDir::keep_bad_mp_save(const std::string& file) const {
    if (ok_) {
        const std::string path = mp_saves_dir() + file;
        SDL_CopyFile(path.c_str(), (path + ".bad").c_str());
    }
}

bool GameDir::has_mp_save(const std::string& file) const {
    return ok_ && exists(mp_saves_dir() + file);
}

bool GameDir::create(const std::string& name, const std::string& version) const {
    // (Its rules changeable until its first campaign run, owner.)
    return save(name, Progress{}, version, default_rules(RulesContext{false, false, false, false}),
                false);
}

bool GameDir::rename(const std::string& from, const std::string& to) const {
    if (!SDL_RenamePath(slot_path(from).c_str(), slot_path(to).c_str())) {
        SDL_Log("can't rename slot %s: %s", from.c_str(), SDL_GetError());
        return false;
    }
    if (exists(backup_path(from))) {
        SDL_RenamePath(backup_path(from).c_str(), backup_path(to).c_str());
    }
    return true;
}

bool GameDir::copy(const std::string& from, const std::string& to) const {
    if (!SDL_CopyFile(slot_path(from).c_str(), slot_path(to).c_str())) {
        SDL_Log("can't copy slot %s: %s", from.c_str(), SDL_GetError());
        return false;
    }
    return true;
}

bool GameDir::remove(const std::string& name) const {
    if (!SDL_RemovePath(slot_path(name).c_str())) {
        SDL_Log("can't delete slot %s: %s", name.c_str(), SDL_GetError());
        return false;
    }
    if (exists(backup_path(name))) {
        SDL_RemovePath(backup_path(name).c_str());
    }
    return true;
}

bool GameDir::backup(const std::string& name) const {
    if (!SDL_CopyFile(slot_path(name).c_str(), backup_path(name).c_str())) {
        SDL_Log("can't back up slot %s: %s", name.c_str(), SDL_GetError());
        return false;
    }
    return true;
}

std::string now_stamp() {
    SDL_Time ticks = 0;
    SDL_DateTime t{};
    if (!SDL_GetCurrentTime(&ticks) || !SDL_TimeToDateTime(ticks, &t, true)) {
        return "";
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d %02d:%02d", t.year, t.month, t.day, t.hour,
                  t.minute);
    return buf;
}

} // namespace wof::game
