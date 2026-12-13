#include "core/summary_layout.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

namespace {

const std::string kTour = "TOUR COMPLETE - NO. 87 SQN NIGHT FIGHTER UNLOCKED";

// The rows of an end screen the way game/hangar_view.cpp builds them: five lines on how it went,
// each unlock after a blank, a blank, then the points block of four (the owner's screenshot, #348).
std::vector<SummaryRow> screen(const std::vector<std::string>& unlocks, std::size_t fits_across) {
    std::vector<SummaryRow> rows;
    for (const char* line :
         {"TAIL CUT LOOSE", "TIME 22:30   WAVE 13", "SHOT DOWN: 65 FIGHTERS, 0 BOMBERS",
          "BOMBERS THROUGH TO YOUR BASE: 0", "FLAK GUNS DESTROYED: 0"}) {
        rows.push_back({line, ""});
    }
    for (const std::string& u : unlocks) {
        rows.push_back({"", ""});
        for (SummaryRow& r : unlock_rows(u, fits_across)) {
            rows.push_back(std::move(r));
        }
    }
    rows.push_back({"", ""});
    rows.push_back({"NOT HOME: LOST", "250"});
    rows.push_back({"LANDINGS", "6"});
    rows.push_back({"BANKED", "21,048"});
    rows.push_back({"UK POINTS", "25,186"});
    return rows;
}

std::size_t real_rows(const std::vector<SummaryRow>& rows) {
    return static_cast<std::size_t>(
        std::count_if(rows.begin(), rows.end(), [](const SummaryRow& r) { return !r.spacer(); }));
}

} // namespace

TEST_CASE("A box is ten pixels a row and eight of padding") {
    CHECK(summary_height(0) == 8.0f);
    CHECK(summary_height(10) == 108.0f);
}

TEST_CASE("An unlock notice is one row when it fits across the view") {
    // The view is at least 480 wide: 58 characters of 8 pixels with a margin of 8 each side.
    const std::vector<SummaryRow> rows = unlock_rows(kTour, 58);
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].label == kTour);
    CHECK(rows[0].value.empty());
    const auto ace = unlock_rows("ACE ACHIEVED - P-26A UNLOCKED", 58);
    REQUIRE(ace.size() == 1);
    CHECK(ace[0].label == "ACE ACHIEVED - P-26A UNLOCKED");
}

TEST_CASE("A notice too wide for the view is two rows, split at its dash, as it used to be") {
    const std::vector<SummaryRow> rows = unlock_rows(kTour, 30);
    REQUIRE(rows.size() == 2);
    CHECK(rows[0].label == "TOUR COMPLETE -");
    CHECK(rows[1].label == "NO. 87 SQN NIGHT FIGHTER UNLOCKED");
}

TEST_CASE("A notice with no dash is one row however long it is") {
    const std::vector<SummaryRow> rows = unlock_rows("SOMETHING WENT RIGHT WITHOUT A DASH", 5);
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].label == "SOMETHING WENT RIGHT WITHOUT A DASH");
}

TEST_CASE("A blank row is a spacer; a row with a value, or a label alone, is not") {
    CHECK(SummaryRow{"", ""}.spacer());
    CHECK_FALSE(SummaryRow{"LANDINGS", "6"}.spacer());
    CHECK_FALSE(SummaryRow{"FLAK GUNS DESTROYED: 0", ""}.spacer());
    CHECK_FALSE(SummaryRow{"", "7"}.spacer());
}

TEST_CASE("A plain end screen is ten rows and fits the room above the menu at 1080p as it is") {
    // 108 pixels: 188 above the dashboard, less the five-row menu and its padding.
    std::vector<SummaryRow> rows = screen({}, 58);
    CHECK(rows.size() == 10);
    CHECK(summary_height(rows.size()) == 108.0f);
    const std::vector<SummaryRow> before = rows;
    compact_summary(rows, 108.0f);
    CHECK(rows == before); // its blank row stays: nothing changes when it fits
}

TEST_CASE("One unlock on one row: twelve rows, so the blanks go when the room is 108") {
    std::vector<SummaryRow> rows = screen({kTour}, 58);
    REQUIRE(rows.size() == 12);
    CHECK(summary_height(rows.size()) == 128.0f);
    const std::size_t content = real_rows(rows);
    compact_summary(rows, 108.0f); // a view 270 high
    CHECK(rows.size() == 10);
    CHECK(summary_height(rows.size()) <= 108.0f);
    CHECK(real_rows(rows) == content); // only the blanks went
    CHECK(rows.back().label == "UK POINTS");
    CHECK(std::none_of(rows.begin(), rows.end(), [](const SummaryRow& r) { return r.spacer(); }));
}

TEST_CASE("With room for the blanks they stay") {
    std::vector<SummaryRow> rows = screen({kTour}, 58);
    const std::vector<SummaryRow> before = rows;
    compact_summary(rows, 128.0f); // exactly the room it needs
    CHECK(rows == before);
    compact_summary(rows, 400.0f);
    CHECK(rows == before);
}

TEST_CASE("The owner's screenshot case: a view 288 high had 126 pixels for thirteen rows") {
    // Two rows for the notice and the blanks: 13 rows, 138 pixels. It ran under the menu.
    std::vector<SummaryRow> rows = screen({kTour}, 30);
    REQUIRE(rows.size() == 13);
    CHECK(summary_height(rows.size()) > 126.0f);
    compact_summary(rows, 126.0f);
    CHECK(summary_height(rows.size()) <= 126.0f); // now eleven rows: 118 pixels
    // With one row for the notice, as the game now builds it, there is no need to lose them all
    // even there: twelve rows are 128, the blanks go and it is ten.
    std::vector<SummaryRow> one = screen({kTour}, 58);
    compact_summary(one, 126.0f);
    CHECK(summary_height(one.size()) <= 126.0f);
}

TEST_CASE("Rows that can't fit even without blanks keep every real row (the two-unlock limit)") {
    std::vector<SummaryRow> rows = screen({kTour, "ACE ACHIEVED - P-26A UNLOCKED"}, 58);
    const std::size_t content = real_rows(rows);
    compact_summary(rows, 108.0f);
    CHECK(real_rows(rows) == content); // nothing but the blanks ever goes
    CHECK(rows.size() == content);
}

TEST_CASE("The box is 340 wide, wider for a long notice, and never wider than the view allows") {
    std::vector<SummaryRow> plain = screen({}, 58);
    CHECK(summary_width(plain, 340.0f, 476.0f) == 340.0f);
    std::vector<SummaryRow> tour = screen({kTour}, 58);
    // 49 characters of 8 pixels and a margin of 8 each side.
    CHECK(summary_width(tour, 340.0f, 476.0f) == doctest::Approx(49.0f * 8.0f + 16.0f));
    CHECK(summary_width(tour, 340.0f, 300.0f) == 300.0f);
    // A value row's text doesn't count: it sits inside the box's 60 pixel margins.
    CHECK(summary_width({SummaryRow{"A LONG LABEL ON THE LEFT OF A NUMBER", "1"}}, 100.0f,
                        476.0f) == 100.0f);
}
