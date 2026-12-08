#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/dashboard.hpp"
#include "core/units.hpp"

namespace wof {

// The weapons box (design/dashboard.md, issue #228): one panel for the guns and the heavy weapons,
// a row for each weapon the plane carries, named in short text. Everything sits on a 4 px grid;
// these are the places the spec gives, from the box's top-left corner. Pure: the painter
// (core/dashboard_art.cpp) draws what this lays out.

inline constexpr int kWeaponsBoxW = 64;
inline constexpr int kWeaponsBoxH = 62;
inline constexpr int kWeaponRowH = 7;      // rows are 7 tall and 1 apart
inline constexpr int kWeaponsMaxRows = 7;  // what fits, with the divider
inline constexpr int kWeaponPickX = 3;     // the selected lamp (3 wide)
inline constexpr int kWeaponNameX = 7;     // names start here, at most 5 characters
inline constexpr int kWeaponCellX = 30;    // a heavy weapon's readout: four cells, 7 wide
inline constexpr int kWeaponCellPitch = 8; // and 8 apart
inline constexpr int kWeaponCells = 4;
// A gun row's readout: a counter's five drums (kAmmoDrums), 7 wide and 8 apart like the cells,
// starting further left to fit (a gun's name is at most four characters), and ending at +60 like
// a heavy weapon's readout (owner, 2026-12-08: one pixel left of where they first went).
inline constexpr int kGunDrumX = 22;
// Where a gun row's calibre starts: centred between the box's rim (+1) and the first drum, less a
// pixel's gap (+22) (owner, 2026-12-08). A heavy weapon's name starts at kWeaponNameX, by its lamp.
[[nodiscard]] int gun_name_x(int width) noexcept;
static_assert(kGunDrumX + kWeaponCellPitch * (kAmmoDrums - 1) + kWeaponRowH < kWeaponsBoxW - 1);
inline constexpr int kWeaponDividerH = 4; // a gap, a dark line, a light line, a gap
inline constexpr int kWeaponsMaxRounds = 16;

enum class RowKind : std::uint8_t { Gun, Heavy };

// One lamp of a heavy weapon's readout: `size` 7 for a physical lamp, 3 for a small one.
struct LampSpot {
    int x = 0; // from the box's left
    int y = 0; // from the box's top
    int size = 7;
    bool lit = false;

    friend constexpr bool operator==(const LampSpot&, const LampSpot&) = default;
};

struct WeaponRow {
    RowKind kind = RowKind::Gun;
    int top = 0; // from the box's top
    std::string name;
    int rounds = 0;              // a gun's rounds, or the heavy weapons aboard
    int full = 0;                // heavy: what the rack holds
    bool selected = false;       // heavy: its selected lamp is lit
    std::vector<LampSpot> lamps; // heavy: a lamp for each round, the first `rounds` lit
};

struct WeaponsBox {
    std::vector<WeaponRow> rows;
    int divider = -1; // the divider's dark line, from the box's top; -1 with no heavy weapons
    int split = 0;    // the line between the guns' part of the box and the heavy weapons'
};

// A bomb's name: its weight in the nation's units, to the nearest whole number: 116LB, 10KG.
[[nodiscard]] std::string heavy_name(float weight_lb, UnitSystem units);

// A heavy weapon's lamps for a rack of `full` (at most 16) with `left` aboard, in a row whose top
// is `top`: 1 to 4 a physical lamp each, 8 px apart; 5 to 8 one line of small lamps, 4 px apart;
// 9 to 16 two lines, the top one with half the rounds (rounded up). Centred in the readout (+30 to
// +60), two lines in columns from the top line's start. Lit from the first.
[[nodiscard]] std::vector<LampSpot> round_lamps(int full, int left, int top);

// Where the rows of a box with `guns` gun rows and `heavy` heavy-weapon rows (at most 7 in all, the
// guns first) sit: each row's top from the box's top, 7 tall and 1 apart, with the divider (4 tall,
// its dark line at `divider`) across the middle when there are both kinds, each kind centred in its
// half; with one kind, the group centred (the spare odd pixel below).
struct RowPlaces {
    std::vector<int> tops;
    int divider = -1;
    int whole = 0; // the group's height
};
[[nodiscard]] RowPlaces place_rows(int guns, int heavy);

// The box's rows for what the plane carries: a row per gun calibre, then (if there are heavy
// weapons) the divider and a row per heavy weapon, at most 7 rows, centred as a group.
[[nodiscard]] WeaponsBox weapons_box(const PanelState& s);

} // namespace wof
