#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/canvas.hpp"
#include "core/map.hpp"

namespace wof {

// Map layouts (design/map_layout.md): what is where on a map. Farmland everywhere, and over it
// woods, lakes, the sea, cities, towns and villages, rivers, main roads, railways, and military
// sites on both sides. A layout is designed as a file (assets/maps/*.txt) or, later, generated
// from the seed; both give the same Layout. Integer world u throughout (x east, y north, (0, 0)
// the battle area's south-west corner), so every co-op client gets the same map. No I/O here: the
// front end reads the file and hands its text to parse_layout.
//
// The file: one item a line; '#' starts a comment (outside quotes); blank lines are skipped.
// A point is written x,y. Decimals are rounded to whole u (half away from zero). Names are in
// double quotes and may hold spaces.
//
//   layout 1                       the format's version: the first item, always
//   name Test Valley               the layout's name (the rest of the line, or quoted)
//   covers x0,y0 x1,y1             the rectangle it covers: south-west and north-east corners
//                                  (default: the battle area plus kLayoutMarginU on every side)
//
//   Areas, as outlines of 3 points or more (closed for you):
//   woods ["name"] p p p ...
//   lake ["name"] p p p ...
//   sea ["name"] p p p ...          the coast is where its outline meets land
//   city "name" p p p ...           cities, towns and villages need a name
//   town "name" p p p ...
//   village "name" p p p ...
//
//   Lines, of 2 points or more:
//   river ["name"] WIDTH p p ...    WIDTH in u (at least 1)
//   road ["name"] WIDTH p p ...     a main road; the farmland's small roads stay generated
//   railway ["name"] p p ...        kRailwayWidthU wide
//
//   Military sites, each with a name and a side (ours or enemy):
//   airfield "name" SIDE p HEADING LENGTH   runway heading in compass degrees (0 north, 90
//                                           east, 0-359) and length in u (at least 1)
//   base "name" SIDE p
//   depot "name" SIDE p
//   aa "name" SIDE p                        an anti-aircraft site
//
// Areas draw in the file's order (a town after woods sits on them); lines draw over every area,
// then sites over everything. Bridges aren't written: they come wherever a road or railway
// crosses water.

inline constexpr int kLayoutFormat = 1;
// How far a layout reaches past every edge of the battle area by default: about 3 miles (owner,
// 2026-12-02). Past it the generated farmland carries on.
inline constexpr int kLayoutMarginU = 6912;
inline constexpr int kRailwayWidthU = 6;
// A mile of the battle area: 2,304 u (about 2.29 ft a unit, as the ground and the speeds go), so
// the 36,864 u battle area is 16 miles (core/map.hpp).
inline constexpr int kMileU = 2304;

struct LayoutPoint {
    int x = 0;
    int y = 0;

    friend constexpr bool operator==(const LayoutPoint&, const LayoutPoint&) = default;
};

// South-west (x0, y0) to north-east (x1, y1) corners.
struct LayoutRect {
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;

    [[nodiscard]] constexpr int width() const noexcept { return x1 - x0; }
    [[nodiscard]] constexpr int height() const noexcept { return y1 - y0; }
    friend constexpr bool operator==(const LayoutRect&, const LayoutRect&) = default;
};

// The battle area plus kLayoutMarginU on every side.
[[nodiscard]] constexpr LayoutRect default_covers() noexcept {
    return {-kLayoutMarginU, -kLayoutMarginU, kMapWidthU + kLayoutMarginU,
            kMapDepthU + kLayoutMarginU};
}

enum class AreaKind : std::uint8_t { Woods, Lake, Sea, City, Town, Village };
enum class LineKind : std::uint8_t { River, Road, Railway };
enum class SiteKind : std::uint8_t { Airfield, Base, Depot, AntiAir };
enum class LayoutSide : std::uint8_t { Ours, Enemy };

inline constexpr int kAreaKinds = 6;
inline constexpr int kLineKinds = 3;
inline constexpr int kSiteKinds = 4;

// The word each kind is written with in a layout file.
[[nodiscard]] const char* area_word(AreaKind k) noexcept;
[[nodiscard]] const char* line_word(LineKind k) noexcept;
[[nodiscard]] const char* site_word(SiteKind k) noexcept;

struct LayoutArea {
    AreaKind kind = AreaKind::Woods;
    std::string name;
    std::vector<LayoutPoint> outline;
};

struct LayoutLine {
    LineKind kind = LineKind::River;
    std::string name;
    int width_u = 1;
    std::vector<LayoutPoint> points;
};

struct LayoutSite {
    SiteKind kind = SiteKind::Base;
    std::string name;
    LayoutSide side = LayoutSide::Ours;
    LayoutPoint at;
    int heading_deg = 0; // airfields: the runway's compass heading
    int length_u = 0;    // airfields: the runway's length
};

struct Layout {
    std::string name;
    LayoutRect covers = default_covers();
    std::vector<LayoutArea> areas; // in the file's order
    std::vector<LayoutLine> lines;
    std::vector<LayoutSite> sites;
};

struct LayoutError {
    int line = 0; // 1-based
    std::string message;
};

struct LayoutParse {
    Layout layout;
    std::vector<LayoutError> errors; // every mistake found, in line order

    [[nodiscard]] bool ok() const noexcept { return errors.empty(); }
};

// Reads a layout file's text. On any mistake the errors say where and what; the game refuses a
// layout with errors rather than guessing.
[[nodiscard]] LayoutParse parse_layout(std::string_view text);

// The annotated map (--layout-preview): the layout from above, north up, at `u_per_px` u to a
// pixel, with the legend in a panel on the right.
// - Areas, lines and sites in their kind's colour (kPreview*), with their names.
// - A faint grid line every mile, the margin past the battle area washed paler, the battle area
//   outlined and the front line dashed across it.
inline constexpr int kPreviewLegendPx = 180;
inline constexpr int kPreviewMinHeightPx = 360; // the legend's room
inline constexpr Colour kPreviewFarmland = 0xffd6d2a4u;
inline constexpr Colour kPreviewWoods = 0xff5f7d45u;
inline constexpr Colour kPreviewLake = 0xff6f9fc8u;
inline constexpr Colour kPreviewSea = 0xff4f7faeu;
inline constexpr Colour kPreviewCity = 0xff8c6f62u;
inline constexpr Colour kPreviewTown = 0xffa88f82u;
inline constexpr Colour kPreviewVillage = 0xffc2ad9fu;
inline constexpr Colour kPreviewRiver = 0xff3f7bb5u;
inline constexpr Colour kPreviewRoad = 0xffd99a2bu;
inline constexpr Colour kPreviewRailway = 0xff2e2e2eu;
inline constexpr Colour kPreviewOurs = 0xff2457c5u;
inline constexpr Colour kPreviewEnemy = 0xffc0362bu;
inline constexpr Colour kPreviewBattleEdge = 0xff1a1a1au;
inline constexpr Colour kPreviewFront = 0xffd01010u;
inline constexpr Colour kPreviewPanel = 0xff2b2a27u;
[[nodiscard]] Colour preview_colour(AreaKind k) noexcept;
[[nodiscard]] Colour preview_colour(LineKind k) noexcept;
[[nodiscard]] Colour preview_colour(LayoutSide s) noexcept;

// Where a world point lands on the preview (the map part, left of the legend).
struct PreviewPixel {
    int x = 0;
    int y = 0;
};
[[nodiscard]] PreviewPixel preview_pixel(const Layout& layout, int u_per_px, int x, int y) noexcept;

[[nodiscard]] Canvas layout_preview(const Layout& layout, int u_per_px);

} // namespace wof
