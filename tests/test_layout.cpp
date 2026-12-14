#include "core/layout.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

#include <doctest/doctest.h>

using namespace wof;

namespace {

std::string read_asset(const char* name) {
    std::ifstream in(std::filesystem::path(WOF_ASSETS_DIR) / "maps" / name);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

// Whether any error is on `line` and mentions `words`.
bool has_error(const LayoutParse& p, int line, const std::string& words) {
    return std::any_of(p.errors.begin(), p.errors.end(), [&](const LayoutError& e) {
        return e.line == line && e.message.find(words) != std::string::npos;
    });
}

constexpr const char* kEveryItem = R"(# a comment
layout 1
name Every Item   # trailing comment

woods 0,0 100,0 100,100
lake "Mere" 200,200 300,200 300,300
sea 400,400 500,400 500,500
city "Big Town" 1000,1000 2000,1000 2000,2000
town "Mid" 3000,3000 3500,3000 3500,3500
village "Small # Hamlet" 4000,4000 4200,4000 4200,4200
river "Wend" 24 0,5000 1000,6000 2000,8000
road 8 0,0 5000,5000
railway "Line" -100,-100 100,100
airfield "Home Field" ours 14400,-3200 0 1400
base "Camp" enemy 9000,22000
depot "Store" ours 1,2
aa "Gun" enemy 3,4
)";

} // namespace

TEST_CASE("A layout file reads every kind of item") {
    const LayoutParse p = parse_layout(kEveryItem);
    REQUIRE(p.ok());
    const Layout& l = p.layout;
    CHECK(l.name == "Every Item");
    CHECK(l.covers == default_covers());
    CHECK(l.covers == LayoutRect{-6912, -6912, kMapWidthU + 6912, kMapDepthU + 6912});

    REQUIRE(l.areas.size() == 6);
    CHECK(l.areas[0].kind == AreaKind::Woods);
    CHECK(l.areas[0].name.empty());
    CHECK(l.areas[0].outline.size() == 3);
    CHECK(l.areas[1].kind == AreaKind::Lake);
    CHECK(l.areas[1].name == "Mere");
    CHECK(l.areas[2].kind == AreaKind::Sea);
    CHECK(l.areas[3].kind == AreaKind::City);
    CHECK(l.areas[3].name == "Big Town"); // a name with a space
    CHECK(l.areas[4].kind == AreaKind::Town);
    CHECK(l.areas[5].kind == AreaKind::Village);
    CHECK(l.areas[5].name == "Small # Hamlet"); // '#' inside quotes isn't a comment

    REQUIRE(l.lines.size() == 3);
    CHECK(l.lines[0].kind == LineKind::River);
    CHECK(l.lines[0].name == "Wend");
    CHECK(l.lines[0].width_u == 24);
    CHECK(l.lines[0].points.size() == 3);
    CHECK(l.lines[1].kind == LineKind::Road);
    CHECK(l.lines[1].width_u == 8);
    CHECK(l.lines[2].kind == LineKind::Railway);
    CHECK(l.lines[2].width_u == kRailwayWidthU);
    CHECK(l.lines[2].points[0] == LayoutPoint{-100, -100});

    REQUIRE(l.sites.size() == 4);
    CHECK(l.sites[0].kind == SiteKind::Airfield);
    CHECK(l.sites[0].name == "Home Field");
    CHECK(l.sites[0].side == LayoutSide::Ours);
    CHECK(l.sites[0].at == LayoutPoint{14400, -3200});
    CHECK(l.sites[0].heading_deg == 0);
    CHECK(l.sites[0].length_u == 1400);
    CHECK(l.sites[1].kind == SiteKind::Base);
    CHECK(l.sites[1].side == LayoutSide::Enemy);
    CHECK(l.sites[2].kind == SiteKind::Depot);
    CHECK(l.sites[3].kind == SiteKind::AntiAir);
}

TEST_CASE("Layout numbers are whole u: decimals round half away from zero") {
    const LayoutParse p = parse_layout("layout 1\n"
                                       "road 7.5 1.5,-2.5 10.4,0.6 -0.49,3.5\n"
                                       "covers -100.5,-100 200,300.2\n");
    REQUIRE(p.ok());
    const LayoutLine& road = p.layout.lines.at(0);
    CHECK(road.width_u == 8);
    CHECK(road.points[0] == LayoutPoint{2, -3});
    CHECK(road.points[1] == LayoutPoint{10, 1});
    CHECK(road.points[2] == LayoutPoint{0, 4});
    CHECK(p.layout.covers == LayoutRect{-101, -100, 200, 300});
}

TEST_CASE("Layout mistakes are all reported, each with its line") {
    const LayoutParse p = parse_layout("layout 1\n"                        // 1
                                       "\n"                                // 2
                                       "castle 0,0 1,1 2,2\n"              // 3: unknown
                                       "woods 0,0 1,1\n"                   // 4: too few points
                                       "town 0,0 1,0 1,1\n"                // 5: no name
                                       "river 0,0 10,10\n"                 // 6: no width
                                       "base \"B\" friendly 0,0\n"         // 7: bad side
                                       "airfield \"A\" ours 0,0 400 900\n" // 8: heading
                                       "lake \"Mere 0,0 1,0 1,1\n"         // 9: open quote
                                       "road 8 0,0 x,1\n"                  // 10: bad point
                                       "covers 10,10 0,0\n"                // 11: corners backwards
                                       "layout 1\n");                      // 12: twice
    CHECK_FALSE(p.ok());
    CHECK(has_error(p, 3, "castle"));
    CHECK(has_error(p, 4, "3 points"));
    CHECK(has_error(p, 5, "name"));
    CHECK(has_error(p, 6, "width"));
    CHECK(has_error(p, 7, "ours or enemy"));
    CHECK(has_error(p, 8, "heading"));
    CHECK(has_error(p, 9, "quote"));
    CHECK(has_error(p, 10, "x,1"));
    CHECK(has_error(p, 11, "north-east"));
    CHECK(has_error(p, 12, "once"));
    CHECK(p.errors.size() == 10);
    // The good lines around them are still read.
    CHECK(p.layout.areas.empty());
}

TEST_CASE("A layout must start with its format") {
    CHECK(has_error(parse_layout("woods 0,0 1,0 1,1\n"), 1, "layout 1"));
    CHECK(has_error(parse_layout("# only a comment\n"), 1, "layout 1"));
    CHECK(has_error(parse_layout("layout 2\n"), 1, "format 1"));
    CHECK(parse_layout("\n# hello\nlayout 1\n").ok());
}

TEST_CASE("The test layout reads cleanly and has every kind of feature on both sides") {
    const LayoutParse p = parse_layout(read_asset("test.txt"));
    for (const LayoutError& e : p.errors) {
        CAPTURE(e.line);
        CAPTURE(e.message);
        CHECK(false);
    }
    REQUIRE(p.ok());
    std::set<AreaKind> areas;
    for (const LayoutArea& a : p.layout.areas) {
        areas.insert(a.kind);
    }
    CHECK(areas.size() == kAreaKinds);
    std::set<LineKind> lines;
    for (const LayoutLine& l : p.layout.lines) {
        lines.insert(l.kind);
    }
    CHECK(lines.size() == kLineKinds);
    std::set<std::pair<SiteKind, LayoutSide>> sites;
    for (const LayoutSite& s : p.layout.sites) {
        sites.insert({s.kind, s.side});
        // Yours south of the front, the enemy's north of it.
        CHECK((s.side == LayoutSide::Ours) == (s.at.y < kFrontU));
    }
    CHECK(sites.size() == 2 * kSiteKinds);
    // Your home airfield is in the south margin.
    const auto home = std::find_if(p.layout.sites.begin(), p.layout.sites.end(), [](const auto& s) {
        return s.kind == SiteKind::Airfield && s.side == LayoutSide::Ours;
    });
    REQUIRE(home != p.layout.sites.end());
    CHECK(home->at.y < 0);
    CHECK(home->at.y > -kLayoutMarginU);
}

TEST_CASE("The annotated map is the covered area at its scale, plus the legend") {
    const Layout plain = parse_layout("layout 1\n").layout;
    const Canvas c = layout_preview(plain, 32);
    CHECK(c.width() == (kMapWidthU + 2 * 6912) / 32 + kPreviewLegendPx);
    CHECK(c.height() == (kMapDepthU + 2 * 6912) / 32);
    // Inside the battle area, away from the grid and the front: plain farmland.
    const PreviewPixel inside = preview_pixel(plain, 32, 1000, 1000);
    CHECK(c.at(inside.x, inside.y) == kPreviewFarmland);
    // The margin is washed paler, and the battle area's edge is outlined.
    const PreviewPixel margin = preview_pixel(plain, 32, -3000, -3000);
    CHECK(c.at(margin.x, margin.y) != kPreviewFarmland);
    const PreviewPixel corner = preview_pixel(plain, 32, 0, 0);
    CHECK(c.at(corner.x - 1, corner.y - 2) == kPreviewBattleEdge);
    // The front is dashed across at y = kFrontU.
    const PreviewPixel front = preview_pixel(plain, 32, 100, kFrontU);
    CHECK(c.at(front.x, front.y) == kPreviewFront);
    // The legend panel on the right.
    CHECK(c.at(c.width() - 2, c.height() - 2) == kPreviewPanel);
}

TEST_CASE("The annotated map draws every feature in its kind's colour") {
    const Layout l = parse_layout("layout 1\n"
                                  "woods 1000,1000 3000,1000 3000,3000 1000,3000\n"
                                  "lake 5000,1000 7000,1000 7000,3000 5000,3000\n"
                                  "sea 9000,1000 11000,1000 11000,3000 9000,3000\n"
                                  "city \"C\" 13000,1000 15000,1000 15000,3000 13000,3000\n"
                                  "town \"T\" 17000,1000 19000,1000 19000,3000 17000,3000\n"
                                  "village \"V\" 21000,1000 23000,1000 23000,3000 21000,3000\n"
                                  "river 200 1000,8000 6000,8000\n"
                                  "road 200 1000,10000 6000,10000\n"
                                  "railway 1000,12000 6000,12000\n"
                                  "base \"B\" ours 20000,8000\n"
                                  "base \"E\" enemy 20000,20000\n")
                         .layout;
    const Canvas c = layout_preview(l, 32);
    const auto colour_at = [&](int x, int y) {
        const PreviewPixel p = preview_pixel(l, 32, x, y);
        return c.at(p.x, p.y);
    };
    // Areas, sampled away from their names (which sit at their middles).
    CHECK(colour_at(1200, 1200) == kPreviewWoods);
    CHECK(colour_at(5200, 1200) == kPreviewLake);
    CHECK(colour_at(9200, 1200) == kPreviewSea);
    CHECK(colour_at(13200, 1200) == kPreviewCity);
    CHECK(colour_at(17200, 1200) == kPreviewTown);
    CHECK(colour_at(21200, 1200) == kPreviewVillage);
    // Lines.
    CHECK(colour_at(3500, 8000) == kPreviewRiver);
    CHECK(colour_at(3500, 10000) == kPreviewRoad);
    CHECK(colour_at(3500, 12000) == kPreviewRailway);
    // Sites in their side's colour.
    CHECK(colour_at(20000, 8000) == kPreviewOurs);
    CHECK(colour_at(20000, 20000) == kPreviewEnemy);
}
