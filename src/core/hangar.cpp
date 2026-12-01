#include "core/hangar.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "core/planes.hpp"

namespace wof {
namespace {

// The left column, top to bottom (training has no Reset).
[[nodiscard]] int left_rows(bool training, bool secret,
                            std::array<int, kTreeSteps + 4>& out) noexcept {
    int n = 0;
    for (int step = 0; step < kTreeSteps; ++step) {
        out[static_cast<std::size_t>(n++)] = step;
    }
    if (secret) {
        out[static_cast<std::size_t>(n++)] = kHangarSecret;
    }
    out[static_cast<std::size_t>(n++)] = kHangarFly;
    if (!training) {
        out[static_cast<std::size_t>(n++)] = kHangarReset;
    }
    out[static_cast<std::size_t>(n++)] = kHangarQuit;
    return n;
}

[[nodiscard]] bool on_right(int row) noexcept {
    return hangar_row(row).kind == HangarKind::Upgrade;
}

// A plane is chosen: the cursor goes on to Fly. Its upgrades stay the ones shown.
void chosen(Hangar& h) noexcept {
    hangar_point(h, kHangarFly);
}

} // namespace

HangarRow hangar_row(int row) noexcept {
    if (row < kTreeSteps) {
        return {HangarKind::Plane, std::max(0, row)};
    }
    if (row < kHangarFly) {
        return {HangarKind::Upgrade, row - kTreeSteps};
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
    return {row == kHangarQuit ? HangarKind::Quit : HangarKind::Nation, 0};
}

Hangar open_hangar(const NationProgress& n) noexcept {
    Hangar h;
    h.row = n.flying;
    h.step = n.flying;
    h.left = n.flying;
    return h;
}

Hangar open_training_hangar(Nation nation, const RangeSetup& s) noexcept {
    const FighterTree tree = fighter_tree(nation);
    int step = 0;
    for (int i = 0; i < kTreeSteps; ++i) {
        if (static_cast<int>(tree[static_cast<std::size_t>(i)]) == s.plane) {
            step = i;
        }
    }
    Hangar h;
    h.training = true;
    h.row = step;
    h.step = step;
    h.left = step;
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

void hangar_point(Hangar& h, int row) noexcept {
    row = std::clamp(row, 0, kHangarRows - 1);
    if ((h.training && row == kHangarReset) || (!h.secret && row == kHangarSecret)) {
        return;
    }
    // The secret plane has no upgrades to point at.
    if (h.showing_secret && on_right(row)) {
        return;
    }
    if (row == h.row) {
        return;
    }
    h.row = row;
    h.confirm = false;
    if (row < kTreeSteps) {
        h.step = row;
        h.showing_secret = false;
    } else if (row == kHangarSecret) {
        h.showing_secret = true;
    }
    if (row == kHangarNation) {
        return;
    }
    (on_right(row) ? h.right : h.left) = row;
}

void hangar_move(Hangar& h, int by) noexcept {
    // The column the cursor is in, or came from, with the nation tab above it.
    std::array<int, kTreeSteps + 4> left{};
    const int left_n = left_rows(h.training, h.secret, left);
    for (int i = by < 0 ? -by : by; i > 0; --i) {
        const int dir = by < 0 ? -1 : 1;
        const bool right = h.row == kHangarNation ? false : on_right(h.row);
        const int count = right ? kUpgradeRows : left_n;
        const auto row_at = [&](int k) {
            return right ? kTreeSteps + k : left[static_cast<std::size_t>(k)];
        };
        if (h.row == kHangarNation) {
            hangar_point(h, dir > 0 ? row_at(0) : row_at(count - 1));
            continue;
        }
        int at = 0;
        for (int k = 0; k < count; ++k) {
            at = row_at(k) == h.row ? k : at;
        }
        const int next = at + dir;
        hangar_point(h, next < 0 || next >= count ? kHangarNation : row_at(next));
    }
}

HangarAction hangar_side(Hangar& h, int dir) noexcept {
    if (h.row == kHangarNation) {
        return dir < 0 ? HangarAction::PrevNation : HangarAction::NextNation;
    }
    if (dir > 0 && !on_right(h.row)) {
        hangar_point(h, h.right);
    } else if (dir < 0 && on_right(h.row)) {
        hangar_point(h, h.left);
    }
    return HangarAction::None;
}

HangarAction hangar_select(Hangar& h, NationProgress& n, const Prices& p) noexcept {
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
            n = NationProgress{};
            const Hangar was = h;
            h = Hangar{};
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

HangarAction hangar_select_training(Hangar& h, Nation nation, RangeSetup& s) noexcept {
    const HangarRow row = hangar_row(h.row);
    switch (row.kind) {
    case HangarKind::Nation:
        return HangarAction::NextNation;
    case HangarKind::Plane:
        h.step = row.index;
        s.plane = static_cast<int>(fighter_tree(nation)[static_cast<std::size_t>(row.index)]);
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
    case HangarKind::Reset:
        break;
    case HangarKind::Quit:
        return HangarAction::Quit;
    }
    return HangarAction::None;
}

} // namespace wof
