#include "core/weapons_box.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

#include "core/pixel_font.hpp"

using namespace wof;

namespace {

PanelState with(int guns, int bombs_full, int bombs_left, float lb = 100.0f,
                Nation nation = Nation::US) {
    PanelState s;
    s.nation = nation;
    const char* names[3] = {".30", ".50", "20mm"};
    for (int i = 0; i < guns; ++i) {
        s.ammo[static_cast<std::size_t>(i)] = AmmoCounter{names[i], 500 - 100 * i};
    }
    s.ammo_count = guns;
    s.bombs_full = bombs_full;
    s.bombs = bombs_left;
    s.bomb_lb = lb;
    return s;
}

} // namespace

TEST_CASE("A bomb is named by its weight in the nation's units, in at most five characters") {
    CHECK(heavy_name(116.0f, UnitSystem::Imperial) == "116LB"); // P-12E
    CHECK(heavy_name(100.0f, UnitSystem::Imperial) == "100LB"); // P-26A, P-36A
    CHECK(heavy_name(22.05f, UnitSystem::Metric) == "10KG");    // Ar 65E: 10 kg
    CHECK(heavy_name(110.2f, UnitSystem::Metric) == "50KG");    // He 51B, Bf 109B: 50 kg
    CHECK(heavy_name(0.0f, UnitSystem::Imperial) == "BOMB");
    for (const float lb : {116.0f, 100.0f, 22.05f, 110.2f}) {
        CHECK(heavy_name(lb, UnitSystem::Imperial).size() <= 5);
        CHECK(heavy_name(lb, UnitSystem::Metric).size() <= 5);
    }
    // The panel takes the nation's units, whatever the Units setting says.
    CHECK(weapons_box(with(1, 4, 4, 100.0f, Nation::US)).rows.back().name == "100LB");
    CHECK(weapons_box(with(1, 4, 4, 110.2f, Nation::Germany)).rows.back().name == "50KG");
}

TEST_CASE("Only the weapons the plane carries get a row: guns first, then the heavy weapons") {
    const WeaponsBox two = weapons_box(with(2, 0, 0));
    REQUIRE(two.rows.size() == 2);
    CHECK(two.rows[0].kind == RowKind::Gun);
    CHECK(two.rows[0].name == ".30");
    CHECK(two.rows[1].name == ".50");
    CHECK(two.divider == -1); // no heavy weapons, no divider

    const WeaponsBox armed = weapons_box(with(2, 4, 3));
    REQUIRE(armed.rows.size() == 3);
    CHECK(armed.rows[2].kind == RowKind::Heavy);
    CHECK(armed.rows[2].rounds == 3);
    CHECK(armed.rows[2].full == 4);
    CHECK(armed.rows[2].selected); // the only heavy weapon: its lamp is always lit
    CHECK(armed.divider >= 0);

    CHECK(weapons_box(with(0, 0, 0)).rows.empty());
}

TEST_CASE("Rows sit 8 px apart on the grid, columns at +7 for names and +30 for the readout") {
    const WeaponsBox box = weapons_box(with(3, 4, 4));
    REQUIRE(box.rows.size() == 4);
    CHECK(box.rows[1].top - box.rows[0].top == 8);
    CHECK(box.rows[2].top - box.rows[1].top == 8);
    // The divider across the middle (its dark line 30 down), the guns above it and the heavy
    // weapon below it, each in its own half (owner, 2026-12-08).
    CHECK(box.divider == 30);
    CHECK(box.rows[2].top + kWeaponRowH < box.divider);
    CHECK(box.rows[3].top > box.divider + 1);
    CHECK(kWeaponNameX == 7);
    CHECK(kWeaponCellX == 30);
    CHECK(kWeaponCellX + 3 * kWeaponCellPitch + 7 - 1 == 60); // the readout ends at +60
    CHECK(kWeaponPickX + 3 - 1 == 5);                         // the selected lamp: +3 to +5
}

TEST_CASE("One kind of row, or too many for the halves, is centred as a group, up to seven") {
    for (int guns = 0; guns <= 3; ++guns) {
        for (int heavy = 0; heavy <= 4; ++heavy) {
            // Both kinds that fit their halves are centred in them instead (the test below).
            const bool halves = guns > 0 && heavy > 0 && heavy <= 3;
            if (guns + heavy == 0 || guns + heavy > kWeaponsMaxRows || halves) {
                continue;
            }
            CAPTURE(guns);
            CAPTURE(heavy);
            const RowPlaces at = place_rows(guns, heavy);
            REQUIRE(at.tops.size() == static_cast<std::size_t>(guns + heavy));
            const int below = kWeaponsBoxH - at.tops.back() - kWeaponRowH;
            CHECK(at.tops.front() >= 2);
            CHECK(at.tops.front() <= below); // the spare odd pixel goes below
            CHECK(below - at.tops.front() <= 1);
            if (guns > 0 && heavy > 0) {
                CHECK(at.tops.front() == below); // with a divider they centre exactly
                CHECK(at.divider >= 0);
            } else {
                CHECK(at.divider == -1);
            }
        }
    }
    // Seven rows with a divider fill the box: two pixels in at the top and the bottom.
    const RowPlaces full = place_rows(3, 4);
    CHECK(full.tops.front() == 2);
    CHECK(full.whole == kWeaponsBoxH - 4);
    // More than seven are cut to seven.
    CHECK(place_rows(3, 9).tops.size() == 7);
}

TEST_CASE("A heavy weapon's lamps step from big to small to two lines at 4, 8 and 16 rounds") {
    for (int full = 1; full <= 16; ++full) {
        CAPTURE(full);
        const std::vector<LampSpot> lamps = round_lamps(full, full, 10);
        REQUIRE(lamps.size() == static_cast<std::size_t>(full));
        std::set<std::pair<int, int>> places;
        for (const LampSpot& lamp : lamps) {
            places.insert({lamp.x, lamp.y});
            CHECK(lamp.x >= kWeaponCellX);
            CHECK(lamp.x + lamp.size - 1 <= 60);
            if (full <= 4) {
                CHECK(lamp.size == 7); // a physical lamp in each cell
                CHECK(lamp.y == 10);
                CHECK((lamp.x - lamps.front().x) % kWeaponCellPitch == 0);
            } else {
                CHECK(lamp.size == 3);
                CHECK((lamp.x - lamps.front().x) % 4 == 0); // 4 px apart
                if (full <= 8) {
                    CHECK(lamp.y == 12); // one line on the row's middle line
                } else {
                    CHECK((lamp.y == 10 || lamp.y == 14)); // two lines
                }
            }
        }
        CHECK(places.size() == static_cast<std::size_t>(full)); // none on another
        // Centred in the readout, +30 to +60 (owner, 2026-12-08), within a pixel.
        int right = 0;
        for (const LampSpot& lamp : lamps) {
            right = std::max(right, lamp.x + lamp.size - 1);
        }
        const int before = lamps.front().x - kWeaponCellX;
        const int after = 60 - right;
        CHECK(before >= 0);
        CHECK(after >= 0);
        CHECK(std::abs(before - after) <= 1);
    }
    // 9 to 16: the top line takes half, rounded up.
    int top_line = 0;
    for (const LampSpot& lamp : round_lamps(9, 9, 0)) {
        top_line += lamp.y == 0 ? 1 : 0;
    }
    CHECK(top_line == 5);
    top_line = 0;
    for (const LampSpot& lamp : round_lamps(16, 16, 0)) {
        top_line += lamp.y == 0 ? 1 : 0;
    }
    CHECK(top_line == 8);
}

TEST_CASE("Lamps are lit for the rounds aboard, and a used-up weapon keeps its row, dull") {
    const std::vector<LampSpot> some = round_lamps(4, 3, 0);
    CHECK(some[0].lit);
    CHECK(some[2].lit);
    CHECK_FALSE(some[3].lit);
    const WeaponsBox spent = weapons_box(with(1, 4, 0));
    REQUIRE(spent.rows.size() == 2);
    CHECK(spent.rows[1].kind == RowKind::Heavy);
    CHECK(spent.rows[1].lamps.size() == 4);
    for (const LampSpot& lamp : spent.rows[1].lamps) {
        CHECK_FALSE(lamp.lit);
    }
    CHECK(spent.rows[1].selected); // still the selected weapon
}

TEST_CASE("The box splits at the divider, or at its middle with no heavy weapons") {
    const WeaponsBox armed = weapons_box(with(2, 4, 4));
    CHECK(armed.split == armed.divider);
    const WeaponsBox guns = weapons_box(with(2, 0, 0));
    CHECK(guns.split == kWeaponsBoxH / 2);
}

TEST_CASE("A gun's calibre is centred between the box's rim and its first drum") {
    for (const char* name : {".30", ".50", ".303", "7.9", "20mm", "13mm"}) {
        CAPTURE(name);
        const int w = text_width(name);
        const int x = gun_name_x(w);
        const int left = x - 1;                      // from inside the rim
        const int right = (kGunDrumX - 1) - (x + w); // to a pixel short of the first drum
        CHECK(left >= 1);
        CHECK(right >= 1);
        CHECK(std::abs(left - right) <= 1);
    }
}

TEST_CASE("With guns and heavy weapons, each kind is centred in its own half of the box") {
    constexpr int kHalf = (kWeaponsBoxH - kWeaponDividerH) / 2;
    for (int guns = 1; guns <= 3; ++guns) {
        for (int heavy = 1; heavy <= 3; ++heavy) {
            CAPTURE(guns);
            CAPTURE(heavy);
            const RowPlaces at = place_rows(guns, heavy);
            REQUIRE(at.tops.size() == static_cast<std::size_t>(guns + heavy));
            // The divider is in the same place whatever the rows: across the middle.
            CHECK(at.divider == kHalf + 1);
            const auto g = static_cast<std::size_t>(guns);
            // The guns: as much room above as below, within a pixel, in the top half.
            const int g_above = at.tops.front();
            const int g_below = kHalf - (at.tops[g - 1] + kWeaponRowH);
            CHECK(g_above >= 0);
            CHECK(g_below >= 0);
            CHECK(std::abs(g_above - g_below) <= 1);
            // The heavy weapons likewise in the bottom half.
            const int h_from = kHalf + kWeaponDividerH;
            const int h_above = at.tops[g] - h_from;
            const int h_below = kWeaponsBoxH - (at.tops.back() + kWeaponRowH);
            CHECK(h_above >= 0);
            CHECK(h_below >= 0);
            CHECK(std::abs(h_above - h_below) <= 1);
        }
    }
}
