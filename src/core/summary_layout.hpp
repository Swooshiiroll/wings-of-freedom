#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace wof {

// The end screen's summary (design/menus.md; #234, #290, #348): rows of text in a box that ends
// just above the end menu. The rows are made here so how they fit the room above the menu can be
// tested; game/hangar_view.cpp draws them.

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

// The box's height for so many rows.
[[nodiscard]] float summary_height(std::size_t rows) noexcept;

// A paint look's unlock notice (core/unlocks.hpp, "TOUR COMPLETE - NO. 87 SQN NIGHT FIGHTER
// UNLOCKED") as rows: one row, as the message strip says it, or two (split at " - ": "TOUR COMPLETE
// -" over "NO. 87 SQN NIGHT FIGHTER UNLOCKED") when it's longer than `max_chars` characters. A
// notice with no " - " is one row whatever its length.
[[nodiscard]] std::vector<SummaryRow> unlock_rows(std::string_view notice, std::size_t max_chars);

// Fits the rows into `room` high (the space above the end menu): if they're taller, the blank
// spacer rows between blocks go, all of them. Rows that fit are left alone.
void compact_summary(std::vector<SummaryRow>& rows, float room);

// The box's width: at least `least`, wider if a centred row needs it (and a margin), never more
// than `most`.
[[nodiscard]] float summary_width(const std::vector<SummaryRow>& rows, float least, float most);

} // namespace wof
