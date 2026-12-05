#include "core/hangar.hpp"

#include <algorithm>
#include <cstddef>

#include "core/planes.hpp"

namespace wof {
namespace {

// The left column, top to bottom (training has Rules in Reset's place): the page's planes and the
// buttons.
[[nodiscard]] std::vector<int> left_rows(const Hangar& h) {
    std::vector<int> out = page_steps(h.line, h.page);
    if (h.secret) {
        out.push_back(kHangarSecret);
    }
    out.push_back(kHangarFly);
    out.push_back(kHangarReset); // Rules, in training
    out.push_back(kHangarQuit);
    return out;
}

// The upgrade rows of the plane shown: REAR GUNNER only on a plane that carried one (#246).
[[nodiscard]] int shown_rows(const Hangar& h) noexcept {
    if (h.showing_secret || h.step < 0 || static_cast<std::size_t>(h.step) >= h.line.size()) {
        return upgrade_rows(false);
    }
    return upgrade_rows(h.line[static_cast<std::size_t>(h.step)]);
}

[[nodiscard]] std::vector<int> right_rows(const Hangar& h) {
    std::vector<int> out;
    for (int i = 0; i < shown_rows(h); ++i) {
        out.push_back(kHangarUpgrades + i);
    }
    return out;
}

[[nodiscard]] bool on_right(int row) noexcept {
    return hangar_row(row).kind == HangarKind::Upgrade;
}

[[nodiscard]] bool paged(const Hangar& h) {
    return line_pages(h.line).size() > 1;
}

[[nodiscard]] int page_of(FighterLine line, int step) noexcept {
    return step >= 0 && static_cast<std::size_t>(step) < line.size()
               ? line_page(plane_type(line[static_cast<std::size_t>(step)]).year)
               : 0;
}

// The next page with planes, going `dir` round from the one shown.
[[nodiscard]] int next_page(const Hangar& h, int dir) {
    const std::vector<int> pages = line_pages(h.line);
    if (pages.empty()) {
        return h.page;
    }
    const auto n = static_cast<int>(pages.size());
    int at = 0;
    for (int i = 0; i < n; ++i) {
        at = pages[static_cast<std::size_t>(i)] == h.page ? i : at;
    }
    return pages[static_cast<std::size_t>(((at + (dir < 0 ? -1 : 1)) % n + n) % n)];
}

// A plane is chosen: the cursor goes on to Fly. Its upgrades stay the ones shown.
void chosen(Hangar& h) {
    hangar_point(h, kHangarFly);
}

} // namespace

const char* page_name(int page) noexcept {
    return page <= 0 ? "1931-39" : page == 1 ? "1940-42" : "1943-45";
}

std::vector<int> line_pages(FighterLine line) {
    std::vector<int> out;
    for (int page = 0; page < kHangarPages; ++page) {
        if (!page_steps(line, page).empty()) {
            out.push_back(page);
        }
    }
    return out;
}

std::vector<int> page_steps(FighterLine line, int page) {
    std::vector<int> out;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line_page(plane_type(line[i]).year) == page) {
            out.push_back(static_cast<int>(i));
        }
    }
    return out;
}

HangarRow hangar_row(int row) noexcept {
    if (row < kHangarUpgrades) {
        return {HangarKind::Plane, std::max(0, row)};
    }
    if (row < kHangarFly) {
        return {HangarKind::Upgrade, row - kHangarUpgrades};
    }
    if (row == kHangarFly) {
        return {HangarKind::Fly, 0};
    }
    if (row == kHangarReset) {
        return {HangarKind::Reset, 0};
    }
    if (row == kHangarSecret) {
        return {HangarKind::Secret, 0};
    }
    if (row == kHangarPage) {
        return {HangarKind::Page, 0};
    }
    return {row == kHangarQuit ? HangarKind::Quit : HangarKind::Nation, 0};
}

Hangar hangar_on(FighterLine line, int step) noexcept {
    Hangar h;
    h.line = line;
    h.row = step;
    h.step = step;
    h.left = step;
    h.page = page_of(line, step);
    return h;
}

Hangar open_hangar(const NationProgress& n) noexcept {
    return hangar_on(fighter_line(n.nation), n.flying);
}

Hangar open_training_hangar(Nation nation, const RangeSetup& s) noexcept {
    const FighterLine line = fighter_line(nation);
    int step = 0;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (static_cast<int>(line[i]) == s.plane) {
            step = static_cast<int>(i);
        }
    }
    Hangar h = hangar_on(line, step);
    h.training = true;
    return h;
}

void hangar_secret(Hangar& h, bool shown, bool chosen) noexcept {
    h.secret = shown;
    h.secret_flying = shown && chosen;
    if (!shown) {
        h.showing_secret = false;
    } else if (chosen) {
        h.row = kHangarSecret;
        h.left = kHangarSecret;
        h.showing_secret = true;
    }
}

void hangar_point(Hangar& h, int row) {
    row = std::clamp(row, 0, kHangarRows - 1);
    if (!h.secret && row == kHangarSecret) {
        return;
    }
    // A step past the line's end, or the page tab with only one page, isn't there.
    if ((row < kHangarUpgrades && static_cast<std::size_t>(row) >= h.line.size()) ||
        (row == kHangarPage && !paged(h))) {
        return;
    }
    // The secret plane has no upgrades to point at, and a plane without a rear gunner no REAR
    // GUNNER row.
    if (on_right(row) && (h.showing_secret || hangar_row(row).index >= shown_rows(h))) {
        return;
    }
    if (row == h.row) {
        return;
    }
    h.row = row;
    h.confirm = false;
    if (row < kHangarUpgrades) {
        h.step = row;
        h.page = page_of(h.line, row);
        h.showing_secret = false;
    } else if (row == kHangarSecret) {
        h.showing_secret = true;
    }
    if (row == kHangarNation || row == kHangarPage) {
        return;
    }
    (on_right(row) ? h.right : h.left) = row;
}

void hangar_page(Hangar& h, int page) {
    const std::vector<int> steps = page_steps(h.line, page);
    if (steps.empty() || !paged(h)) {
        return;
    }
    h.row = kHangarPage;
    h.confirm = false;
    if (page == h.page) {
        return;
    }
    h.page = page;
    h.step = steps.front();
    h.left = steps.front();
    h.showing_secret = false;
}

void hangar_move(Hangar& h, int by) {
    for (int i = by < 0 ? -by : by; i > 0; --i) {
        const int dir = by < 0 ? -1 : 1;
        const bool tabs = paged(h);
        // The column the cursor is in, or came from, with the tabs above both.
        const bool right = h.row != kHangarNation && h.row != kHangarPage && on_right(h.row);
        const std::vector<int> rows = right ? right_rows(h) : left_rows(h);
        if (h.row == kHangarNation) {
            hangar_point(h, dir < 0 ? rows.back() : tabs ? kHangarPage : rows.front());
            continue;
        }
        if (h.row == kHangarPage) {
            hangar_point(h, dir < 0 ? kHangarNation : rows.front());
            continue;
        }
        const auto count = static_cast<int>(rows.size());
        int at = 0;
        for (int k = 0; k < count; ++k) {
            at = rows[static_cast<std::size_t>(k)] == h.row ? k : at;
        }
        const int next = at + dir;
        hangar_point(h, next < 0        ? (tabs ? kHangarPage : kHangarNation)
                        : next >= count ? kHangarNation
                                        : rows[static_cast<std::size_t>(next)]);
    }
}

HangarAction hangar_side(Hangar& h, int dir) {
    if (h.row == kHangarNation) {
        return dir < 0 ? HangarAction::PrevNation : HangarAction::NextNation;
    }
    if (h.row == kHangarPage) {
        hangar_page(h, next_page(h, dir));
        return HangarAction::None;
    }
    if (dir > 0 && !on_right(h.row)) {
        // Where the cursor last was on the right, unless this plane hasn't that row.
        const std::vector<int> rows = right_rows(h);
        const bool there = std::find(rows.begin(), rows.end(), h.right) != rows.end();
        hangar_point(h, there ? h.right : rows.back());
    } else if (dir < 0 && on_right(h.row)) {
        // Back to the left column, on the page shown.
        const std::vector<int> rows = left_rows(h);
        const bool there = std::find(rows.begin(), rows.end(), h.left) != rows.end();
        hangar_point(h, there ? h.left : rows.front());
    }
    return HangarAction::None;
}

HangarAction hangar_select(Hangar& h, NationProgress& n, const Prices& p) {
    const HangarRow row = hangar_row(h.row);
    // A purchase: the first press asks, the second buys.
    const auto confirmed = [&h]() {
        const bool yes = h.confirm;
        h.confirm = !yes;
        return yes;
    };
    switch (row.kind) {
    case HangarKind::Nation:
        return HangarAction::NextNation;
    case HangarKind::Page:
        hangar_page(h, next_page(h, 1));
        return HangarAction::None;
    case HangarKind::Plane:
        h.step = row.index;
        if (plane_state(n, row.index, p) == BuyState::Owned) {
            h.secret_flying = false;
            chosen(h);
            if (n.flying == row.index) {
                return HangarAction::None;
            }
            n.flying = row.index;
            return HangarAction::Changed;
        }
        if (plane_state(n, row.index, p) == BuyState::Open && confirmed()) {
            buy_plane(n, row.index, p);
            n.flying = row.index;
            h.secret_flying = false;
            chosen(h);
            return HangarAction::Changed;
        }
        return HangarAction::None;
    case HangarKind::Secret: // free, and nothing to save
        h.secret_flying = true;
        chosen(h);
        return HangarAction::None;
    case HangarKind::Upgrade: {
        // The row's next tier.
        const Upgrade u = next_tier(n.planes[static_cast<std::size_t>(h.step)].upgrades, row.index);
        if (upgrade_state(n, h.step, u, p) == BuyState::Open && confirmed()) {
            buy_upgrade(n, h.step, u, p);
            return HangarAction::Changed;
        }
        return HangarAction::None;
    }
    case HangarKind::Fly:
        return HangarAction::Fly;
    case HangarKind::Reset:
        if (confirmed()) {
            n = NationProgress{n.nation};
            const Hangar was = h;
            h = hangar_on(was.line, 0);
            h.row = kHangarReset;
            h.left = kHangarReset;
            // The secret plane was never part of the progress.
            h.secret = was.secret;
            h.secret_flying = was.secret_flying;
            return HangarAction::Changed;
        }
        return HangarAction::None;
    case HangarKind::Quit:
        return HangarAction::Quit;
    }
    return HangarAction::None;
}

HangarAction hangar_select_training(Hangar& h, RangeSetup& s) {
    const HangarRow row = hangar_row(h.row);
    switch (row.kind) {
    case HangarKind::Nation:
        return HangarAction::NextNation;
    case HangarKind::Page:
        hangar_page(h, next_page(h, 1));
        return HangarAction::None;
    case HangarKind::Plane:
        h.step = row.index;
        s.plane = static_cast<int>(h.line[static_cast<std::size_t>(row.index)]);
        h.secret_flying = false;
        chosen(h);
        return HangarAction::Changed;
    case HangarKind::Secret:
        s.plane = static_cast<int>(PlaneId::F22A);
        h.secret_flying = true;
        chosen(h);
        return HangarAction::Changed;
    case HangarKind::Upgrade:
        s.upgrades = cycle_row(s.upgrades, row.index, 1);
        return HangarAction::Changed;
    case HangarKind::Fly:
        return HangarAction::Fly;
    case HangarKind::Reset: // Rules, in training
        return HangarAction::Rules;
    case HangarKind::Quit:
        return HangarAction::Quit;
    }
    return HangarAction::None;
}

} // namespace wof
