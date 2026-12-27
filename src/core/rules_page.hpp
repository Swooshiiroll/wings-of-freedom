#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/game_rules.hpp"
#include "core/menu.hpp"
#include "core/rng.hpp"
#include "core/slots.hpp"

namespace wof {

// The GAME RULES page's keys and mouse, and the rules as saved text (design/bots_and_rules.md;
// #361, step 2B). Pure: the front end draws the page (game/rules_view.cpp) and reads and writes
// the files.

// The list's place in the view, in art pixels, the same on both pages (owner, 2026-12-14): 400 px
// wide, centred, its first line 44 px down.
inline constexpr float kRulesListW = 400.0f;
inline constexpr float kRulesListY = 44.0f;
[[nodiscard]] float rules_list_x(int view_w) noexcept;

enum class RulesDo : std::uint8_t {
    None,
    Changed, // a rule changed: save it (a slot's), or send it (the lobby's)
    Back,    // close the page
};

// The page as it opens: the first line that can be lit, the list at its top; once the rules are
// fixed, your own page opens on Runway Usage, the first that still changes.
[[nodiscard]] RulesPage rules_open(const RulesContext& ctx, const GameRules& r);

// Steps rule `id` one choice `dir` (-1 or 1), round its ends, in the page's order of choices (a
// save slot's SOS has no Once per Player, which needs several players). A nation's tick toggles
// instead, the last one ticked staying ticked (owner); a fixed one never changes. True if a rule
// changed.
bool rules_step(const RulesContext& ctx, GameRules& r, RuleId id, int dir);

// Keys (as MenuInput): Up and Down light the next line that can be lit, round the ends, past the
// greyed rows, headings and blank lines; Left and Right step the lit rule, or tick the lit nation
// (owner); Enter steps it on, ticks a nation, or presses a button (RESET TO DEFAULTS: every rule
// back to its default; BACK); Esc goes back. A read-only page only moves and goes back, but for the
// rows it can still change (rule_changeable). The lit line stays on its rule when the rows change
// round it, and shown in `area` pixels (rules_area).
RulesDo rules_input(RulesPage& p, const RulesContext& ctx, GameRules& r, MenuInput in, int area);

// The mouse, in view pixels: the line under a point (only one that can be lit), or -1.
[[nodiscard]] int rules_hit(const RulesPage& p, const std::vector<RuleLine>& lines, int view_w,
                            int area, float px, float py) noexcept;
// Pointing lights a line (one that can be lit).
void rules_hover(RulesPage& p, const std::vector<RuleLine>& lines, int line) noexcept;
// A click on line `line` at `px`: it's lit, then as Enter, except that a rule steps back on and
// around its "<" (as the Options rows), and on anywhere else, its label too.
RulesDo rules_click(RulesPage& p, const RulesContext& ctx, GameRules& r, int line, float px,
                    int view_w, int area);
// The wheel: the list scrolls `notches` lines down (negative: up), never past its ends; the lit
// line stays where it is (owner, 2026-12-15) until it's pointed at or a key moves it.
void rules_wheel(RulesPage& p, const RulesContext& ctx, const GameRules& r, int notches, int area);

// --- Saved -------------------------------------------------------------------------------------
// Every rule as `prefix`key = value lines: "rules." in a save slot (core/slots.hpp), and the host's
// in multiplayer.txt from step 2C. Values are words (`style = hit-run`, `enemy_nations = us uk`)
// and whole seconds.
[[nodiscard]] std::string rules_to_text(const GameRules& r, std::string_view prefix);
// One saved line, its key without the prefix: the rule set, and true; false for a key or value not
// understood (that rule is left as it was). A time that isn't one of its row's choices isn't.
bool rule_from_text(std::string_view key, std::string_view value, GameRules& r);

// A singleplayer run's enemy (owner, #361): one of `home`'s foes (foes_of) ticked in the slot's
// rules, at random; all of them when none is ticked. With every foe ticked it's pick_enemy's own
// draw, and with one there's no draw.
[[nodiscard]] Nation pick_run_enemy(Nation home, const GameRules& r, Rng& rng) noexcept;

// A save slot's rules as it opens (#361): the ones it was saved with; a slot from before them
// (no `rules.*` lines) the defaults, with Options' old Enemy Aim and Collisions from settings.txt
// as their nearest rules (owner).
[[nodiscard]] GameRules slot_rules_from(const SlotStamp& stamp, HeightRule enemy_aim,
                                        bool collisions) noexcept;
// Whether a slot's rules are fixed as it opens (owner, 2026-12-15): since its first campaign run,
// or at once for a slot from before the rules (it has been played already).
[[nodiscard]] bool slot_rules_locked(const SlotStamp& stamp) noexcept;
// The rules a singleplayer battle flies: the slot's, or the defaults outside a save (and in a
// shot). Training takes only their Enemy Aim and Collisions, on the defaults (owner).
[[nodiscard]] GameRules run_rules(const GameRules& slot, bool inside_save, bool training) noexcept;

} // namespace wof
