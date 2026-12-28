#include "core/hangar.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "core/planes.hpp"

namespace wof {

int hangar_buttons(const Hangar& h) noexcept {
    return h.multiplayer ? 2 : h.training ? 3 : 4;
}

int hangar_button(const Hangar& h, int slot) noexcept {
    if (h.multiplayer) {
        return slot == 0 ? kHangarReset : kHangarFly; // PAINT, then DONE
    }
    if (!h.training) { // Fly, Rules, Reset progress, Quit (owner, #361)
        constexpr std::array<int, 4> kRows{kHangarFly, kHangarSlotRules, kHangarReset, kHangarQuit};
        return kRows[static_cast<std::size_t>(std::clamp(slot, 0, 3))];
    }
    return kHangarFly + slot;
}

int hangar_button_slot(const Hangar& h, int row) noexcept {
    for (int b = 0; b < hangar_buttons(h); ++b) {
        if (hangar_button(h, b) == row) {
            return b;
        }
    }
    return -1;
}

namespace {

// The list, top to bottom (training has Rules in Reset's place): the page's planes and the
// buttons.
[[nodiscard]] std::vector<int> list_rows(const Hangar& h) {
    std::vector<int> out = page_steps(h.line, h.page);
    if (!h.multiplayer) {
        for (int i = 0; i < kSecretPlaneCount; ++i) {
            if (h.secret_shown[static_cast<std::size_t>(i)]) {
                out.push_back(kHangarSecret + i);
            }
        }
    }
    for (int b = 0; b < hangar_buttons(h); ++b) {
        out.push_back(hangar_button(h, b));
    }
    return out;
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

// A plane is chosen: the cursor goes on to Fly. Its stats stay the ones shown.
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
    if (row < kHangarFly) {
        return {HangarKind::Plane, std::max(0, row)};
    }
    if (row == kHangarFly) {
        return {HangarKind::Fly, 0};
    }
    if (row == kHangarReset) {
        return {HangarKind::Reset, 0};
    }
    if (row >= kHangarSecret && row < kHangarSecret + kSecretPlaneCount) {
        return {HangarKind::Secret, row - kHangarSecret};
    }
    if (row == kHangarPage) {
        return {HangarKind::Page, 0};
    }
    if (row == kHangarSlotRules) {
        return {HangarKind::Rules, 0};
    }
    return {row == kHangarQuit ? HangarKind::Quit : HangarKind::Nation, 0};
}

Hangar hangar_on(FighterLine line, int step) noexcept {
    Hangar h;
    h.line = line;
    h.row = step;
    h.step = step;
    h.page = page_of(line, step);
    return h;
}

Hangar open_hangar(const NationProgress& n) noexcept {
    return hangar_on(fighter_line(n.nation), n.flying);
}

Hangar open_training_hangar(Nation nation, const RangeSetup& s,
                            const NationProgress* own) noexcept {
    const FighterLine line = fighter_line(nation);
    int step = 0;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (static_cast<int>(line[i]) == s.plane) {
            step = static_cast<int>(i);
        }
    }
    // Inside a save only its own planes: one it doesn't own gives way to the one it flies.
    if (own != nullptr && !own->planes[static_cast<std::size_t>(step)].owned) {
        step = own->planes[static_cast<std::size_t>(own->flying)].owned ? own->flying : 0;
    }
    Hangar h = hangar_on(line, step);
    h.training = true;
    return h;
}

void hangar_secret(Hangar& h, PlaneId plane, bool shown, bool chosen) noexcept {
    const auto found = std::find(kSecretPlanes.begin(), kSecretPlanes.end(), plane);
    if (found == kSecretPlanes.end()) {
        return;
    }
    const auto at = static_cast<std::size_t>(found - kSecretPlanes.begin());
    shown = shown && !h.multiplayer; // never on a multiplayer save
    const bool was_flying = h.secret_flying[at];
    h.secret_shown[at] = shown;
    h.secret_flying[at] = shown && chosen;
    if (!shown) {
        if (h.showing_secret == static_cast<int>(at) + 1) {
            h.showing_secret = 0;
        }
    } else if (chosen) {
        h.secret_flying.fill(false);
        h.secret_flying[at] = true;
        // It opens on the plane when it is newly chosen; a later unlock of the other secret plane
        // shows that row without pulling the cursor off where the player left it.
        if (!was_flying) {
            h.row = kHangarSecret + static_cast<int>(at);
            h.showing_secret = static_cast<int>(at) + 1;
        }
    }
}

std::optional<PlaneId> chosen_secret(const Hangar& h) noexcept {
    for (int i = 0; i < kSecretPlaneCount; ++i) {
        if (h.secret_flying[static_cast<std::size_t>(i)]) {
            return kSecretPlanes[static_cast<std::size_t>(i)];
        }
    }
    return std::nullopt;
}

std::optional<PlaneId> shown_secret(const Hangar& h) noexcept {
    if (h.showing_secret < 1 || h.showing_secret > kSecretPlaneCount) {
        return std::nullopt;
    }
    return kSecretPlanes[static_cast<std::size_t>(h.showing_secret - 1)];
}

void hangar_point(Hangar& h, int row) {
    row = std::clamp(row, 0, kHangarRows - 1);
    if (row >= kHangarSecret && row < kHangarSecret + kSecretPlaneCount) {
        const auto at = static_cast<std::size_t>(row - kHangarSecret);
        if (!h.secret_shown[at] || h.multiplayer) {
            return;
        }
    }
    if (h.multiplayer && row == kHangarQuit) {
        return; // none on a multiplayer save: DONE goes back
    }
    // A step past the line's end, or the page tab with only one page, isn't there.
    if ((row < kHangarFly && static_cast<std::size_t>(row) >= h.line.size()) ||
        (row == kHangarPage && !paged(h))) {
        return;
    }
    if (row == h.row) {
        return;
    }
    h.row = row;
    h.confirm = false;
    if (row < kHangarFly) {
        h.step = row;
        h.page = page_of(h.line, row);
        h.showing_secret = 0;
    } else if (row >= kHangarSecret && row < kHangarSecret + kSecretPlaneCount) {
        h.showing_secret = row - kHangarSecret + 1;
    }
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
    h.showing_secret = 0;
}

void hangar_page_step(Hangar& h, int dir) {
    if (paged(h)) {
        hangar_page(h, next_page(h, dir));
    }
}

void hangar_move(Hangar& h, int by) {
    for (int i = by < 0 ? -by : by; i > 0; --i) {
        const int dir = by < 0 ? -1 : 1;
        const bool tabs = paged(h);
        const std::vector<int> rows = list_rows(h);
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
    return HangarAction::None; // the planes and buttons are one column (#262)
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
        // Chosen or bought, it's the plane to fly, and its fitting screen opens (#262).
        if (plane_state(n, row.index, p) == BuyState::Owned ||
            (plane_state(n, row.index, p) == BuyState::Open && confirmed() &&
             buy_plane(n, row.index, p))) {
            n.flying = row.index;
            h.secret_flying.fill(false);
            h.confirm = false;
            return HangarAction::Fit;
        }
        return HangarAction::None;
    case HangarKind::Secret: // free, and nothing to save
        h.secret_flying.fill(false);
        h.secret_flying[static_cast<std::size_t>(row.index)] = true;
        chosen(h);
        return HangarAction::None;
    case HangarKind::Fly:
        return HangarAction::Fly;
    case HangarKind::Reset:
        if (h.multiplayer) {
            return HangarAction::Paint; // no reset on a multiplayer save: its paint looks
        }
        if (confirmed()) {
            // The paint looks earned and the bests are achievements: they survive a reset (owner,
            // 2026-12-10, #290); a plane must be bought again to wear them.
            const NationProgress old = n;
            n = NationProgress{n.nation};
            for (std::size_t i = 0; i < n.planes.size(); ++i) {
                n.planes[i].looks = old.planes[i].looks;
                n.planes[i].look = old.planes[i].look;
                n.planes[i].best_kills = old.planes[i].best_kills;
                n.planes[i].best_wave = old.planes[i].best_wave;
            }
            const Hangar was = h;
            h = hangar_on(was.line, 0);
            h.row = kHangarReset;
            // The secret planes were never part of the progress.
            h.secret_shown = was.secret_shown;
            h.secret_flying = was.secret_flying;
            return HangarAction::Changed;
        }
        return HangarAction::None;
    case HangarKind::Rules:
        return HangarAction::SlotRules;
    case HangarKind::Quit:
        return HangarAction::Quit;
    }
    return HangarAction::None;
}

HangarAction hangar_right(Hangar& h, NationProgress& n, const Prices& p) {
    const HangarRow row = hangar_row(h.row);
    if (row.kind == HangarKind::Plane) {
        return plane_state(n, row.index, p) == BuyState::Owned ? hangar_select(h, n, p)
                                                               : HangarAction::None;
    }
    return hangar_side(h, 1);
}

HangarAction hangar_right_training(Hangar& h, RangeSetup& s, const NationProgress* own) {
    return hangar_row(h.row).kind == HangarKind::Plane ? hangar_select_training(h, s, own)
                                                       : hangar_side(h, 1);
}

void hangar_fitted(Hangar& h) {
    chosen(h);
}

void hangar_back_to_plane(Hangar& h) {
    hangar_point(h, h.step);
}

HangarAction hangar_select_training(Hangar& h, RangeSetup& s, const NationProgress* own) {
    const HangarRow row = hangar_row(h.row);
    switch (row.kind) {
    case HangarKind::Nation:
        return HangarAction::NextNation;
    case HangarKind::Page:
        hangar_page(h, next_page(h, 1));
        return HangarAction::None;
    case HangarKind::Plane:
        if (own != nullptr && !own->planes[static_cast<std::size_t>(row.index)].owned) {
            return HangarAction::None; // not yours in this save (#310)
        }
        h.step = row.index;
        s.plane = static_cast<int>(h.line[static_cast<std::size_t>(row.index)]);
        h.secret_flying.fill(false);
        return HangarAction::Fit;
    case HangarKind::Secret:
        s.plane = static_cast<int>(kSecretPlanes[static_cast<std::size_t>(row.index)]);
        h.secret_flying.fill(false);
        h.secret_flying[static_cast<std::size_t>(row.index)] = true;
        chosen(h);
        return HangarAction::Changed;
    case HangarKind::Fly:
        return HangarAction::Fly;
    case HangarKind::Reset: // Rules, in training
        return HangarAction::Rules;
    case HangarKind::Quit:
        return HangarAction::Quit;
    case HangarKind::Rules: // the campaign's only
        return HangarAction::None;
    }
    return HangarAction::None;
}

} // namespace wof
