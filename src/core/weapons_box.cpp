#include "core/weapons_box.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace wof {

std::string heavy_name(float weight_lb, UnitSystem units) {
    if (weight_lb <= 0.0f) {
        return "BOMB";
    }
    if (units == UnitSystem::Metric) {
        return std::to_string(std::lround(weight_lb * kKgPerLb)) + "KG";
    }
    return std::to_string(std::lround(weight_lb)) + "LB";
}

std::vector<LampSpot> round_lamps(int full, int left, int top) {
    std::vector<LampSpot> spots;
    full = std::clamp(full, 0, kWeaponsMaxRounds);
    if (full == 0) {
        return spots;
    }
    // The lamps are centred in the readout, +30 to +60 (owner, 2026-12-08: "Center the lights for
    // the bombs"); two lines share the top line's start, so they stay in columns.
    constexpr int kReadout = kWeaponCells * kWeaponCellPitch - 1; // 31 px
    const auto from = [](int width) { return kWeaponCellX + (kReadout - width) / 2; };
    if (full <= kWeaponCells) {
        const int x0 = from(full * kWeaponCellPitch - 1);
        for (int i = 0; i < full; ++i) {
            spots.push_back({x0 + kWeaponCellPitch * i, top, 7, i < left});
        }
    } else if (full <= 2 * kWeaponCells) {
        // One line of small lamps on the row's middle line, 4 px apart.
        const int x0 = from(full * 4 - 1);
        for (int i = 0; i < full; ++i) {
            spots.push_back({x0 + 4 * i, top + 2, 3, i < left});
        }
    } else {
        const int upper = (full + 1) / 2;
        const int x0 = from(upper * 4 - 1);
        for (int i = 0; i < full; ++i) {
            const bool top_line = i < upper;
            const int along = top_line ? i : i - upper;
            spots.push_back({x0 + 4 * along, top + (top_line ? 0 : 4), 3, i < left});
        }
    }
    return spots;
}

RowPlaces place_rows(int guns, int heavy) {
    RowPlaces out;
    guns = std::clamp(guns, 0, kWeaponsMaxRows);
    heavy = std::clamp(heavy, 0, kWeaponsMaxRows - guns);
    const int rows = guns + heavy;
    if (rows == 0) {
        return out;
    }
    // Rows 7 tall and 1 apart; the divider makes one of the gaps 4. With both kinds, the divider
    // sits across the middle of the box and each kind is centred in its own half (owner,
    // 2026-12-08: "Center them in their partitions"); a half that can't hold its rows falls back
    // to one group. With one kind, the group sits centred, the spare odd pixel below.
    const bool divider = guns > 0 && heavy > 0;
    out.whole = rows * (kWeaponRowH + 1) - 1 + (divider ? kWeaponDividerH - 1 : 0);
    const auto span = [](int n) { return n * (kWeaponRowH + 1) - 1; };
    constexpr int kHalf = (kWeaponsBoxH - kWeaponDividerH) / 2; // each half's height
    if (divider && span(guns) <= kHalf && span(heavy) <= kHalf) {
        const auto place = [&](int n, int from) {
            int y = from + (kHalf - span(n)) / 2;
            for (int i = 0; i < n; ++i) {
                out.tops.push_back(y);
                y += kWeaponRowH + 1;
            }
        };
        place(guns, 0);
        out.divider = kHalf + 1; // after a gap: the dark line, then the light one
        place(heavy, kHalf + kWeaponDividerH);
        return out;
    }
    int y = std::max(0, (kWeaponsBoxH - out.whole) / 2);
    for (int i = 0; i < rows; ++i) {
        out.tops.push_back(y);
        y += kWeaponRowH;
        if (i + 1 < rows) {
            if (divider && i + 1 == guns) {
                out.divider = y + 1; // after a gap: the dark line, then the light one
                y += kWeaponDividerH;
            } else {
                y += 1;
            }
        }
    }
    return out;
}

int gun_name_x(int width) noexcept {
    constexpr int kFrom = 1;           // inside the rim
    constexpr int kTo = kGunDrumX - 1; // a pixel short of the first drum
    return kFrom + std::max(0, kTo - kFrom - width) / 2;
}

WeaponsBox weapons_box(const PanelState& s) {
    WeaponsBox box;
    const int guns = std::clamp(s.ammo_count, 0, static_cast<int>(s.ammo.size()));
    for (int i = 0; i < guns; ++i) {
        const AmmoCounter& a = s.ammo[static_cast<std::size_t>(i)];
        WeaponRow row;
        row.kind = RowKind::Gun;
        row.name = a.label;
        row.rounds = a.rounds;
        box.rows.push_back(row);
    }
    // The heavy weapons so far are bombs: one kind, so one row, and it is the selected one.
    if (s.bombs_full > 0) {
        WeaponRow row;
        row.kind = RowKind::Heavy;
        row.name = heavy_name(s.bomb_lb, nation_units(s.nation));
        row.rounds = std::clamp(s.bombs, 0, s.bombs_full);
        row.full = std::min(s.bombs_full, kWeaponsMaxRounds);
        row.selected = true;
        box.rows.push_back(row);
    }
    if (box.rows.size() > static_cast<std::size_t>(kWeaponsMaxRows)) {
        box.rows.resize(static_cast<std::size_t>(kWeaponsMaxRows));
    }

    int gun_rows = 0;
    for (const WeaponRow& r : box.rows) {
        gun_rows += r.kind == RowKind::Gun ? 1 : 0;
    }
    const RowPlaces at = place_rows(gun_rows, static_cast<int>(box.rows.size()) - gun_rows);
    for (std::size_t i = 0; i < box.rows.size(); ++i) {
        WeaponRow& row = box.rows[i];
        row.top = at.tops[i];
        if (row.kind == RowKind::Heavy) {
            row.lamps = round_lamps(row.full, row.rounds, row.top);
        }
    }
    box.divider = at.divider;
    box.split = at.divider >= 0 ? at.divider : kWeaponsBoxH / 2;
    return box;
}

} // namespace wof
