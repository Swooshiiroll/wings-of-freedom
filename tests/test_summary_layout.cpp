#include "core/summary_layout.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include "core/look.hpp"
#include "core/planes.hpp"
#include "core/unlocks.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

const std::string kTour = "TOUR COMPLETE - NO. 87 SQN NIGHT FIGHTER UNLOCKED";
const std::string kAce = "ACE ACHIEVED - P-26A UNLOCKED";

// The owner's screenshot (#348): a UK run shot down on wave 13, the tail cut loose, on a saved
// game.
Summary screenshot_run(const std::vector<std::string>& unlocks) {
    Summary s;
    s.outcome = Outcome::ShotDown;
    s.seconds = 22 * 60 + 30;
    s.wave = 13;
    s.tally = RunTally{65, 0, 6, 21048};
    s.payout.points = 250;
    s.nation = Nation::UK;
    s.kept = true;
    s.points_now = 25186;
    s.reason = "TAIL CUT LOOSE";
    s.unlocks = unlocks;
    return s;
}

std::size_t real_rows(const std::vector<SummaryRow>& rows) {
    return static_cast<std::size_t>(
        std::count_if(rows.begin(), rows.end(), [](const SummaryRow& r) { return !r.spacer(); }));
}

bool any_spacer(const std::vector<SummaryRow>& rows) {
    return std::any_of(rows.begin(), rows.end(), [](const SummaryRow& r) { return r.spacer(); });
}

constexpr float kRoom1080 = 108.0f; // above the end menu at the smallest view, 480x270
constexpr float kRoom288 = 126.0f;  // and at a view 288 high (the owner's window)

} // namespace

TEST_CASE("A box is ten pixels a row and eight of padding") {
    CHECK(summary_height(0) == 8.0f);
    CHECK(summary_height(10) == 108.0f);
}

TEST_CASE("The characters across a view: 8 px each and 8 px spare each side") {
    CHECK(summary_chars(480) == 58);
    CHECK(summary_chars(640) == 78);
    CHECK(summary_chars(10) == 0); // never negative
    CHECK(summary_chars(-5) == 0);
}

TEST_CASE("An unlock notice is one row when it fits across the view") {
    const std::vector<SummaryRow> rows = unlock_rows(kTour, summary_chars(480));
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].label == kTour);
    CHECK(rows[0].value.empty());
    const auto ace = unlock_rows(kAce, 58);
    REQUIRE(ace.size() == 1);
    CHECK(ace[0].label == kAce);
}

TEST_CASE("A notice exactly as wide as the room is one row, a character more is two") {
    const std::string notice = "AA - BB";
    REQUIRE(notice.size() == 7);
    CHECK(unlock_rows(notice, 7).size() == 1);
    const auto split = unlock_rows(notice, 6);
    REQUIRE(split.size() == 2);
    CHECK(split[0].label == "AA -");
    CHECK(split[1].label == "BB");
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

TEST_CASE("A run that's still flying has no summary") {
    Summary s;
    CHECK(summary_rows(s, 58).empty());
}

TEST_CASE("The real plain end screen is ten rows and fits above the menu at 1080p as it is") {
    const std::vector<SummaryRow> rows = summary_rows(screenshot_run({}), 58);
    CHECK(rows.size() == 10);
    CHECK(summary_height(rows.size()) == kRoom1080);
    std::vector<SummaryRow> kept = rows;
    compact_summary(kept, kRoom1080);
    CHECK(kept == rows); // its blank row stays when it fits
    CHECK(rows.front().label == "TAIL CUT LOOSE");
    CHECK(rows.back().label == "UK POINTS");
    CHECK(rows.back().value == "25,186");
}

TEST_CASE("The owner's screenshot: one unlock was thirteen rows, now twelve, and they fit") {
    // Before: the notice on two rows (a view of 30 characters, here, makes it so).
    const std::vector<SummaryRow> before = summary_rows(screenshot_run({kTour}), 30);
    REQUIRE(before.size() == 13);
    CHECK(summary_height(before.size()) > kRoom288); // it ran under the menu there too
    // Now: the notice on one row.
    std::vector<SummaryRow> rows = summary_rows(screenshot_run({kTour}), summary_chars(480));
    REQUIRE(rows.size() == 12);
    CHECK(summary_height(rows.size()) == 128.0f);
    const std::size_t content = real_rows(rows);

    SUBCASE("At 1080p, 108 px: the blanks go and it is ten rows") {
        compact_summary(rows, kRoom1080);
        CHECK(rows.size() == 10);
        CHECK(summary_height(rows.size()) <= kRoom1080);
        CHECK(real_rows(rows) == content); // only the blanks went
        CHECK_FALSE(any_spacer(rows));
        CHECK(rows.back().label == "UK POINTS");
    }
    SUBCASE("At 288 high, 126 px: it's 2 px too tall, so the blanks go there too") {
        compact_summary(rows, kRoom288);
        CHECK(rows.size() == 10);
        CHECK(summary_height(rows.size()) <= kRoom288);
    }
    SUBCASE("With room for all twelve (128 px) the blanks stay") {
        const std::vector<SummaryRow> same = rows;
        compact_summary(rows, 128.0f);
        CHECK(rows == same);
        compact_summary(rows, 400.0f);
        CHECK(rows == same);
    }
}

TEST_CASE("Ending at base with two unlocks fits at 1080p: no NOT HOME row") {
    Summary s = screenshot_run({kTour, kAce});
    s.outcome = Outcome::ReturnedHome;
    s.stood_down = true;
    s.reason.clear();
    std::vector<SummaryRow> rows = summary_rows(s, 58);
    REQUIRE(rows.size() == 13);
    compact_summary(rows, kRoom1080);
    CHECK(summary_height(rows.size()) <= kRoom1080);
    CHECK(rows.size() == 10);
}

TEST_CASE("The limit: two unlocks on a run that didn't end at base need one row more at 1080p") {
    std::vector<SummaryRow> rows = summary_rows(screenshot_run({kTour, kAce}), 58);
    const std::size_t content = real_rows(rows);
    compact_summary(rows, kRoom1080);
    CHECK(real_rows(rows) == content); // nothing but the blanks ever goes
    CHECK(rows.size() == content);
    CHECK(rows.size() == 11); // 118 px against 108: known, in #348 and design/paint_unlocks.md
}

TEST_CASE("Every real look's unlock notice fits on one row across the smallest view") {
    // The guarantee above holds because no notice is wider than a 480 view's 58 characters: a
    // future look with a longer name would split, and one unlock would run under the menu again.
    int checked = 0;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        if (!has_looks(id)) {
            continue;
        }
        for (const Look look : {Look::Ace, Look::Tour}) {
            const std::string notice = unlock_message(id, look);
            CAPTURE(notice);
            CHECK(notice.size() <= summary_chars(480));
            ++checked;
        }
    }
    CHECK(checked > 40); // it did look at them
    // And the longest name there can be, for a Tour notice (the German Experte and Ace ones are
    // prefixed longer but the real names are shorter: checked above).
    CHECK(std::string("TOUR COMPLETE - ").size() + static_cast<std::size_t>(kLookNameMax) +
              std::string(" UNLOCKED").size() <=
          summary_chars(480));
}

TEST_CASE("The box is 340 wide, wider for a long notice, and never wider than the view allows") {
    const std::vector<SummaryRow> plain = summary_rows(screenshot_run({}), 58);
    CHECK(summary_width(plain, 340.0f, 476.0f) == 340.0f);
    const std::vector<SummaryRow> tour = summary_rows(screenshot_run({kTour}), 58);
    // 49 characters of 8 pixels and a margin of 8 each side.
    CHECK(summary_width(tour, 340.0f, 476.0f) == doctest::Approx(49.0f * 8.0f + 16.0f));
    CHECK(summary_width(tour, 340.0f, 300.0f) == 300.0f);
    // A value row's text doesn't count: it sits inside the box's 60 pixel margins.
    CHECK(summary_width({SummaryRow{"A LONG LABEL ON THE LEFT OF A NUMBER", "1"}}, 100.0f,
                        476.0f) == 100.0f);
}
