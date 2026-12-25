#include "core/dashboard_art.hpp"
#include "core/panel_painter.hpp"
#include "core/pixel_font.hpp"
#include "core/planes.hpp"
#include "core/weapons_box.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

namespace {

// The game's own art (assets/dashboard).
std::filesystem::path art_dir() {
    return std::filesystem::path(WOF_ASSETS_DIR) / "dashboard";
}

ArtLayout shipped() {
    std::ifstream in(art_dir() / "layout.txt");
    std::stringstream text;
    text << in.rdbuf();
    ArtLayout l;
    std::string errors;
    const bool ok = parse_art_layout(text.str(), l, errors);
    CAPTURE(errors);
    REQUIRE(ok);
    return l;
}

// The shipped layout with a solid picture of its own colour for every part, so a pixel says
// which part is on top there.
struct Painted {
    ArtLayout layout = shipped();
    ArtPictures art;
    std::map<std::string, Colour> own;

    Painted() {
        int n = 0;
        for (const auto& [name, r] : layout.parts) {
            const Colour c = rgb(1 + n / 200, n % 200, 201);
            ++n;
            own[name] = c;
            art[name] =
                Picture{r.w, r.h,
                        std::vector<Colour>(
                            static_cast<std::size_t>(r.w) * static_cast<std::size_t>(r.h), c)};
        }
    }

    // Leaves out these parts' pictures (they would cover what a test looks at).
    void without(std::initializer_list<const char*> parts) {
        for (const char* p : parts) {
            art.erase(p);
        }
    }

    Canvas paint(const PanelState& s) const {
        Canvas c(kPanelW, kPanelH);
        paint_panel(c, layout, art, s);
        return c;
    }

    // The pixel at the middle of a part's place.
    Colour middle(const Canvas& c, const char* part) const {
        const ArtRect& r = *layout.find(part);
        return c.at(r.x + r.w / 2, r.y + r.h / 2);
    }
};

int count(const Canvas& c, Colour colour, ArtRect in) {
    int n = 0;
    for (int y = in.y; y < in.y + in.h; ++y) {
        for (int x = in.x; x < in.x + in.w; ++x) {
            n += c.at(x, y) == colour ? 1 : 0;
        }
    }
    return n;
}

// Whether the colour is at (or beside) the point `radius` from the dial's middle at `angle`.
bool points(const Canvas& c, const ArtRect& dial, float angle, float radius, Colour colour) {
    const float a = angle * 3.14159265f / 180.0f;
    const auto x = static_cast<int>(dial.cx() + std::sin(a) * radius);
    const auto y = static_cast<int>(dial.cy() - std::cos(a) * radius);
    return count(c, colour, {x - 1, y - 1, 3, 3}) > 0;
}

} // namespace

TEST_CASE("The layout file reads, and says what's wrong or missing") {
    ArtLayout l;
    std::string errors;
    CHECK_FALSE(parse_art_layout("fill 1 2 3\n# note\nthing 1 2 3 4 5 6 7\n"
                                 "bad 1 2 x 4 5 6 7\nshort 1 2\n",
                                 l, errors));
    CHECK(l.fill == rgb(1, 2, 3));
    REQUIRE(l.find("thing") != nullptr);
    CHECK(l.find("thing")->cx() == doctest::Approx(2.5f));
    CHECK(l.colour("thing") == rgb(5, 6, 7));
    CHECK(errors.find("line 4: bad layout line for bad") != std::string::npos);
    CHECK(errors.find("line 5: bad layout line for short") != std::string::npos);
    CHECK(errors.find("layout has no airspeed_face") != std::string::npos);
}

TEST_CASE("The game's art is a whole panel, and every part has its picture") {
    const ArtLayout l = shipped();
    for (const auto& [name, r] : l.parts) {
        CAPTURE(name);
        CHECK(std::filesystem::exists(art_dir() / (name + ".png")));
        CHECK(r.x >= 0);
        CHECK(r.y >= 0);
        CHECK(r.x + r.w <= kPanelW);
        CHECK(r.y + r.h <= kPanelH);
    }
    // The targeting dial in the middle of its row (3 px left of the screen's, since the gauges are
    // spaced evenly beside the taller damage box: owner, 2026-12-10), airspeed and altimeter
    // either side.
    CHECK(l.find("target_face")->cx() == doctest::Approx(237.0f));
    CHECK(237.0f - l.find("airspeed_face")->cx() ==
          doctest::Approx(l.find("altimeter_face")->cx() - 237.0f));
}

TEST_CASE("Points just won are in the notices' colour on the strip, the rest as it was (#469)") {
    const Painted p;
    const ArtRect strip = *p.layout.find("message_background");
    const Colour amber = rgb(240, 188, 60);
    const auto lit = [&](const Canvas& c) {
        std::vector<int> columns;
        for (int x = strip.x; x < strip.x + strip.w; ++x) {
            for (int y = strip.y; y < strip.y + strip.h; ++y) {
                if (c.at(x, y) == amber) {
                    columns.push_back(x);
                    break;
                }
            }
        }
        return columns;
    };
    PanelState s;
    s.message = "POINTS 1,240 + 120   CHAIN X2.0";
    CHECK(lit(p.paint(s)).empty());
    s.accent = " + 120";
    const std::vector<int> columns = lit(p.paint(s));
    REQUIRE_FALSE(columns.empty());
    // The + to the last 0, after "POINTS 1,240 ".
    const int left = static_cast<int>(std::floor(strip.cx())) - text_width(s.message) / 2;
    CHECK(columns.front() == left + 13 * kGlyphAdvance);
    CHECK(columns.back() == left + 17 * kGlyphAdvance + kGlyphW - 1);
    s.accent = "not there";
    CHECK(lit(p.paint(s)).empty());
}

TEST_CASE("Needles are lines in their part's colour, pointing at the reading") {
    Painted p;
    p.without({"airspeed_hub"});
    const ArtRect dial = *p.layout.find("airspeed_face");
    const Colour needle = p.layout.colour("airspeed_needle");
    const float reach = dial.cy() - static_cast<float>(p.layout.find("airspeed_needle")->y);
    PanelState s;
    for (const float mph : {60.0f, 150.0f, 270.0f}) {
        CAPTURE(mph);
        s.speed_mph = mph;
        const float angle = airspeed_angle(mph, UnitSystem::Imperial);
        const Canvas c = p.paint(s);
        CHECK(points(c, dial, angle, reach * 0.7f, needle));
        CHECK_FALSE(points(c, dial, angle + 90.0f, reach * 0.7f, needle));
    }
}

TEST_CASE("The altimeter's small third needle: a thin line with a triangle tip, under the others") {
    Painted p;
    p.without({"altimeter_hub"});
    const ArtRect dial = *p.layout.find("altimeter_face");
    const ArtRect* third = p.layout.find("altimeter_needle_third");
    REQUIRE(third != nullptr);
    // Between the short needle and the long one in reach, in the long one's colour; its picture
    // is three pixels wide for the triangle.
    const float reach = dial.cy() - static_cast<float>(third->y);
    CHECK(reach == doctest::Approx(15.0f));
    CHECK(reach > dial.cy() - static_cast<float>(p.layout.find("altimeter_needle_short")->y));
    CHECK(reach < dial.cy() - static_cast<float>(p.layout.find("altimeter_needle_long")->y));
    CHECK(third->w == 3);
    CHECK(p.layout.colour("altimeter_needle_third") == p.layout.colour("altimeter_needle_long"));

    // Each needle in a colour of its own here, so a pixel says which is on top.
    const Colour tens = rgb(1, 2, 3);
    const Colour thousands = rgb(4, 5, 6);
    const Colour hundreds = rgb(7, 8, 9);
    p.layout.colours["altimeter_needle_third"] = tens;
    p.layout.colours["altimeter_needle_short"] = thousands;
    p.layout.colours["altimeter_needle_long"] = hundreds;
    const int cx = static_cast<int>(dial.cx());
    const int cy = static_cast<int>(dial.cy());

    // 25,000 ft: the third needle at 2.5 of 10, straight right (the short one down, the long up).
    PanelState s;
    s.height_u = 25000.0f / kFeetPerU;
    const Canvas c = p.paint(s);
    CHECK(points(c, dial, 90.0f, reach * 0.6f, tens));
    const auto across = [&](int x) { return count(c, tens, {x, cy - 3, 1, 7}); };
    const int tip = cx + 15;
    CHECK(across(tip) == 1);     // its point,
    CHECK(across(tip - 1) == 3); // the triangle three pixels across behind it,
    CHECK(across(tip - 6) == 1); // a line one pixel wide,
    CHECK(across(tip + 1) == 0); // and no further

    // It sways with the altimeter's other needles (the needle wag, without lag), the same
    // pixels at its tip.
    s.quiver_px[static_cast<std::size_t>(Gauge::Altimeter)] = 6.0f;
    const Canvas swayed = p.paint(s);
    CHECK(points(swayed, dial, 90.0f + Painter::arc_deg(6.0f, reach), reach * 0.6f, tens));
    CHECK_FALSE(points(swayed, dial, 90.0f, reach * 0.6f, tens));
    s.quiver_px = {};

    // At 0 all three point up: the long needle covers the third's line, and its triangle shows
    // either side of it.
    s.height_u = 0.0f;
    const Canvas up = p.paint(s);
    CHECK(up.at(cx, cy - 14) == hundreds);
    CHECK(up.at(cx - 1, cy - 14) == tens);
    CHECK(up.at(cx + 1, cy - 14) == tens);
    // The short needle covers it too.
    p.layout.parts.erase("altimeter_needle_long");
    CHECK(p.paint(s).at(cx, cy - 6) == thousands);
}

TEST_CASE("German planes get the German markings") {
    Painted p;
    p.without({"airspeed_needle", "airspeed_hub"});
    PanelState s;
    const auto corner = [&p](const Canvas& c, const char* part) {
        const ArtRect& r = *p.layout.find(part);
        return c.at(r.x + 1, r.y + 1); // clear of the needle
    };
    CHECK(corner(p.paint(s), "airspeed_markings_us") == p.own["airspeed_markings_us"]);
    s.nation = Nation::Germany;
    CHECK(corner(p.paint(s), "airspeed_markings_de") == p.own["airspeed_markings_de"]);
}

TEST_CASE("The airspeed dial marks the stall speed: red up to it, amber above") {
    const Painted p;
    const ArtRect face = *p.layout.find("airspeed_face");
    const Colour red = rgb(232, 60, 44);
    const Colour amber = rgb(240, 188, 60);
    PanelState s;
    const Canvas none = p.paint(s);
    CHECK(count(none, red, face) == 0);
    CHECK(count(none, amber, face) == 0);
    s.stall_mph = 100.0f;
    s.stall_warn_mph = 60.0f;
    const Canvas slow = p.paint(s);
    CHECK(count(slow, red, face) > 0);
    CHECK(count(slow, amber, face) > 0);
    s.stall_mph = 200.0f; // a tighter turn, a longer red arc
    CHECK(count(p.paint(s), red, face) > count(slow, red, face));
    // It's on the left of the dial, where the low speeds are.
    const ArtRect right{face.x + face.w / 2, face.y, face.w / 2, face.h};
    CHECK(count(slow, red, right) == 0);
}

TEST_CASE("Warning lights go on with their warnings") {
    const Painted p;
    PanelState s;
    const auto shows = [&](const std::string& lamp, const char* state) {
        const Canvas c = p.paint(s);
        return p.middle(c, (lamp + "_on").c_str()) == p.own.at(lamp + state);
    };
    for (const char* name : {"stall", "engine", "fuel", "edge", "down", "blast"}) {
        CAPTURE(name);
        CHECK(shows(std::string("lamp_") + name, "_off"));
    }
    s.stall = true;
    s.engines = 2;
    s.engine_running = {true, false};
    s.edge = true;
    CHECK(shows("lamp_stall", "_on"));
    CHECK(shows("lamp_engine", "_on"));
    CHECK(shows("lamp_edge", "_on"));
    CHECK(shows("lamp_fuel", "_off"));

    // Close to a stall, its light flashes: on and off every 8 ticks.
    s.stall = false;
    s.stall_warning = true;
    s.tick = 0;
    CHECK(shows("lamp_stall", "_on"));
    s.tick = 8;
    CHECK(shows("lamp_stall", "_off"));

    // Low fuel keeps the FUEL light on; a leak blinks it, once a second at the least.
    s.stall_warning = false;
    s.low_fuel = true;
    s.tick = 30;
    CHECK(shows("lamp_fuel", "_on"));
    s.leak_blink_hz = 1.0f;
    s.tick = 0;
    CHECK(shows("lamp_fuel", "_on"));
    s.tick = 30;
    CHECK(shows("lamp_fuel", "_off"));
    s.tick = 60;
    CHECK(shows("lamp_fuel", "_on"));
}

TEST_CASE(
    "The status lamps are flat bars and the runway lamp one of them, all clear of the dials") {
    const ArtLayout l = shipped();
    for (const char* name : {"stall", "engine", "fuel", "edge", "down", "blast"}) {
        for (const char* state : {"_on", "_off"}) {
            const std::string part = std::string("lamp_") + name + state;
            CAPTURE(part);
            REQUIRE(l.find(part) != nullptr);
            CHECK(l.find(part)->w == 15);
            CHECK(l.find(part)->h == 6);
        }
    }
    const auto apart = [](const ArtRect& a, const ArtRect& b) {
        return a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y;
    };
    for (const char* colour : {"green", "yellow", "red"}) {
        const std::string part = std::string("runway_lamp_") + colour;
        CAPTURE(part);
        REQUIRE(l.find(part) != nullptr);
        const ArtRect lamp = *l.find(part);
        CHECK(lamp.w == 15);
        CHECK(lamp.h == 6);
        for (const char* other :
             {"target_face", "tach_face", "runway_face", "message_background"}) {
            CAPTURE(other);
            CHECK(apart(lamp, *l.find(other)));
        }
    }
}

namespace {

PanelState armed_plane() {
    PanelState s;
    s.ammo = {AmmoCounter{".30", 507}, AmmoCounter{".50", 200}, AmmoCounter{"20mm", 0}};
    s.ammo_count = 2;
    s.bombs_full = 4;
    s.bombs = 3;
    s.bomb_lb = 100.0f;
    return s;
}

} // namespace

TEST_CASE("The weapons box: every part is shipped at its size, the box clear of its neighbours") {
    const ArtLayout l = shipped();
    const auto size = [&l](const char* name, int w, int h) {
        CAPTURE(name);
        REQUIRE(l.find(name) != nullptr);
        CHECK(l.find(name)->w == w);
        CHECK(l.find(name)->h == h);
    };
    size("weapons_background", 64, 62);
    size("weapons_drum", 7, 7);
    size("weapons_lamp_on", 7, 7);
    size("weapons_lamp_off", 7, 7);
    size("weapons_dot_on", 3, 3);
    size("weapons_dot_off", 3, 3);
    size("weapons_pick_on", 3, 7);
    size("weapons_pick_off", 3, 7);
    const ArtRect box = *l.find("weapons_background");
    CHECK(box.x == 94);
    CHECK(box.y == 5);
    CHECK(box.x + box.w <= kPanelW);
    CHECK(box.y + box.h <= kPanelH);
    for (const auto& [name, r] : l.parts) {
        if (name.rfind("weapons_", 0) == 0 || name == "panel_background") {
            continue;
        }
        CAPTURE(name);
        CHECK((box.x + box.w <= r.x || r.x + r.w <= box.x || box.y + box.h <= r.y ||
               r.y + r.h <= box.y));
    }
    // The old boxes' parts are gone.
    for (const char* old : {"ammo_background", "ammo_drum", "ammo_label", "bombs_background",
                            "bombs_title", "bombs_lamp_on", "bombs_lamp_off"}) {
        CHECK(l.find(old) == nullptr);
    }
}

TEST_CASE(
    "The weapons box paints a drum for each digit and a lamp for each bomb, lit while aboard") {
    const Painted p;
    const ArtRect box = *p.layout.find("weapons_background");
    const Colour drum = p.layout.colour("weapons_drum");
    const PanelState s = armed_plane();
    const WeaponsBox rows = weapons_box(s);
    const Canvas c = p.paint(s);
    REQUIRE(rows.rows.size() == 3);
    for (const WeaponRow& row : rows.rows) {
        if (row.kind == RowKind::Gun) {
            for (int cell = 0; cell < kAmmoDrums; ++cell) {
                CHECK(c.at(box.x + kGunDrumX + kWeaponCellPitch * cell, box.y + row.top) == drum);
            }
            continue;
        }
        CHECK(c.at(box.x + kWeaponPickX, box.y + row.top) == p.own.at("weapons_pick_on"));
        REQUIRE(row.lamps.size() == 4);
        for (const LampSpot& lamp : row.lamps) {
            const Colour want = p.own.at(lamp.lit ? "weapons_lamp_on" : "weapons_lamp_off");
            CHECK(c.at(box.x + lamp.x, box.y + lamp.y) == want);
        }
    }
    // The divider: a dark line over a light one, between the guns and the bombs.
    CHECK(c.at(box.x + kWeaponPickX, box.y + rows.divider) == rgb(26, 26, 20));
    CHECK(c.at(box.x + kWeaponPickX, box.y + rows.divider + 1) == rgb(104, 108, 74));
    // A plane with no bombs: no divider, no lamps.
    PanelState guns = armed_plane();
    guns.bombs_full = 0;
    const Canvas plain = p.paint(guns);
    CHECK(count(plain, p.own.at("weapons_lamp_on"), box) == 0);
    CHECK(count(plain, p.own.at("weapons_pick_on"), box) == 0);
    CHECK(plain.at(box.x + kWeaponPickX, box.y + rows.divider) != rgb(26, 26, 20));
}

TEST_CASE("Many rounds step down to small lamps, still lit from the first") {
    const Painted p;
    const ArtRect box = *p.layout.find("weapons_background");
    PanelState s = armed_plane();
    s.bombs_full = 6;
    s.bombs = 4;
    const Canvas c = p.paint(s);
    const WeaponsBox rows = weapons_box(s);
    int lit = 0;
    for (const LampSpot& lamp : rows.rows.back().lamps) {
        CHECK(lamp.size == 3);
        const bool shows = c.at(box.x + lamp.x, box.y + lamp.y) == p.own.at("weapons_dot_on");
        lit += shows ? 1 : 0;
        CHECK(shows == lamp.lit);
    }
    CHECK(lit == 4);
}

TEST_CASE("A cracked heavy-weapons display blinks its lamps; shot down they all go out") {
    const Painted p;
    const ArtRect box = *p.layout.find("weapons_background");
    PanelState s = armed_plane();
    const WeaponsBox rows = weapons_box(s);
    const WeaponRow& heavy = rows.rows.back();
    s.fault[static_cast<std::size_t>(Gauge::Bombs)].blank = true;
    const Canvas blank = p.paint(s);
    for (const LampSpot& lamp : heavy.lamps) {
        CHECK(blank.at(box.x + lamp.x, box.y + lamp.y) == p.own.at("weapons_background"));
    }
    CHECK(count(blank, p.own.at("weapons_pick_on"), box) == 0);
    // The guns' drums carry on.
    CHECK(blank.at(box.x + kGunDrumX, box.y + rows.rows[0].top) == p.layout.colour("weapons_drum"));

    s.fault[static_cast<std::size_t>(Gauge::Bombs)].blank = false;
    s.wrecked = true;
    const Canvas wreck = p.paint(s);
    CHECK(count(wreck, p.own.at("weapons_lamp_on"), box) == 0);
    CHECK(count(wreck, p.own.at("weapons_pick_on"), box) == 0);
    CHECK(wreck.at(box.x + heavy.lamps[0].x, box.y + heavy.lamps[0].y) ==
          p.own.at("weapons_lamp_off"));
    CHECK(wreck.at(box.x + kWeaponPickX, box.y + heavy.top) == p.own.at("weapons_pick_off"));
}

TEST_CASE("The guns' crack and the heavy weapons' crack sit in their own parts of the box") {
    Painted p;
    const Colour crack = rgb(1, 250, 2);
    p.art["crack_box_a"] = Picture{60, 24, std::vector<Colour>(60 * 24, crack)};
    const ArtRect box = *p.layout.find("weapons_background");
    PanelState s = armed_plane();
    const WeaponsBox rows = weapons_box(s);
    const auto centre = [&](int middle) { return box.y + std::clamp(middle, 12, box.h - 12); };
    s.crack[static_cast<std::size_t>(Gauge::Ammo)] = 1;
    const Canvas guns = p.paint(s);
    const int guns_y = centre(rows.split / 2);
    CHECK(guns.at(box.x + box.w / 2, guns_y) == crack);
    CHECK(guns.at(box.x + box.w / 2, centre((rows.split + box.h) / 2)) != crack);

    s.crack[static_cast<std::size_t>(Gauge::Ammo)] = 0;
    s.crack[static_cast<std::size_t>(Gauge::Bombs)] = 1;
    const Canvas bombs = p.paint(s);
    CHECK(bombs.at(box.x + box.w / 2, centre((rows.split + box.h) / 2)) == crack);
    CHECK(bombs.at(box.x + box.w / 2, guns_y) != crack);
    // Never outside the box.
    for (const Canvas* c : {&guns, &bombs}) {
        for (int x = box.x; x < box.x + box.w; ++x) {
            CHECK(c->at(x, box.y - 1) != crack);
            CHECK(c->at(x, box.y + box.h) != crack);
        }
    }
}

namespace {

// The tops and heights of the rows of drums down the first drum's left edge.
std::vector<std::pair<int, int>> drum_rows(const Canvas& c, int x, Colour drum) {
    std::vector<std::pair<int, int>> rows;
    for (int y = 0; y < kPanelH; ++y) {
        if (c.at(x, y) != drum) {
            continue;
        }
        if (rows.empty() || c.at(x, y - 1) != drum) {
            rows.emplace_back(y, 0);
        }
        ++rows.back().second;
    }
    return rows;
}

// What a row of drums reads from the left: each drum's digit matched against the font ('?' for
// none), on along the row while there is a drum.
std::string reads(const Canvas& c, const ArtRect& drum, Colour colour, int top, int tall) {
    std::string out;
    for (int x = drum.x; c.at(x, top) == colour; x += drum.w + 1) {
        const int gx = x + (drum.w - kGlyphW) / 2;
        const int gy = top + (tall - kGlyphH) / 2;
        char found = '?';
        for (char d = '0'; d <= '9' && found == '?'; ++d) {
            bool same = true;
            for (int row = 0; row < kGlyphH; ++row) {
                for (int col = 0; col < kGlyphW; ++col) {
                    const bool ink = c.at(gx + col, gy + row) != colour;
                    same = same && ink == glyph_pixel(glyph_of(d), col, row);
                }
            }
            found = same ? d : '?';
        }
        out += found;
    }
    return out;
}

} // namespace

TEST_CASE("Each gun row of the weapons box reads its rounds on five drums, all inside the box") {
    Painted p;
    const Colour drum_colour = p.layout.colour("weapons_drum");
    const ArtRect box = *p.layout.find("weapons_background");
    const ArtRect drum{box.x + kGunDrumX, box.y, kWeaponRowH, kWeaponRowH};
    // The longest gun name ends before the first drum; the fifth ends inside the box's rim.
    CHECK(gun_name_x(text_width("20mm")) + text_width("20mm") < kGunDrumX);
    CHECK(kGunDrumX + kWeaponCellPitch * (kAmmoDrums - 1) + kWeaponRowH <= box.w - 1);
    PanelState s;
    s.ammo = {AmmoCounter{".303", 12000}, AmmoCounter{"20mm", 480}, AmmoCounter{".50", 0}};
    const std::array<const char*, 3> want = {"12000", "00480", "00000"};
    for (int n = 1; n <= 3; ++n) {
        CAPTURE(n);
        s.ammo_count = n;
        const Canvas c = p.paint(s);
        const auto rows = drum_rows(c, drum.x, drum_colour);
        REQUIRE(rows.size() == static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) {
            CAPTURE(i);
            const auto [top, tall] = rows[static_cast<std::size_t>(i)];
            CHECK(tall == kWeaponRowH);
            CHECK(reads(c, drum, drum_colour, top, tall) == want[static_cast<std::size_t>(i)]);
            // Nothing of the drums on the rim or past it.
            for (int x = box.x + box.w - 1; x < box.x + box.w + 8; ++x) {
                CHECK(count(c, drum_colour, {x, top, 1, tall}) == 0);
            }
        }
    }
    // The most it shows is 99,999; more stays there, and fewer than none reads nought.
    s.ammo_count = 1;
    for (const auto& [rounds, shown] : {std::pair{99999, "99999"}, std::pair{9999, "09999"},
                                        std::pair{123456, "99999"}, std::pair{-3, "00000"}}) {
        CAPTURE(rounds);
        s.ammo[0].rounds = rounds;
        const Canvas c = p.paint(s);
        const auto rows = drum_rows(c, drum.x, drum_colour);
        REQUIRE(rows.size() == 1u);
        CHECK(reads(c, drum, drum_colour, rows[0].first, rows[0].second) == shown);
    }
}

TEST_CASE("The targeting dial shows its range and green rim only with a target") {
    const Painted p;
    const ArtRect dial = *p.layout.find("target_face");
    PanelState s;
    // Aid off: the dial and its ring stay, with LEAD above the ring and OFF below it.
    const ArtRect ring = *p.layout.find("target_ring");
    const Colour words = rgb(230, 226, 204);
    const ArtRect above{ring.x - 16, ring.y - 8, ring.w + 32, 7};
    const ArtRect below{ring.x - 4, ring.y + ring.h + 1, ring.w + 8, 7};
    const Canvas off = p.paint(s);
    CHECK(count(off, p.own.at("target_face"), dial) > 0);
    CHECK(p.middle(off, "target_ring") == p.own.at("target_ring"));
    CHECK(count(off, words, above) > 30);
    CHECK(count(off, words, below) > 12);
    // No needles or range, whatever the lock says: the same dial with an enemy as without.
    PanelState with_enemy;
    with_enemy.locked = true;
    with_enemy.aim_turn_deg = 20.0f;
    with_enemy.target_ft = 480.0f;
    with_enemy.on_target = true;
    const Canvas same = p.paint(with_enemy);
    int differ = 0;
    for (int y = dial.y; y < dial.y + dial.h; ++y) {
        for (int x = dial.x; x < dial.x + dial.w; ++x) {
            differ += same.at(x, y) == off.at(x, y) ? 0 : 1;
        }
    }
    CHECK(differ == 0);
    CHECK(count(off, p.layout.colour("target_needle_pitch"), dial) == 0);
    s.targeting = true;
    const ArtRect under{static_cast<int>(dial.cx()) - 6, static_cast<int>(dial.cy()) + 9, 12, 7};
    const Colour ink = rgb(230, 226, 204);
    CHECK(count(p.paint(s), ink, under) == 0);
    CHECK(count(p.paint(s), p.own.at("target_hit_rim"), dial) == 0);
    s.locked = true;
    s.target_ft = 480.0f;
    CHECK(count(p.paint(s), ink, under) > 8);
    s.on_target = true;
    CHECK(count(p.paint(s), p.own.at("target_hit_rim"), dial) > 0);
}

TEST_CASE("The targeting dial's LEAD reads AUTO while auto-targeting holds") {
    Painted p;
    p.without({"target_face", "target_ring"});
    const ArtRect lead = *p.layout.find("target_lead");
    const Colour amber = p.layout.colour("target_lead");
    PanelState s;
    s.targeting = true;
    s.locked = true;
    s.lead = true;
    CHECK(count(p.paint(s), p.own.at("target_lead"), lead) > 0);
    s.auto_holding = true;
    const Canvas c = p.paint(s);
    CHECK(count(c, p.own.at("target_lead"), lead) == 0); // AUTO in its place,
    CHECK(count(c, amber, lead) > 20);                   // in its amber
}

TEST_CASE("The damage diagram fills the body with the fuselage's colour; the pilot has a light") {
    const Painted p;
    const ArtRect box = *p.layout.find("damage_background");
    const ArtRect light = *p.layout.find("damage_pilot_light");
    PanelState s;
    const auto pixels = [&](float health) { return count(p.paint(s), damage_tint(health), box); };
    const auto set = [&s](Part part, float h) { s.health[static_cast<std::size_t>(part)] = h; };
    const int whole = pixels(1.0f);
    CHECK(whole > 150); // a filled body, not just outlines
    set(Part::Fuselage, 0.1f);
    CHECK(pixels(0.1f) > 60);
    CHECK(pixels(1.0f) < whole - 60);
    set(Part::Fuselage, 0.0f);
    CHECK(pixels(0.1f) == 0);
    CHECK(pixels(0.0f) > 60); // gone: the body turns grey, still there
    set(Part::Fuselage, 1.0f);
    set(Part::LeftWing, 0.0f);
    CHECK(pixels(0.0f) > 20); // so does a lost wing
    set(Part::LeftWing, 1.0f);
    set(Part::Cockpit, 0.4f);
    const Canvas c = p.paint(s);
    CHECK(count(c, damage_tint(0.4f), box) == (light.w - 2) * (light.h - 2));
    CHECK(p.middle(c, "damage_pilot_light") == damage_tint(0.4f));
}

TEST_CASE("On a twin with its engines out on its wings, the diagram's engine goes with its wing") {
    // A lost wing is drawn grey, as gone; its engine goes with it (owner, 2026-12-05), whatever
    // its own health. Each engine here has a health, and so a colour, of its own.
    const Painted p;
    const ArtRect box = *p.layout.find("damage_background");
    const auto pixels = [&](const PanelState& s, float health) {
        return count(p.paint(s), damage_tint(health), box);
    };
    const auto set = [](PanelState& s, Part part, float h) {
        s.health[static_cast<std::size_t>(part)] = h;
    };
    constexpr float kLeft = 0.5f;
    constexpr float kRight = 0.8f;
    for (const ModelId model :
         {ModelId::B6, ModelId::Do23, ModelId::B10, ModelId::He111, ModelId::Heyford,
          ModelId::Blenheim, ModelId::Bf110, ModelId::P38, ModelId::Beaufighter, ModelId::Ki45}) {
        CAPTURE(static_cast<int>(model));
        PanelState s;
        s.model = model;
        set(s, Part::Engine, kLeft);
        set(s, Part::Engine2, kRight);
        CHECK(pixels(s, kLeft) > 8);
        CHECK(pixels(s, kRight) > 8);
        set(s, Part::LeftWing, 0.0f);
        CHECK(pixels(s, kLeft) == 0); // gone with the left wing
        CHECK(pixels(s, kRight) > 8);
        set(s, Part::LeftWing, 1.0f);
        set(s, Part::RightWing, 0.0f);
        CHECK(pixels(s, kLeft) > 8);
        CHECK(pixels(s, kRight) == 0); // and the right
    }
    // A single-engined fighter's engine is in its nose, and the F-22's two are in its body: they
    // stay, both wings lost.
    for (const ModelId model : {ModelId::P26, ModelId::Bf109E, ModelId::Spitfire5b, ModelId::F22}) {
        CAPTURE(static_cast<int>(model));
        PanelState s;
        s.model = model;
        set(s, Part::Engine, kLeft);
        set(s, Part::LeftWing, 0.0f);
        set(s, Part::RightWing, 0.0f);
        CHECK(pixels(s, kLeft) > 8);
    }
}

TEST_CASE("Every plane's damage diagram fits: 3 px inside its box, and clear of the PILOT label") {
    // The widest planes used to touch the box's sides, and long tails ran under the label (#301).
    const Painted p;
    const ArtRect box = *p.layout.find("damage_background");
    const ArtRect light = *p.layout.find("damage_pilot_light");
    const ArtRect label = *p.layout.find("damage_pilot_label");
    const int label_top = std::min(light.y, label.y);
    const Colour whole = damage_tint(1.0f);
    for (int m = 0; m < kModels; ++m) {
        CAPTURE(m);
        PanelState s;
        s.model = static_cast<ModelId>(m);
        const Canvas c = p.paint(s);
        int drawn = 0;
        int stray = 0;
        for (int y = box.y; y < box.y + box.h; ++y) {
            for (int x = box.x; x < box.x + box.w; ++x) {
                const bool in_light =
                    x >= light.x && x < light.x + light.w && y >= light.y && y < light.y + light.h;
                if (in_light || c.at(x, y) != whole) {
                    continue;
                }
                ++drawn;
                const bool room = x >= box.x + 3 && x <= box.x + box.w - 4 && y >= box.y + 3 &&
                                  y <= label_top - 3;
                stray += room ? 0 : 1;
            }
        }
        CHECK(drawn > 100);
        CHECK(stray == 0);
    }
}

TEST_CASE("Damage shades smoothly from green through yellow and orange to red") {
    CHECK(damage_tint(1.0f) == rgb(100, 206, 96));
    CHECK(damage_tint(2.0f / 3.0f) == rgb(236, 214, 70));
    CHECK(damage_tint(1.0f / 3.0f) == rgb(242, 138, 46));
    CHECK(damage_tint(0.001f) == rgb(234, 62, 46));
    CHECK(damage_tint(0.0f) == rgb(112, 112, 112));
    // Every rifle round on a 40 HP part (5%) changes the colour.
    for (int hits = 0; hits < 19; ++hits) {
        CAPTURE(hits);
        CHECK(damage_tint(1.0f - 0.05f * static_cast<float>(hits)) !=
              damage_tint(1.0f - 0.05f * static_cast<float>(hits + 1)));
    }
}

TEST_CASE("Painting with no art at all still works") {
    const ArtLayout l;
    Canvas c(kPanelW, kPanelH);
    paint_panel(c, l, {}, PanelState{});
    CHECK(c.at(10, 10) == l.fill);
}

TEST_CASE("Needle wag turns the needle and slides the ball; a wreck ignores it") {
    Painted p;
    p.without({"airspeed_hub", "turnbank_tube", "turnbank_hub"});
    const ArtRect dial = *p.layout.find("airspeed_face");
    const Colour needle = p.layout.colour("airspeed_needle");
    PanelState s;
    s.speed_mph = 300.0f; // straight up
    CHECK(points(p.paint(s), dial, 0.0f, 15.0f, needle));
    s.wag_deg[static_cast<std::size_t>(Gauge::Airspeed)] = 60.0f;
    CHECK(points(p.paint(s), dial, 60.0f, 15.0f, needle));
    CHECK_FALSE(points(p.paint(s), dial, 0.0f, 15.0f, needle));

    const ArtRect tube = *p.layout.find("turnbank_ball");
    const Colour ball = p.own["turnbank_ball"];
    const int run = (p.layout.find("turnbank_tube")->w - tube.w) / 2;
    const Canvas centred = p.paint(PanelState{});
    CHECK(centred.at(tube.x, tube.y) == ball);
    PanelState slid;
    slid.ball_wag = 1.0f;
    CHECK(p.paint(slid).at(tube.x + run + tube.w - 1, tube.y) == ball);
    CHECK(p.paint(slid).at(tube.x, tube.y) != ball);

    s.wrecked = true;
    const Canvas wreck = p.paint(s);
    s.wag_deg = {};
    CHECK(p.paint(s).pixels() == wreck.pixels());
}

TEST_CASE("Shot down, the runway lamp goes out: its glass and glint dull, its rim left") {
    Painted p;
    const Colour rim = rgb(152, 139, 97);
    const Colour glass = rgb(110, 220, 90);
    const ArtRect at = *p.layout.find("runway_lamp_green");
    Picture lamp{
        at.w, at.h,
        std::vector<Colour>(static_cast<std::size_t>(at.w) * static_cast<std::size_t>(at.h), rim)};
    const auto cell = [&](int x, int y) -> Colour& {
        return lamp.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(at.w) +
                           static_cast<std::size_t>(x)];
    };
    for (int y = 2; y <= 3; ++y) {
        for (int x = 2; x < at.w - 2; ++x) {
            cell(x, y) = glass;
        }
    }
    cell(2, 2) = kLitGlint;
    p.art["runway_lamp_green"] = lamp;

    PanelState s; // the runway is open: green
    const Canvas lit = p.paint(s);
    CHECK(lit.at(at.x + 7, at.y + 3) == glass);
    CHECK(lit.at(at.x + 2, at.y + 2) == kLitGlint);

    s.wrecked = true;
    const Canvas out = p.paint(s);
    CHECK(out.at(at.x + 7, at.y + 3) == kOutGlass);
    CHECK(out.at(at.x + 2, at.y + 2) == kOutGlint);
    CHECK(out.at(at.x, at.y) == rim);
}

namespace {

// Whether two paintings are the same inside a rectangle.
bool same_in(const Canvas& a, const Canvas& b, const ArtRect& r) {
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            if (a.at(x, y) != b.at(x, y)) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

TEST_CASE("Power-on: a reading swings from its rest to itself, past it, and is exact at 1") {
    CHECK(swung(-150.0f, -15.0f, 0.0f) == -150.0f);
    CHECK(swung(-150.0f, -15.0f, 0.5f) == doctest::Approx(-82.5f));
    CHECK(swung(-150.0f, -15.0f, 1.25f) == doctest::Approx(18.75f)); // not held at the reading
    for (const float reading : {0.1f, -14.999f, 123.456f, 359.9f}) {
        CHECK(swung(-150.0f, reading, 1.0f) == reading); // bit for bit
    }
    // The damage diagram's brightness: each colour scaled, its alpha kept; black at none, as it
    // was at 1.
    CHECK(dimmed(rgb(200, 100, 50, 128), 0.5f) == rgb(100, 50, 25, 128));
    CHECK(dimmed(rgb(200, 100, 50), 0.3f) == rgb(60, 30, 15));
    CHECK(dimmed(rgb(200, 100, 50), 0.0f) == rgb(0, 0, 0));
    CHECK(dimmed(rgb(200, 100, 50), -1.0f) == rgb(0, 0, 0));
    CHECK(dimmed(rgb(201, 99, 7, 40), 1.0f) == rgb(201, 99, 7, 40));
    CHECK(dimmed(rgb(201, 99, 7), 2.0f) == rgb(201, 99, 7));
}

TEST_CASE("Power-on: the needles swing up from where their dials read zero to their readings") {
    Painted p;
    p.without({"airspeed_hub", "altimeter_hub", "tach_hub"});
    const auto reach = [&p](const char* dial, const char* needle) {
        return p.layout.find(dial)->cy() - static_cast<float>(p.layout.find(needle)->y);
    };
    const auto at = [](PanelState s, float swing) {
        s.swing = swing;
        return s;
    };

    SUBCASE("Airspeed: from the dial's 0 to 270 mph, past it, and on its wagging needle") {
        const ArtRect dial = *p.layout.find("airspeed_face");
        const Colour needle = p.layout.colour("airspeed_needle");
        const float r = reach("airspeed_face", "airspeed_needle") * 0.7f;
        PanelState s;
        s.speed_mph = 270.0f;
        const float rest = airspeed_angle(0.0f, UnitSystem::Imperial);
        const float reading = airspeed_angle(270.0f, UnitSystem::Imperial);
        REQUIRE(rest == doctest::Approx(-150.0f));
        REQUIRE(reading == doctest::Approx(-15.0f));
        // At 0 the dial is as it is at a standstill.
        CHECK(same_in(p.paint(at(s, 0.0f)), p.paint(PanelState{}), dial));
        const Canvas half = p.paint(at(s, 0.5f));
        CHECK(points(half, dial, -82.5f, r, needle));
        CHECK_FALSE(points(half, dial, reading, r, needle));
        CHECK_FALSE(points(half, dial, rest, r, needle));
        const Canvas full = p.paint(s); // 1, the default
        CHECK(points(full, dial, reading, r, needle));
        CHECK_FALSE(points(full, dial, -82.5f, r, needle));
        const Canvas over = p.paint(at(s, 1.25f)); // springing past the reading
        CHECK(points(over, dial, 18.75f, r, needle));
        CHECK_FALSE(points(over, dial, reading, r, needle));

        // The swing takes the needle as the wag leaves it: 300 mph (straight up) wagged 60
        // degrees on, half way from the rest is 45 degrees left of up.
        s.speed_mph = 300.0f;
        s.wag_deg[static_cast<std::size_t>(Gauge::Airspeed)] = 60.0f;
        const Canvas wagged = p.paint(at(s, 0.5f));
        CHECK(points(wagged, dial, -45.0f, r, needle));
        CHECK_FALSE(points(wagged, dial, -75.0f, r, needle));
    }

    SUBCASE("The altimeter rounds to the height swung up, its needles through whole turns") {
        const ArtRect dial = *p.layout.find("altimeter_face");
        const Colour tens = rgb(1, 2, 3);
        const Colour thousands = rgb(4, 5, 6);
        const Colour hundreds = rgb(7, 8, 9);
        p.layout.colours["altimeter_needle_third"] = tens;
        p.layout.colours["altimeter_needle_short"] = thousands;
        p.layout.colours["altimeter_needle_long"] = hundreds;
        const std::array<std::pair<const char*, Colour>, 3> needles = {
            {{"altimeter_needle_long", hundreds},
             {"altimeter_needle_short", thousands},
             {"altimeter_needle_third", tens}}};
        PanelState s;
        s.height_u = 8700.0f / kFeetPerU;
        // Where each needle points for the height swung up: long, short, third.
        const auto angles = [&s](float swing) {
            const AltimeterAngles a = altimeter_angles(s.height_u * swing, UnitSystem::Imperial);
            return std::array<float, 3>{a.hundreds, a.thousands, a.ten_thousands};
        };
        // At 1 it's exactly the height's reading, bit for bit.
        const AltimeterAngles reading = altimeter_angles(s.height_u, UnitSystem::Imperial);
        const std::array<float, 3> full = {reading.hundreds, reading.thousands,
                                           reading.ten_thousands};
        CHECK(angles(1.0f) == full);
        REQUIRE(full[0] == doctest::Approx(252.0f).epsilon(0.001));
        REQUIRE(full[1] == doctest::Approx(313.2f).epsilon(0.001));
        REQUIRE(full[2] == doctest::Approx(31.32f).epsilon(0.001));
        // 0.3 of the way is 2,610 ft: the long needle has been round twice and is at 610.
        REQUIRE(angles(0.3f)[0] == doctest::Approx(219.6f).epsilon(0.001));
        // 1.25 (the overshoot) is 10,875 ft.
        REQUIRE(angles(1.25f)[0] == doctest::Approx(315.0f).epsilon(0.001));

        // At 0 the dial is as at zero.
        CHECK(same_in(p.paint(at(s, 0.0f)), p.paint(PanelState{}), dial));
        for (const float swing : {0.3f, 1.0f, 1.25f}) {
            CAPTURE(swing);
            const Canvas c = p.paint(at(s, swing));
            const std::array<float, 3> want = angles(swing);
            for (std::size_t i = 0; i < needles.size(); ++i) {
                const char* name = needles[i].first;
                CAPTURE(name);
                const float r = reach("altimeter_face", name) * 0.6f;
                CHECK(points(c, dial, want[i], r, needles[i].second));
            }
        }
        // Not slid straight from up to its reading: 0.3 of 252 degrees would be 75.6.
        const float r = reach("altimeter_face", "altimeter_needle_long") * 0.6f;
        const Canvas early = p.paint(at(s, 0.3f));
        CHECK_FALSE(points(early, dial, 75.6f, r, hundreds));
        CHECK_FALSE(points(early, dial, full[0], r, hundreds));
        CHECK_FALSE(points(p.paint(s), dial, 219.6f, r, hundreds));
        CHECK_FALSE(points(p.paint(at(s, 1.25f)), dial, full[0], r, hundreds));
    }

    SUBCASE("The tachometer: from 0 rpm, at the bottom, up to the engine's rating") {
        const ArtRect dial = *p.layout.find("tach_face");
        const Colour needle = p.layout.colour("tach_needle");
        const float r = reach("tach_face", "tach_needle") * 0.7f;
        PanelState s;
        s.throttle = 1.0f;
        s.revs = {1.0f, 1.0f}; // rated (#419)
        REQUIRE(tach_angle(0.0f) == doctest::Approx(-135.0f));
        REQUIRE(tach_angle(1.0f) == doctest::Approx(135.0f));
        PanelState stopped; // the engine out: the needle at 0
        stopped.engine_running = {false, false};
        stopped.revs = {0.0f, 0.0f};
        CHECK(same_in(p.paint(at(s, 0.0f)), p.paint(stopped), dial));
        const Canvas half = p.paint(at(s, 0.5f));
        CHECK(points(half, dial, 0.0f, r, needle));
        CHECK_FALSE(points(half, dial, 135.0f, r, needle));
        CHECK_FALSE(points(half, dial, -135.0f, r, needle));
        const Canvas whole = p.paint(s);
        CHECK(points(whole, dial, 135.0f, r, needle));
        CHECK_FALSE(points(whole, dial, 0.0f, r, needle));
    }
}

TEST_CASE(
    "Power-on: the compass, clock, targeting gauge, slip ball, weapons and lamps don't swing") {
    const Painted p;
    PanelState s = armed_plane();
    s.heading_deg = 117.0f;
    s.clock_h = 10;
    s.clock_m = 10;
    s.run_s = 205.0f;
    s.targeting = true;
    s.locked = true;
    s.aim_turn_deg = 11.0f;
    s.aim_pitch_deg = -4.0f;
    s.target_ft = 1240.0f;
    s.going_down = true; // the ball thrown to one side, and a lamp lit
    s.turn_deg_s = 23.0f;
    s.edge = true;
    s.message = "WAVE 1";
    s.speed_mph = 187.0f;
    s.throttle = 0.8f;
    s.runway_closed_s = 60.0f;
    const Canvas lit = p.paint(s);
    for (const float swing : {0.0f, 0.5f, 1.25f}) {
        CAPTURE(swing);
        PanelState t = s;
        t.swing = swing;
        const Canvas c = p.paint(t);
        for (const char* part : {"compass_face", "clock_face", "target_face", "weapons_background",
                                 "message_background", "damage_background", "lamp_stall_on",
                                 "lamp_engine_on", "lamp_fuel_on", "lamp_edge_on", "lamp_down_on",
                                 "lamp_blast_on", "runway_lamp_yellow"}) {
            CAPTURE(part);
            CHECK(same_in(c, lit, *p.layout.find(part)));
        }
        // The ball (in its own colour, over the turn needle) stays where it was.
        const ArtRect turn = *p.layout.find("turnbank_face");
        const Colour ball = p.own.at("turnbank_ball");
        int moved = 0;
        for (int y = turn.y; y < turn.y + turn.h; ++y) {
            for (int x = turn.x; x < turn.x + turn.w; ++x) {
                moved += (c.at(x, y) == ball) != (lit.at(x, y) == ball) ? 1 : 0;
            }
        }
        CHECK(moved == 0);
        // The needles do.
        CHECK_FALSE(same_in(c, lit, *p.layout.find("airspeed_face")));
        CHECK_FALSE(same_in(c, lit, *p.layout.find("runway_face")));
    }
}

TEST_CASE("Power-on: the damage diagram dims alone, plane and PILOT light too, needles or not") {
    const Painted p;
    const ArtRect box = *p.layout.find("damage_background");
    const auto inside = [&box](int x, int y) {
        return x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h;
    };
    PanelState s = armed_plane();
    s.speed_mph = 187.0f;
    s.throttle = 0.8f;
    s.edge = true;
    s.message = "WAVE 1";
    s.health[static_cast<std::size_t>(Part::Cockpit)] = 0.4f;
    for (const float swing : {0.0f, 1.0f}) { // the needles at rest, and on their readings
        CAPTURE(swing);
        PanelState t = s;
        t.swing = swing;
        const Canvas lit = p.paint(t);
        t.diagram_glow = 0.3f;
        const Canvas dark = p.paint(t);
        // The box's own art, the plane on it and the PILOT light, each at 0.3 of its brightness.
        CHECK(lit.at(box.x, box.y) == p.own.at("damage_background"));
        CHECK(dark.at(box.x, box.y) == dimmed(p.own.at("damage_background"), 0.3f));
        const int plane = count(lit, damage_tint(1.0f), box);
        CHECK(plane > 100);
        CHECK(count(dark, dimmed(damage_tint(1.0f), 0.3f), box) == plane);
        CHECK(count(dark, damage_tint(1.0f), box) == 0);
        CHECK(p.middle(dark, "damage_pilot_light") == dimmed(damage_tint(0.4f), 0.3f));
        // Everything else as lit: the dials, the lamps, the weapons box, the strip.
        int outside = 0;
        int in_box = 0;
        for (int y = 0; y < kPanelH; ++y) {
            for (int x = 0; x < kPanelW; ++x) {
                if (inside(x, y)) {
                    in_box += dark.at(x, y) == dimmed(lit.at(x, y), 0.3f) ? 0 : 1;
                } else {
                    outside += dark.at(x, y) == lit.at(x, y) ? 0 : 1;
                }
            }
        }
        CHECK(in_box == 0);
        CHECK(outside == 0);
    }
}

TEST_CASE("The runway lamp has the word SOS under it, clear of the dials and the strip") {
    const ArtLayout l = shipped();
    REQUIRE(l.find("runway_lamp_label") != nullptr);
    const ArtRect word = *l.find("runway_lamp_label");
    const ArtRect lamp = *l.find("runway_lamp_green");
    CHECK(word.w == 11);
    CHECK(word.h == 5);
    CHECK(word.y > lamp.y + lamp.h);                          // under it
    CHECK(word.x + word.w / 2 == lamp.x + lamp.w / 2);        // centred on it
    CHECK(word.y + word.h < l.find("message_background")->y); // above the strip
    for (const char* other : {"tach_face", "runway_face", "target_face"}) {
        const ArtRect o = *l.find(other);
        CAPTURE(other);
        CHECK((word.x + word.w <= o.x || o.x + o.w <= word.x || word.y + word.h <= o.y ||
               o.y + o.h <= word.y));
    }
}
