#include "core/dashboard_art.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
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

const ArtDraw* image(const std::vector<ArtDraw>& d, const std::string& part) {
    const auto found = std::find_if(d.begin(), d.end(), [&part](const ArtDraw& a) {
        return a.kind == ArtDraw::Kind::Image && a.part == part;
    });
    return found == d.end() ? nullptr : &*found;
}

int count(const std::vector<ArtDraw>& d, const std::string& part) {
    return static_cast<int>(std::count_if(d.begin(), d.end(), [&part](const ArtDraw& a) {
        return a.kind == ArtDraw::Kind::Image && a.part == part;
    }));
}

bool says(const std::vector<ArtDraw>& d, const std::string& words) {
    return std::any_of(d.begin(), d.end(), [&words](const ArtDraw& a) {
        return a.kind == ArtDraw::Kind::Text && a.text == words;
    });
}

} // namespace

TEST_CASE("The layout file reads, and says what's wrong or missing") {
    ArtLayout l;
    std::string errors;
    CHECK_FALSE(parse_art_layout("canvas 960 160\nfill 1 2 3\n# note\nthing 1 2 3 4\n"
                                 "bad 1 2 x 4\nshort 1 2\n",
                                 l, errors));
    CHECK(l.width == 960.0f);
    CHECK(l.fill == rgb(1, 2, 3));
    REQUIRE(l.find("thing") != nullptr);
    CHECK(l.find("thing")->cx() == doctest::Approx(2.5f));
    CHECK(errors.find("line 5: bad layout line for bad") != std::string::npos);
    CHECK(errors.find("line 6: bad layout line for short") != std::string::npos);
    CHECK(errors.find("layout has no airspeed_face") != std::string::npos);
    CHECK(panel_art(l, PanelState{}).empty()); // not a panel: nothing drawn
}

TEST_CASE("The game's art is a whole panel, and every part it draws has its picture") {
    const ArtLayout l = shipped();
    CHECK(l.width == 1920.0f);
    CHECK(l.height == 320.0f);
    for (const auto& [name, rect] : l.parts) {
        CAPTURE(name);
        CHECK(std::filesystem::exists(art_dir() / (name + ".png")));
        CHECK(rect.x >= 0.0f);
        CHECK(rect.y >= 0.0f);
        CHECK(rect.x + rect.w <= l.width);
        CHECK(rect.y + rect.h <= l.height);
    }
}

TEST_CASE("The targeting dial is dead centre, with airspeed and altimeter either side") {
    const ArtLayout l = shipped();
    CHECK(l.find("target_face")->cx() == doctest::Approx(960.0f));
    CHECK(960.0f - l.find("airspeed_face")->cx() ==
          doctest::Approx(l.find("altimeter_face")->cx() - 960.0f));
}

TEST_CASE("Needles turn about their dial's middle by the readings") {
    const ArtLayout l = shipped();
    PanelState s;
    s.speed_mph = 150.0f;
    s.heading_deg = 90.0f;
    const std::vector<ArtDraw> d = panel_art(l, s);
    const ArtDraw* needle = image(d, "airspeed_needle");
    REQUIRE(needle != nullptr);
    CHECK(needle->angle_deg == doctest::Approx(airspeed_angle(150.0f, UnitSystem::Imperial)));
    CHECK(needle->pivot_x == doctest::Approx(l.find("airspeed_face")->cx()));
    CHECK(needle->pivot_y == doctest::Approx(l.find("airspeed_face")->cy()));
    CHECK(image(d, "compass_card")->angle_deg == doctest::Approx(-90.0f));
    CHECK(image(d, "airspeed_markings_us") != nullptr);
    CHECK(count(d, "tach_needle_2") == 0);
    s.engines = 2;
    s.nation = Nation::Germany;
    s.assisted = true;
    const std::vector<ArtDraw> twin = panel_art(l, s);
    CHECK(count(twin, "tach_needle_2") == 1);
    CHECK(count(twin, "oil_needle_2") == 1);
    CHECK(image(twin, "airspeed_markings_de") != nullptr);
    CHECK(image(twin, "airspeed_markings_us") == nullptr);
    CHECK(image(twin, "pitch_assist_zone") != nullptr);
}

TEST_CASE("An image's corners turn clockwise about its pivot") {
    ArtDraw d;
    d.x = 90.0f;
    d.y = 20.0f;
    d.w = 20.0f;
    d.h = 100.0f;
    d.pivot_x = 100.0f;
    d.pivot_y = 100.0f;
    std::array<ArtPoint, 4> c = art_corners(d);
    CHECK(c[0].x == 90.0f);
    CHECK(c[0].y == 20.0f);
    CHECK(c[2].x == 110.0f);
    CHECK(c[2].y == 120.0f);
    d.angle_deg = 90.0f; // pointing up becomes pointing right
    c = art_corners(d);
    CHECK(c[0].x == doctest::Approx(180.0f));
    CHECK(c[0].y == doctest::Approx(90.0f));
    CHECK(c[1].x == doctest::Approx(180.0f));
    CHECK(c[1].y == doctest::Approx(110.0f));
    CHECK(c[3].x == doctest::Approx(80.0f));
    CHECK(c[3].y == doctest::Approx(90.0f));
    for (const float angle : {-270.0f, 33.0f, 215.0f}) { // a turn never stretches it
        d.angle_deg = angle;
        c = art_corners(d);
        CHECK(std::hypot(c[1].x - c[0].x, c[1].y - c[0].y) == doctest::Approx(20.0f));
        CHECK(std::hypot(c[3].x - c[0].x, c[3].y - c[0].y) == doctest::Approx(100.0f));
    }
}

TEST_CASE("Warning lights go on with their warnings, and their names stay") {
    const ArtLayout l = shipped();
    PanelState s;
    std::vector<ArtDraw> d = panel_art(l, s);
    for (const char* name : {"stall", "engine", "fuel", "edge", "down", "blast"}) {
        CAPTURE(name);
        CHECK(image(d, std::string("lamp_") + name + "_off") != nullptr);
        CHECK(image(d, std::string("lamp_") + name + "_label") != nullptr);
    }
    s.stall = true;
    s.engines = 2;
    s.engine_running = {true, false};
    d = panel_art(l, s);
    CHECK(image(d, "lamp_stall_on") != nullptr);
    CHECK(image(d, "lamp_stall_off") == nullptr);
    CHECK(image(d, "lamp_engine_on") != nullptr);
    CHECK(image(d, "lamp_fuel_off") != nullptr);
}

TEST_CASE("Six bomb lights fit in a row beside the word, lit while the bomb is aboard") {
    const ArtLayout l = shipped();
    PanelState s;
    s.bombs_full = 6;
    s.bombs = 2;
    const std::vector<ArtDraw> d = panel_art(l, s);
    CHECK(count(d, "bombs_lamp_on") == 2);
    CHECK(count(d, "bombs_lamp_off") == 4);
    const ArtRect box = *l.find("bombs_background");
    const ArtRect title = *l.find("bombs_title");
    float last = title.x + title.w;
    for (const ArtDraw& a : d) {
        if (a.part == "bombs_lamp_on" || a.part == "bombs_lamp_off") {
            CHECK(a.x >= last - 1.0f); // left to right, after the word
            CHECK(a.x + a.w <= box.x + box.w);
            CHECK(std::abs(a.y + a.h * 0.5f - title.cy()) < 3.0f); // beside it
            last = a.x + a.w;
        }
    }
    s.bombs_full = 0;
    CHECK(count(panel_art(l, s), "bombs_title") == 0);
}

TEST_CASE("Ammunition counters: four drums each, showing the digits, inside their box") {
    const ArtLayout l = shipped();
    PanelState s;
    s.ammo = {AmmoCounter{".30", 507}, AmmoCounter{".50", 0}, AmmoCounter{}};
    s.ammo_count = 2;
    const std::vector<ArtDraw> d = panel_art(l, s);
    CHECK(count(d, "ammo_drum") == 8);
    CHECK(says(d, ".30"));
    CHECK(says(d, ".50"));
    std::vector<int> digits;
    const ArtRect box = *l.find("ammo_background");
    for (const ArtDraw& a : d) {
        if (a.part == "ammo_digits_0_to_9") {
            digits.push_back(static_cast<int>(std::lround(a.src_x * 10.0f)));
            CHECK(a.src_w == doctest::Approx(0.1f));
        }
        if (a.part == "ammo_drum") {
            CHECK(a.y >= box.y);
            CHECK(a.y + a.h <= box.y + box.h);
        }
    }
    CHECK(digits == std::vector<int>{0, 5, 0, 7, 0, 0, 0, 0});
}

TEST_CASE("The targeting dial: needles off centre, lead and green rim only when they apply") {
    const ArtLayout l = shipped();
    PanelState s;
    CHECK(count(panel_art(l, s), "target_face") == 0); // gauge off: nothing there
    s.targeting = true;
    std::vector<ArtDraw> d = panel_art(l, s);
    CHECK_FALSE(says(d, "480FT")); // no range without a target
    CHECK(image(d, "target_needle_turn")->x < l.find("target_needle_turn")->x); // parked
    CHECK(count(d, "target_hit_rim") == 0);
    s.locked = true;
    s.target_ft = 483.0f;
    d = panel_art(l, s);
    CHECK(image(d, "target_needle_turn")->x == doctest::Approx(l.find("target_needle_turn")->x));
    CHECK(says(d, "480FT"));
    CHECK(count(d, "target_lead") == 0);
    s.aim_turn_deg = 20.0f;
    s.aim_pitch_deg = 5.0f;
    s.lead = true;
    s.on_target = true;
    d = panel_art(l, s);
    CHECK(image(d, "target_needle_turn")->x > l.find("target_needle_turn")->x);   // right
    CHECK(image(d, "target_needle_pitch")->y < l.find("target_needle_pitch")->y); // up
    CHECK(count(d, "target_lead") == 1);
    CHECK(count(d, "target_hit_rim") == 1);
}

TEST_CASE("The damage diagram is coloured by stage and drops what's gone") {
    const ArtLayout l = shipped();
    PanelState s;
    const auto lines = [&](Colour c) {
        const std::vector<ArtDraw> d = panel_art(l, s);
        return std::count_if(d.begin(), d.end(), [c](const ArtDraw& a) {
            return a.kind == ArtDraw::Kind::Line && a.colour == c;
        });
    };
    const auto green = lines(stage_tint(Stage::Ok));
    CHECK(green > 10);
    s.stages[static_cast<std::size_t>(Part::LeftWing)] = Stage::Critical;
    CHECK(lines(stage_tint(Stage::Critical)) > 0);
    CHECK(lines(stage_tint(Stage::Ok)) < green);
    s.stages[static_cast<std::size_t>(Part::LeftWing)] = Stage::Destroyed;
    CHECK(lines(stage_tint(Stage::Critical)) == 0);
    CHECK(lines(stage_tint(Stage::Ok)) < green);
}

TEST_CASE("Medium is the art's own size; large is a fifth bigger, small a fifth smaller") {
    CHECK(art_scale(PanelSize::Medium) == doctest::Approx(1.0f));
    CHECK(art_scale(PanelSize::Large) == doctest::Approx(1.2f));
    CHECK(art_scale(PanelSize::Small) == doctest::Approx(0.8f));
}
