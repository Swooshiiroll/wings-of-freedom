#include "core/summary_layout.hpp"

#include <algorithm>
#include <utility>

#include "core/units.hpp"

namespace wof {

std::size_t summary_chars(int view_w) noexcept {
    return static_cast<std::size_t>(
        std::max(0.0f, (static_cast<float>(view_w) - 16.0f) / kSummaryGlyph));
}

std::vector<SummaryRow> summary_rows(const Summary& s, std::size_t fits_across) {
    std::string how;
    switch (s.outcome) {
    case Outcome::Crashed:
        how = "CRASHED";
        break;
    case Outcome::LeftArea:
        how = "LEFT THE BATTLE AREA";
        break;
    case Outcome::ReturnedHome:
        how = s.stood_down ? "STOOD DOWN" : "RETURNED TO BASE";
        break;
    case Outcome::ShotDown:
        how = "SHOT DOWN";
        break;
    case Outcome::PilotKilled:
        how = "PILOT KILLED";
        break;
    case Outcome::Flying:
        return {};
    }
    if (!s.reason.empty() && s.outcome != Outcome::ReturnedHome && s.outcome != Outcome::LeftArea) {
        how = s.reason;
    }
    const auto number = [](int v) { return grouped(static_cast<float>(v), 1); };
    std::vector<SummaryRow> rows;
    rows.push_back({how, ""});
    rows.push_back({"TIME " + std::to_string(s.seconds / 60) + ":" +
                        (s.seconds % 60 < 10 ? "0" : "") + std::to_string(s.seconds % 60) +
                        "   WAVE " + std::to_string(s.wave),
                    ""});
    rows.push_back({"SHOT DOWN: " + std::to_string(s.tally.fighters) + " FIGHTERS, " +
                        std::to_string(s.tally.bombers) + " BOMBERS",
                    ""});
    rows.push_back({"BOMBERS THROUGH TO YOUR BASE: " + std::to_string(s.through), ""});
    rows.push_back({"FLAK GUNS DESTROYED: " + std::to_string(s.guns), ""});
    // The paint looks unlocked this run (#290), each as the message strip said it: on two rows,
    // "ACE ACHIEVED -" over "<LOOK> UNLOCKED", or one if it's no wider than `fits_across`.
    for (const std::string& u : s.unlocks) {
        rows.push_back({"", ""});
        for (SummaryRow& row : unlock_rows(u, fits_across)) {
            rows.push_back(std::move(row));
        }
    }
    rows.push_back({"", ""});
    if (!s.stood_down) { // what you'd earned since your last landing is gone
        rows.push_back({"NOT HOME: LOST", number(s.payout.points)});
    }
    rows.push_back({"LANDINGS", number(s.tally.landings)});
    rows.push_back({s.kept ? "BANKED" : "WOULD BANK", number(s.tally.banked)});
    if (s.kept) {
        rows.push_back({std::string(nation_adjective(s.nation)) + " POINTS", number(s.points_now)});
    }
    return rows;
}

float summary_height(std::size_t rows) noexcept {
    return static_cast<float>(rows) * kSummaryRowH + kSummaryPad;
}

std::vector<SummaryRow> unlock_rows(std::string_view notice, std::size_t max_chars) {
    const std::size_t dash = notice.find(" - ");
    if (notice.size() <= max_chars || dash == std::string_view::npos) {
        return {SummaryRow{std::string(notice), ""}};
    }
    return {SummaryRow{std::string(notice.substr(0, dash + 2)), ""},
            SummaryRow{std::string(notice.substr(dash + 3)), ""}};
}

void compact_summary(std::vector<SummaryRow>& rows, float room) {
    if (summary_height(rows.size()) <= room) {
        return;
    }
    // The blank rows one at a time, the first first, until the rest fit.
    while (summary_height(rows.size()) > room) {
        const auto blank =
            std::find_if(rows.begin(), rows.end(), [](const SummaryRow& r) { return r.spacer(); });
        if (blank == rows.end()) {
            return;
        }
        rows.erase(blank);
    }
}

std::vector<SummaryRow> training_rows(std::string_view how) {
    return {SummaryRow{"FLIGHT OVER: " + std::string(how), ""}};
}

std::vector<SummaryRow> fit_summary(const Summary& s, std::size_t fits_across, float room) {
    // As designed: a notice on two rows (a width of 0 splits any notice with a dash).
    std::vector<SummaryRow> rows = summary_rows(s, 0);
    compact_summary(rows, room);
    if (summary_height(rows.size()) <= room) {
        return rows;
    }
    rows = summary_rows(s, fits_across);
    compact_summary(rows, room);
    return rows;
}

float summary_width(const std::vector<SummaryRow>& rows, float least, float most) {
    float widest = 0.0f;
    for (const SummaryRow& r : rows) {
        if (r.value.empty()) { // a centred row
            widest = std::max(widest, static_cast<float>(r.label.size()) * kSummaryGlyph);
        }
    }
    return std::min(most, std::max(least, widest + 16.0f));
}

} // namespace wof
