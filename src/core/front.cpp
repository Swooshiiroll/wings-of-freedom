#include "core/front.hpp"

namespace wof {

int front_rows(FrontPage page) noexcept {
    return page == FrontPage::Title ? static_cast<int>(kTitleRows) : static_cast<int>(kModeRows);
}

bool front_enabled(FrontPage page, int row) noexcept {
    return row >= 0 && row < front_rows(page) &&
           !(page == FrontPage::Title && row == kTitleMultiplayer);
}

void front_move(Front& f, int by) noexcept {
    const int rows = front_rows(f.page);
    const int step = by < 0 ? -1 : 1;
    for (int left = by < 0 ? -by : by; left > 0; --left) {
        do {
            f.row = (f.row + step + rows) % rows;
        } while (!front_enabled(f.page, f.row));
    }
}

void front_point(Front& f, int row) noexcept {
    if (front_enabled(f.page, row)) {
        f.row = row;
    }
}

FrontAction front_select(Front& f) noexcept {
    if (f.page == FrontPage::Modes) {
        if (f.row == kModeEscalation) {
            return FrontAction::Escalation;
        }
        front_back(f);
        return FrontAction::None;
    }
    switch (f.row) {
    case kTitleCampaign:
        f = {FrontPage::Modes, kModeEscalation};
        break;
    case kTitleTraining:
        return FrontAction::Training;
    case kTitleOptions:
        return FrontAction::Options;
    case kTitleExit:
        return FrontAction::Exit;
    default:
        break;
    }
    return FrontAction::None;
}

void front_back(Front& f) noexcept {
    if (f.page == FrontPage::Modes) {
        f = {FrontPage::Title, kTitleCampaign};
    }
}

FrontLayout front_layout(FrontPage page, int view_w, int view_h) noexcept {
    FrontLayout l;
    l.x = static_cast<float>((view_w - static_cast<int>(l.w)) / 2);
    const float rows_h = static_cast<float>(front_rows(page)) * l.row_h;
    // A little low, under the name.
    l.y = static_cast<float>((view_h - static_cast<int>(rows_h)) / 2 + 24);
    return l;
}

int front_row_at(FrontPage page, int view_w, int view_h, float x, float y) noexcept {
    const FrontLayout l = front_layout(page, view_w, view_h);
    if (x < l.x || x >= l.x + l.w || y < l.y) {
        return -1;
    }
    const auto row = static_cast<int>((y - l.y) / l.row_h);
    return row < front_rows(page) ? row : -1;
}

} // namespace wof
