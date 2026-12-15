#include "game/game_dir.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <string_view>
#include <vector>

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

// Every entry under `dir` (ending in a separator), deepest first: its files and folders, by their
// paths relative to it.
std::vector<std::string> tree_of(const std::string& dir) {
    std::vector<std::string> out;
    int count = 0;
    char** entries = SDL_GlobDirectory(dir.c_str(), nullptr, 0, &count);
    if (entries == nullptr) {
        return out;
    }
    for (int i = 0; i < count; ++i) {
        out.emplace_back(entries[i]);
    }
    SDL_free(entries);
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) {
        return a.size() > b.size(); // a path inside a folder is longer than the folder's
    });
    return out;
}

// A glob entry inside a subfolder: an unfiltered SDL_GlobDirectory lists the whole tree, by
// paths with the platform's separator (a backslash on Windows).
bool nested(std::string_view entry) {
    return entry.find_first_of("/\\") != std::string_view::npos;
}

bool is_folder(const std::string& path) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo(path.c_str(), &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

// The names in `dir` (ending in a separator), its own files and folders only: not the tree.
std::vector<std::string> names_in(const std::string& dir) {
    std::vector<std::string> names;
    const auto each = [](void* data, const char*, const char* entry) {
        static_cast<std::vector<std::string>*>(data)->emplace_back(entry);
        return SDL_ENUM_CONTINUE;
    };
    if (!SDL_EnumerateDirectory(dir.c_str(), each, &names)) {
        names.clear();
    }
    return names;
}

// A folder and everything in it, gone.
bool remove_tree(const std::string& dir) {
    bool ok = true;
    for (const std::string& entry : tree_of(dir)) {
        ok = SDL_RemovePath((dir + entry).c_str()) && ok;
    }
    return SDL_RemovePath(dir.c_str()) && ok;
}

// A folder and everything in it, copied to `to` (which mustn't exist yet).
bool copy_tree(const std::string& from, const std::string& to) {
    if (!SDL_CreateDirectory(to.c_str())) {
        return false;
    }
    std::vector<std::string> entries = tree_of(from);
    std::reverse(entries.begin(), entries.end()); // a folder before what's in it
    bool ok = true;
    for (const std::string& entry : entries) {
        const std::string src = from + entry;
        const std::string dst = to + entry;
        ok = (is_folder(src) ? SDL_CreateDirectory(dst.c_str())
                             : SDL_CopyFile(src.c_str(), dst.c_str())) &&
             ok;
    }
    return ok;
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

std::vector<GameDir::MpSaveFile> GameDir::read_mp_saves(const std::string& folder) const {
    std::vector<MpSaveFile> out;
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

bool GameDir::remove_mp_save(const std::string& folder, const std::string& file) const {
    return ok_ && SDL_RemovePath((folder + file).c_str());
}

void GameDir::keep_bad_mp_save(const std::string& folder, const std::string& file) const {
    if (ok_) {
        const std::string path = folder + file;
        SDL_CopyFile(path.c_str(), (path + ".bad").c_str());
    }
}

bool GameDir::has_mp_save(const std::string& folder, const std::string& file) const {
    return ok_ && exists(folder + file);
}

bool GameDir::create(const std::string& name, const std::string& version) const {
    // (Its rules changeable until its first campaign run, owner.)
    return save(name, Progress{}, version,
                default_rules(RulesContext{false, false, false, false, false}), false);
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

// --- Co-op saves (design/coop_saves.md) ----------------------------------------------------

std::string GameDir::coop_root() const {
    return root_ + "mp_saves/coop/";
}

std::string GameDir::coop_backups() const {
    return root_ + "mp_saves/backups/coop/";
}

std::string GameDir::coop_dir(const std::string& name) const {
    return coop_root() + name + "/";
}

std::string GameDir::coop_pilots(const std::string& name) const {
    return coop_dir(name) + "pilots/";
}

void GameDir::move_old_coop_saves() const {
    // Test builds pre.21 and pre.22 kept them in coop_saves/ and coop_backups/: moved once (owner,
    // 2026-12-15), each save whole. One whose name is taken here already stays where it was, and so
    // does its old folder then; and so does its backup, which would otherwise sit beside another
    // save of that name.
    const std::string old_saves = root_ + "coop_saves/";
    const auto move_all = [&old_saves](const std::string& from, const std::string& to) {
        if (!is_folder(from)) {
            return;
        }
        if (!SDL_CreateDirectory(to.c_str())) {
            SDL_Log("can't move %s to %s: %s", from.c_str(), to.c_str(), SDL_GetError());
            return;
        }
        for (const std::string& name : names_in(from)) {
            if (!is_folder(from + name)) {
                continue;
            }
            if (from != old_saves && is_folder(old_saves + name)) {
                continue; // a backup whose save stayed behind stays with it
            }
            if (exists(to + name)) {
                SDL_Log("co-op save %s is in %s already: the one in %s is left there", name.c_str(),
                        to.c_str(), from.c_str());
            } else if (!SDL_RenamePath((from + name).c_str(), (to + name).c_str())) {
                SDL_Log("can't move co-op save %s to %s: %s", name.c_str(), to.c_str(),
                        SDL_GetError());
            } else {
                SDL_Log("co-op save %s moved to %s", name.c_str(), to.c_str());
            }
        }
        (void)SDL_RemovePath(from.c_str()); // only once it's empty
    };
    if (ok_) {
        move_all(old_saves, coop_root()); // the saves first: a backup follows only a moved save
        move_all(root_ + "coop_backups/", coop_backups());
    }
}

std::vector<SlotInfo> GameDir::list_coop() const {
    std::vector<SlotInfo> saves;
    const std::string folder = coop_root();
    if (!ok_ || !SDL_CreateDirectory(folder.c_str())) {
        return saves;
    }
    // Its own folders only (not the tree): each a save, if the game could have named it so (a
    // folder made by hand with a longer name would break the lobby's message, #361).
    for (const std::string& name : names_in(folder)) {
        if (!is_folder(folder + name) || check_slot_name(name, {}) != NameProblem::None) {
            continue;
        }
        SlotInfo info;
        info.name = name;
        CoopSave s;
        std::string text;
        std::string errors;
        info.readable = read_text(coop_dir(name) + "save.txt", text);
        if (info.readable) {
            (void)from_coop_save(text, s, errors); // the list shows what could be read
            info.version = s.stamp.version;
            info.saved = s.stamp.saved;
            info.best_wave = s.best_wave;
        }
        int pilots = 0;
        char** files = SDL_GlobDirectory(coop_pilots(name).c_str(), "*.txt", 0, &pilots);
        info.pilots = 0;
        for (int k = 0; files != nullptr && k < pilots; ++k) {
            info.pilots += nested(files[k]) ? 0 : 1;
        }
        SDL_free(files);
        saves.push_back(std::move(info));
    }
    return saves;
}

bool GameDir::has_coop(const std::string& name) const {
    return ok_ && exists(coop_dir(name) + "save.txt");
}

bool GameDir::load_coop(const std::string& name, CoopSave& s) const {
    const std::string path = coop_dir(name) + "save.txt";
    std::string text;
    if (!read_text(path, text)) {
        SDL_Log("can't read %s", path.c_str());
        return false;
    }
    CoopSave read;
    std::string errors;
    if (!from_coop_save(text, read, errors)) {
        const std::string kept = path + ".bad";
        SDL_CopyFile(path.c_str(), kept.c_str());
        SDL_Log("co-op save %s has problems (a copy is kept as %s):\n%s", name.c_str(),
                kept.c_str(), errors.c_str());
    }
    s = read;
    return true;
}

bool GameDir::save_coop(const std::string& name, CoopSave& s, const std::string& version) const {
    s.stamp.version = version;
    s.stamp.saved = now_stamp();
    return ok_ && SDL_CreateDirectory(coop_pilots(name).c_str()) &&
           write_file(coop_dir(name) + "save.txt", to_coop_save(s));
}

bool GameDir::create_coop(const std::string& name, const std::string& version) const {
    CoopSave fresh; // the default rules, changeable until its first battle (owner)
    return save_coop(name, fresh, version);
}

bool GameDir::rename_coop(const std::string& from, const std::string& to) const {
    // Never onto another save (a case-only rename is the same folder on Windows).
    if (exists(coop_dir(to)) && !same_name(from, to)) {
        SDL_Log("can't rename co-op save %s: %s is taken", from.c_str(), to.c_str());
        return false;
    }
    if (!SDL_RenamePath(coop_dir(from).c_str(), coop_dir(to).c_str())) {
        SDL_Log("can't rename co-op save %s: %s", from.c_str(), SDL_GetError());
        return false;
    }
    const std::string kept = coop_backups();
    if (exists(kept + from)) {
        SDL_RenamePath((kept + from).c_str(), (kept + to).c_str());
    }
    return true;
}

bool GameDir::copy_coop(const std::string& from, const std::string& to) const {
    if (exists(coop_dir(to))) {
        SDL_Log("can't copy co-op save %s: %s is taken", from.c_str(), to.c_str());
        return false;
    }
    if (!has_coop(from) || !copy_tree(coop_dir(from), coop_dir(to))) {
        SDL_Log("can't copy co-op save %s: %s", from.c_str(), SDL_GetError());
        (void)remove_tree(coop_dir(to)); // no half copy left to look like a save
        return false;
    }
    return true;
}

bool GameDir::remove_coop(const std::string& name) const {
    if (!remove_tree(coop_dir(name))) {
        SDL_Log("can't delete co-op save %s: %s", name.c_str(), SDL_GetError());
        return false;
    }
    const std::string kept = coop_backups() + name + "/";
    if (exists(kept)) {
        (void)remove_tree(kept);
    }
    return true;
}

bool GameDir::backup_coop(const std::string& name) const {
    const std::string folder = coop_backups();
    const std::string kept = folder + name + "/";
    if (!SDL_CreateDirectory(folder.c_str()) || (exists(kept) && !remove_tree(kept)) ||
        !copy_tree(coop_dir(name), kept)) {
        SDL_Log("can't back up co-op save %s: %s", name.c_str(), SDL_GetError());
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
