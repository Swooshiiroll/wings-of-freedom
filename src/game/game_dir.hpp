#pragma once

#include <string>
#include <vector>

#include "core/coop_saves.hpp"
#include "core/progress.hpp"
#include "core/slots.hpp"

namespace wof::game {

// The game directory (design/launcher.md, design/saves.md): %APPDATA%\Wings of Freedom\ on
// Windows, ~/.local/share/Wings of Freedom/ on Linux. It holds the save slots (saves/<name>.txt,
// their backups in saves/backups/) and settings.txt, shared by every installed version. The
// files are read and written here; what they mean is core/slots.hpp.
class GameDir {
  public:
    // `override_dir` (--game-dir, for tests) or SDL's per-user folder. Makes saves/ and
    // saves/backups/; ok() is false if that can't be done.
    explicit GameDir(const std::string& override_dir);

    [[nodiscard]] bool ok() const noexcept { return ok_; }
    [[nodiscard]] const std::string& root() const noexcept { return root_; } // ends in a separator
    [[nodiscard]] std::string settings_path() const { return root_ + "settings.txt"; }
    // Who you are in multiplayer (core/mp_files.hpp, design/multiplayer.md).
    [[nodiscard]] std::string multiplayer_path() const { return root_ + "multiplayer.txt"; }
    // Join's saved servers (core/mp_files.hpp to_servers, #388).
    [[nodiscard]] std::string servers_path() const { return root_ + "servers.txt"; }
    // A text file read whole (false if it's missing or isn't text); and one written beside itself
    // first, then moved into place, so a crash can't lose it.
    [[nodiscard]] bool read_file(const std::string& path, std::string& out) const;
    bool write_file(const std::string& path, const std::string& text) const;

    // A host's players' files (design/multiplayer.md, Players, names and saves): one for each
    // player who has played, named by their key (core/mp_files.hpp), in `folder`: a co-op save's
    // pilots/ (design/coop_saves.md; the files loose in mp_saves/, from before co-op saves, are no
    // longer read, owner). Each file's name and text (the folder is made if it isn't there).
    struct MpSaveFile {
        std::string file;
        std::string text;
    };
    [[nodiscard]] std::vector<MpSaveFile> read_mp_saves(const std::string& folder) const;
    // Removes one, by its file name (a save handed to a new key moves to its new name).
    bool remove_mp_save(const std::string& folder, const std::string& file) const;
    // Keeps a copy of one beside it (<file>.bad), before what wasn't understood in it is lost.
    void keep_bad_mp_save(const std::string& folder, const std::string& file) const;
    [[nodiscard]] bool has_mp_save(const std::string& folder, const std::string& file) const;

    // Co-op saves (design/coop_saves.md): mp_saves/coop/<name>/, its save.txt
    // (core/coop_saves.hpp) and pilots/; their backups in mp_saves/backups/coop/<name>/ (owner:
    // multiplayer saves in mp_saves/<game type>/, a backup outside them so no save name is theirs).
    [[nodiscard]] std::string coop_dir(const std::string& name) const;
    [[nodiscard]] std::string coop_pilots(const std::string& name) const;
    // Once, at start: co-op saves (and backups) of test builds pre.21 and pre.22, in coop_saves/
    // and coop_backups/, moved to their places in mp_saves/ (owner).
    void move_old_coop_saves() const;
    // Every co-op save, as the list shows it (unsorted): its pilots and best wave too.
    [[nodiscard]] std::vector<SlotInfo> list_coop() const;
    [[nodiscard]] bool has_coop(const std::string& name) const;
    // Reads save.txt. False if it can't be read; problems are logged, and a copy kept
    // (save.txt.bad).
    bool load_coop(const std::string& name, CoopSave& s) const;
    // Writes save.txt, stamped with `version` and the time now.
    bool save_coop(const std::string& name, CoopSave& s, const std::string& version) const;
    // A new co-op save on the default rules, with no pilots yet.
    bool create_coop(const std::string& name, const std::string& version) const;
    bool rename_coop(const std::string& from, const std::string& to) const; // its backup along
    bool copy_coop(const std::string& from, const std::string& to) const;   // everything in it
    bool remove_coop(const std::string& name) const;                        // and its backup
    bool backup_coop(const std::string& name) const; // replaces its backup with it
    [[nodiscard]] std::string slot_path(const std::string& name) const;
    [[nodiscard]] std::string backup_path(const std::string& name) const;

    // settings.txt from beside the game (an old install) is copied in once, when the game
    // directory has none yet.
    void copy_settings_once(const std::string& exe_dir) const;

    // Every slot, as the list shows it (unsorted).
    [[nodiscard]] std::vector<SlotInfo> list_slots() const;
    // Every backup in saves/backups/, read the same way (the launcher's Saves page).
    [[nodiscard]] std::vector<SlotInfo> list_backups() const;
    [[nodiscard]] bool has_slot(const std::string& name) const;
    // Swaps a slot and its backup, so restoring again undoes it (design/saves.md, Backups); a
    // backup whose slot is gone becomes the slot.
    bool restore(const std::string& name) const;
    // Reads a slot. Problems are logged, and a copy of a slot that wasn't fully understood is
    // kept beside it (<name>.txt.bad), as the next save would drop what wasn't. A slot from
    // before the real fits has its upgrades refunded at `prices` (#267). `stamp`, if given, gets
    // the slot's stamp and game rules (#361; has_rules false for a slot from before them).
    bool load(const std::string& name, Progress& g, const Prices& prices,
              SlotStamp* stamp = nullptr) const;
    // Writes a slot stamped with `version` and the time now, with its game rules (#361): beside it
    // first, then moved into place, so a crash can't lose it.
    bool save(const std::string& name, const Progress& g, const std::string& version,
              const GameRules& rules, bool rules_locked) const;

    // A new slot: an empty campaign on the default rules (owner, #361).
    bool create(const std::string& name, const std::string& version) const;
    bool rename(const std::string& from, const std::string& to) const; // its backup goes along
    bool copy(const std::string& from, const std::string& to) const;   // the slot alone
    bool remove(const std::string& name) const;                        // and its backup
    bool backup(const std::string& name) const; // replaces the slot's backup with it

  private:
    // The slot files in `folder` (ending in a separator).
    [[nodiscard]] std::vector<SlotInfo> list_in(const std::string& folder) const;
    // The co-op saves' folder, and their backups' (each ending in a separator).
    [[nodiscard]] std::string coop_root() const;
    [[nodiscard]] std::string coop_backups() const;

    std::string root_;
    bool ok_ = false;
};

// The local time now, as slots record it: "2026-12-07 14:32".
[[nodiscard]] std::string now_stamp();

} // namespace wof::game
