#pragma once

#include <string>
#include <vector>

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
    [[nodiscard]] std::string slot_path(const std::string& name) const;
    [[nodiscard]] std::string backup_path(const std::string& name) const;

    // settings.txt from beside the game (an old install) is copied in once, when the game
    // directory has none yet.
    void copy_settings_once(const std::string& exe_dir) const;

    // Every slot, as the list shows it (unsorted).
    [[nodiscard]] std::vector<SlotInfo> list_slots() const;
    // Reads a slot. Problems are logged, and a copy of a slot that wasn't fully understood is
    // kept beside it (<name>.txt.bad), as the next save would drop what wasn't.
    bool load(const std::string& name, Progress& g) const;
    // Writes a slot stamped with `version` and the time now: beside it first, then moved into
    // place, so a crash can't lose it.
    bool save(const std::string& name, const Progress& g, const std::string& version) const;

    bool create(const std::string& name, const std::string& version) const;
    bool rename(const std::string& from, const std::string& to) const; // its backup goes along
    bool copy(const std::string& from, const std::string& to) const;   // the slot alone
    bool remove(const std::string& name) const;                        // and its backup
    bool backup(const std::string& name) const; // replaces the slot's backup with it

  private:
    std::string root_;
    bool ok_ = false;
};

// The local time now, as slots record it: "2026-12-07 14:32".
[[nodiscard]] std::string now_stamp();

} // namespace wof::game
