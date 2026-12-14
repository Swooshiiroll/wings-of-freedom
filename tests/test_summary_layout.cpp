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

constexpr float kRoom1080 = 112.0f; // above the end menu at the smallest view, 480x270: 114 - 2
constexpr float kRoom288 = 130.0f;  // and at a view 288 high (the owner's window): 132 - 2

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

TEST_CASE("A notice too wide for the view is two rows, split at its dash") {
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
    CHECK(summary_height(rows.size()) == 108.0f);
    CHECK(fit_summary(screenshot_run({}), 58, kRoom1080) == rows); // nothing changes when it fits
    CHECK(rows.front().label == "TAIL CUT LOOSE");
    CHECK(rows.back().label == "UK POINTS");
    CHECK(rows.back().value == "25,186");
}

TEST_CASE("Blank rows go one at a time, the first first, only until the rest fit") {
    // The owner's screenshot (#348): one unlock with its notice on two rows is thirteen rows, 138
    // px.
    const std::vector<SummaryRow> full = summary_rows(screenshot_run({kTour}), 0);
    REQUIRE(full.size() == 13);
    REQUIRE(summary_height(full.size()) == 138.0f);
    // Two blank rows: one before the unlock (row 5), one before the points block.
    REQUIRE(full[5].spacer());

    SUBCASE("A little too tall: only the first blank goes") {
        std::vector<SummaryRow> rows = full;
        compact_summary(rows, kRoom288); // 130: one blank row is enough
        CHECK(rows.size() == 12);
        CHECK(summary_height(rows.size()) <= kRoom288);
        CHECK_FALSE(rows[5].spacer());         // the one before the notice went
        CHECK(rows[rows.size() - 5].spacer()); // the one before the points stayed
        CHECK(real_rows(rows) == real_rows(full));
    }
    SUBCASE("More too tall: both go") {
        std::vector<SummaryRow> rows = full;
        compact_summary(rows, 120.0f);
        CHECK(rows.size() == 11);
        CHECK_FALSE(any_spacer(rows));
        CHECK(real_rows(rows) == real_rows(full));
    }
    SUBCASE("With room for all of them, none go") {
        std::vector<SummaryRow> rows = full;
        compact_summary(rows, 138.0f);
        CHECK(rows == full);
        compact_summary(rows, 400.0f);
        CHECK(rows == full);
    }
    SUBCASE("Too tall even without the blanks: only the blanks ever went") {
        std::vector<SummaryRow> rows = full;
        compact_summary(rows, kRoom1080);
        CHECK(real_rows(rows) == real_rows(full));
        CHECK(rows.size() == real_rows(full));
        CHECK(summary_height(rows.size()) > kRoom1080); // 118: the notice goes on one row next
    }
}

TEST_CASE("The ladder at the owner's window, 288 high: the notice keeps its two rows") {
    const std::vector<SummaryRow> rows = fit_summary(screenshot_run({kTour}), 58, kRoom288);
    CHECK(rows.size() == 12);
    CHECK(summary_height(rows.size()) <= kRoom288);
    const auto has = [&rows](const std::string& label) {
        return std::any_of(rows.begin(), rows.end(),
                           [&label](const SummaryRow& r) { return r.label == label; });
    };
    CHECK(has("TOUR COMPLETE -"));
    CHECK(has("NO. 87 SQN NIGHT FIGHTER UNLOCKED"));
    CHECK(rows.back().label == "UK POINTS"); // the last line is whole, with its row
}

TEST_CASE("The ladder at 1080p: the blanks go, and the notice goes on one row if it must") {
    const std::vector<SummaryRow> rows = fit_summary(screenshot_run({kTour}), 58, kRoom1080);
    CHECK(rows.size() == 10);
    CHECK(summary_height(rows.size()) <= kRoom1080);
    CHECK_FALSE(any_spacer(rows));
    const auto notice = std::find_if(rows.begin(), rows.end(), [](const SummaryRow& r) {
        return r.label.find("TOUR COMPLETE") != std::string::npos;
    });
    REQUIRE(notice != rows.end());
    CHECK(notice->label == kTour);
    CHECK(rows.back().label == "UK POINTS");
}

TEST_CASE("Ending at base with two unlocks fits at 1080p, the notices on one row each") {
    Summary s = screenshot_run({kTour, kAce});
    s.outcome = Outcome::ReturnedHome;
    s.stood_down = true; // no NOT HOME row
    s.reason.clear();
    // With two rows each they would be twelve rows even without the blanks (128 px).
    std::vector<SummaryRow> two_rows = summary_rows(s, 0);
    compact_summary(two_rows, kRoom1080);
    CHECK(summary_height(two_rows.size()) > kRoom1080);
    const std::vector<SummaryRow> rows = fit_summary(s, 58, kRoom1080);
    CHECK(rows.size() == 10);
    CHECK(summary_height(rows.size()) <= kRoom1080);
    CHECK(std::count_if(rows.begin(), rows.end(), [](const SummaryRow& r) {
              return r.label.find("UNLOCKED") != std::string::npos;
          }) == 2);
}

TEST_CASE("Two unlocks on a run that didn't end at base are eleven rows at 1080p, 6 px over") {
    // The most a run can unlock is two (a plane's Ace and Tour looks). The window then runs 4 px
    // off the top of the screen, whose padding hides it, rather than under the menu.
    const std::vector<SummaryRow> rows = fit_summary(screenshot_run({kTour, kAce}), 58, kRoom1080);
    CHECK(rows.size() == 11);
    CHECK(summary_height(rows.size()) == 118.0f);
    CHECK_FALSE(any_spacer(rows));
    CHECK(real_rows(rows) == rows.size()); // nothing real was dropped
    // Both notices went to one row each.
    CHECK(std::count_if(rows.begin(), rows.end(), [](const SummaryRow& r) {
              return r.label.find("UNLOCKED") != std::string::npos;
          }) == 2);
}

TEST_CASE("Training's end is one line") {
    const std::vector<SummaryRow> rows = training_rows("ENGINE DESTROYED");
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].label == "FLIGHT OVER: ENGINE DESTROYED");
    CHECK(rows[0].value.empty());
    CHECK(summary_height(rows.size()) == 18.0f);
    CHECK(summary_width(rows, 340.0f, 476.0f) == 340.0f); // 29 characters: inside the 340
}

TEST_CASE("With the notices on one row, a blank can be back that dropping them first had removed") {
    // The owner's window (130 px), a saved game, shot down with two unlocks. Step 2 (blanks only)
    // is 13 rows, 138 px: too tall. Step 3 puts both notices on one row: 14 rows with the blanks,
    // so as few blanks go as the room needs, which leaves one.
    const std::vector<SummaryRow> rows = fit_summary(screenshot_run({kTour, kAce}), 58, kRoom288);
    CHECK(rows.size() == 12);
    CHECK(summary_height(rows.size()) <= kRoom288);
    CHECK(std::count_if(rows.begin(), rows.end(), [](const SummaryRow& r) { return r.spacer(); }) ==
          1);
    CHECK(std::count_if(rows.begin(), rows.end(), [](const SummaryRow& r) {
              return r.label.find("UNLOCKED") != std::string::npos;
          }) == 2);
}

TEST_CASE("Every real look's unlock notice fits on one row across the smallest view") {
    // The guarantee above holds because no notice is wider than a 480 view's 58 characters: a
    // future look with a longer name would split, and one unlock would then need more room than the
    // window has above the menu at the smallest view (it would run off the top of the screen).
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
