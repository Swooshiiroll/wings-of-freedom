#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/game_rules.hpp"
#include "core/progress.hpp"

namespace wof {

// Save slots (design/saves.md): each a named text file in the game directory's saves/ folder,
// holding one campaign's progress and the version that last saved it. Pure: the front end reads
// and writes the files (game/game_dir.hpp).

// The lines a slot adds to progress.txt's: which version last saved it, and when (local time,
// "2026-12-05 14:32"), and its game rules (design/bots_and_rules.md, #361): `rules.*` lines,
// written when `has_rules`. A slot from before them has none: its rules are the defaults, and it
// takes Enemy Aim and Collisions from settings.txt the first time it's opened (owner).
struct SlotStamp {
    std::string version;
    std::string saved;
    GameRules rules = default_rules(RulesContext{false, false, false, false, false});
    bool has_rules = false;
    // Fixed since the slot's first campaign run (owner, 2026-12-15): `rules.locked = yes`.
    bool rules_locked = false;
};

// A slot file's text: the stamp (and its rules), then the progress (to_progress).
[[nodiscard]] std::string to_slot(const Progress& g, const SlotStamp& stamp);
// Reads a slot file: the stamp's lines and its rules, and the rest as progress (from_progress).
// False, with "line N: ..." in `errors`, if anything wasn't understood; what was read is kept. An
// old slot's upgrades are refunded at `prices` (#267, from_progress).
bool from_slot(std::string_view text, Progress& g, SlotStamp& stamp, std::string& errors,
               const Prices& prices = {});

// --- Names ----------------------------------------------------------------------------------
// A slot's name is its file's name (without .txt): 1 to 24 letters, digits, spaces and
// - _ ' ( ) . !, not starting or ending with a space or dot, not one Windows reserves, and not
// another slot's name, ignoring case (Windows can't tell them apart).
inline constexpr std::size_t kSlotNameMax = 24;

enum class NameProblem : std::uint8_t { None, Empty, TooLong, BadChar, Edges, Reserved, Taken };

[[nodiscard]] bool slot_name_char(char c) noexcept;
// `others`: the other slots' names (for a rename, without the slot's own).
[[nodiscard]] NameProblem check_slot_name(std::string_view name,
                                          const std::vector<std::string>& others);
// What to tell the player, in capitals: "THAT NAME IS TAKEN".
[[nodiscard]] std::string_view name_problem_text(NameProblem p) noexcept;
// "Campaign 1" (or `base` 1: "Co-op 1" for a co-op save, #361), or the next number that's free.
[[nodiscard]] std::string next_slot_name(const std::vector<std::string>& existing,
                                         std::string_view base = "Campaign");
// A copy's starting name: "<name> (copy)", shortened to fit (the player can change it).
[[nodiscard]] std::string copy_slot_name(std::string_view name);
[[nodiscard]] bool same_name(std::string_view a, std::string_view b) noexcept;

// --- Versions -------------------------------------------------------------------------------
// What choosing a slot does, by the version that last saved it against this game's
// (design/saves.md, Versions): the same opens it; an older one (or none) warns and backs it up; a
// newer one is blocked. Another build of the same stable (v0.1.0, v0.1.0-1, v0.1.0-2: a stable and
// its fixes, #386) warns and backs it up too, newer or not: WarnOlder covers it. A build that was
// never released (-dev) is never blocked, and a slot a dev build saved never counts as newer, so
// test builds can open real slots.
enum class SlotOpen : std::uint8_t { Open, WarnOlder, Block };
[[nodiscard]] SlotOpen slot_open(std::string_view game_version, std::string_view slot_version);
// The mark after the version in the slot list: "" (this version), " older", " newer" (another
// build of the same stable, newer: opened with a warning) or " NEWER" (blocked).
[[nodiscard]] std::string slot_version_mark(std::string_view game_version,
                                            std::string_view slot_version);
// What the warning says before a WarnOlder slot is opened: "<name> was saved by v0.1.0, an older
// version. ...", or for another build of the same stable "<name> was saved by v0.1.0-1, another
// build of v0.1.0. A backup is kept before it opens." (#386).
[[nodiscard]] std::string slot_warn_text(std::string_view name, std::string_view slot_version,
                                         std::string_view game_version);

// --- The list -------------------------------------------------------------------------------
// One slot as the list shows it.
struct SlotInfo {
    std::string name;
    std::string version; // "" if the file has none
    std::string saved;   // "" if never
    std::array<int, kRosterNations.size()> points{};
    bool readable = true; // false: the file couldn't be read at all
    // A co-op save's row (design/coop_saves.md): its pilots and best wave cleared; -1 on a slot's.
    int pilots = -1;
    int best_wave = -1;
};

// Last played first (by `saved`), then by name.
void sort_slots(std::vector<SlotInfo>& slots);

} // namespace wof
