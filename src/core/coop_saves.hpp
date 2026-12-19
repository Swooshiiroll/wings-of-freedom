#pragma once

#include <string>
#include <string_view>

#include "core/slots.hpp"

namespace wof {

// Co-op saves (design/coop_saves.md, #361): Co-op Escalation's games, kept by the host like
// singleplayer's slots. Each is a folder, mp_saves/coop/<name>/: save.txt (this file's text) and
// pilots/, a data file for each player who has flown in it (core/mp_files.hpp, MpSave). Pure: the
// front end reads and writes the files (game/game_dir.hpp).

struct CoopSave {
    // The version that last saved it and when, its game rules (`rules.*`) and whether they're
    // fixed (`rules.locked`, since its first battle; owner). A new save is on the defaults.
    SlotStamp stamp = new_stamp();
    int vault = 0;     // Banks Shared: the team's points, never split (owner)
    int best_wave = 0; // the highest wave cleared in any of its battles (owner)

    [[nodiscard]] static SlotStamp new_stamp() {
        SlotStamp s;
        s.rules = GameRules{}; // multiplayer's defaults (owner)
        s.has_rules = true;
        return s;
    }
};

// save.txt's text: the stamp's lines (version, saved), the rules and whether they're locked, the
// vault and the best wave.
[[nodiscard]] std::string to_coop_save(const CoopSave& s);
// Reads it. False, with "line N: ..." in `errors`, for anything not understood; the rest is kept.
// With no `rules.locked` line its rules count as fixed, as a slot's (fails closed).
bool from_coop_save(std::string_view text, CoopSave& s, std::string& errors);

} // namespace wof
