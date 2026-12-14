#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "core/body.hpp"
#include "core/planes.hpp"
#include "core/score.hpp"

namespace wof {

// The end screen's summary (design/menus.md; #234, #290, #348): rows of text at the top of the one
// end window, above the menu (core/menu.hpp, end_window). The rows are made here so how they fit
// the room above the menu can be tested; game/menu_view.cpp draws them.

// What a finished run says about itself, for the end screen's summary.
struct Summary {
    Outcome outcome = Outcome::Flying;
    long seconds = 0;
    int wave = 0;
    RunTally tally; // kills and banked points over every sortie
    Payout payout;  // the last sortie's, when it didn't get home
    Nation nation = Nation::US;
    bool kept = false; // progress is saved: the banked points are the nation's now
    int points_now = 0;
    int through = 0;         // enemy bombers that reached your base
    int guns = 0;            // flak guns destroyed
    bool stood_down = false; // ended at base
    std::string reason;      // how the plane was lost, as the message strip says it
    // The paint looks unlocked this run (#290), as the message strip said them.
    std::vector<std::string> unlocks{};
};

// A row: a label and a value (the label on the left, the value on the right), or an empty value to
// centre the label. A row with both empty is a blank spacer between blocks.
struct SummaryRow {
    std::string label;
    std::string value;

    [[nodiscard]] bool spacer() const noexcept { return label.empty() && value.empty(); }
    friend bool operator==(const SummaryRow&, const SummaryRow&) = default;
};

inline constexpr float kSummaryRowH = 10.0f; // each row
inline constexpr float kSummaryPad = 8.0f;   // the box's padding, top and bottom together
inline constexpr float kSummaryGlyph = 8.0f; // a character's width

// How many characters fit across a view `view_w` wide, 8 px each, with 8 px to spare on each side.
[[nodiscard]] std::size_t summary_chars(int view_w) noexcept;

// The summary's rows, blank spacers between blocks included (none while the run is still flying).
// An unlock notice wider than `fits_across` characters takes two rows.
[[nodiscard]] std::vector<SummaryRow> summary_rows(const Summary& s, std::size_t fits_across);

// Training's end: the one line its window has for stats.
[[nodiscard]] std::vector<SummaryRow> training_rows(std::string_view how);

// The box's height for so many rows.
[[nodiscard]] float summary_height(std::size_t rows) noexcept;

// A paint look's unlock notice (core/unlocks.hpp, "TOUR COMPLETE - NO. 87 SQN NIGHT FIGHTER
// UNLOCKED") as rows: one row, as the message strip says it, or two (split at " - ": "TOUR COMPLETE
// -" over "NO. 87 SQN NIGHT FIGHTER UNLOCKED") when it's longer than `max_chars` characters. A
// notice with no " - " is one row whatever its length.
[[nodiscard]] std::vector<SummaryRow> unlock_rows(std::string_view notice, std::size_t max_chars);

// Fits the rows into `room` high (the space above the end menu in the one end window): if they're
// taller, the blank spacer rows between blocks go one at a time, the first first, until they fit
// (so the blank before the points block stays longest). Rows that fit are left alone, and only
// blank rows ever go.
void compact_summary(std::vector<SummaryRow>& rows, float room);

// The rows that fit `room`, as the owner chose (#348): as designed (an unlock notice on two rows,
// blank rows between blocks) if that fits; else with the blank rows going one at a time; only if it
// still doesn't fit, each unlock notice on one row (if it's no wider than `fits_across`
// characters, as in unlock_rows), and then only as many blank rows go as that needs (so with the
// notices on one row a blank can be back that step 2 had removed). Whatever still doesn't fit after
// that is returned as it is.
[[nodiscard]] std::vector<SummaryRow> fit_summary(const Summary& s, std::size_t fits_across,
                                                  float room);

// The box's width: at least `least`, wider if a centred row needs it (and a margin), never more
// than `most`.
[[nodiscard]] float summary_width(const std::vector<SummaryRow>& rows, float least, float most);

} // namespace wof
