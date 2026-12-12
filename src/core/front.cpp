#include "core/front.hpp"

namespace wof {

int front_rows(FrontPage page) noexcept {
    switch (page) {
    case FrontPage::Title:
        return kTitleRows;
    case FrontPage::Single:
        return kSingleRows;
    case FrontPage::Modes:
        return kModeRows;
    case FrontPage::Slots:
        return 0; // its own rows (core/slot_list.hpp)
    }
    return 0;
}

bool front_enabled(FrontPage page, int row) noexcept {
    return row >= 0 && row < front_rows(page) &&
           !(page == FrontPage::Title && row == kTitleMultiplayer);
}

void front_move(Front& f, int by) noexcept {
    const int rows = front_rows(f.page);
    if (rows == 0) {
        return; // the slots page moves by its own model
    }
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
        return front_back(f);
    }
    if (f.page == FrontPage::Single) {
        switch (f.row) {
        case kSingleCampaign:
            f = {FrontPage::Modes, kModeEscalation};
            return FrontAction::None;
        case kSingleTraining:
            return FrontAction::Training;
        case kSingleHangar:
            return FrontAction::Hangar;
        case kSingleOptions:
            return FrontAction::Options;
        case kSingleQuit:
            f = {FrontPage::Title, kTitleSingle};
            return FrontAction::Title;
        default:
            break;
        }
        return FrontAction::None;
    }
    if (f.page != FrontPage::Title) {
        return FrontAction::None;
    }
    switch (f.row) {
    case kTitleSingle:
        f = {FrontPage::Slots, 0};
        return FrontAction::Slots;
    case kTitleOptions:
        return FrontAction::Options;
    case kTitleQuit:
        return FrontAction::Exit;
    default:
        break;
    }
    return FrontAction::None;
}

FrontAction front_back(Front& f) noexcept {
    switch (f.page) {
    case FrontPage::Modes:
        f = {FrontPage::Single, kSingleCampaign};
        return FrontAction::None;
    case FrontPage::Single:
        f = {FrontPage::Slots, 0};
        return FrontAction::Slots;
    case FrontPage::Slots:
        f = {FrontPage::Title, kTitleSingle};
        return FrontAction::None;
    case FrontPage::Title:
        break;
    }
    return FrontAction::None;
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
