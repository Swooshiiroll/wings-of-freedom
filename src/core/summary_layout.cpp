#include "core/summary_layout.hpp"

#include <algorithm>

namespace wof {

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
    rows.erase(
        std::remove_if(rows.begin(), rows.end(), [](const SummaryRow& r) { return r.spacer(); }),
        rows.end());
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
