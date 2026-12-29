#include "core/dashboard_art.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "core/cockpit_damage.hpp"
#include "core/hash.hpp"
#include "core/mp_screens.hpp"
#include "core/panel_painter.hpp"
#include "core/radar.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

[[nodiscard]] std::filesystem::path starling_dir() {
    return std::filesystem::path(WOF_ASSETS_DIR) / "dashboard_starling";
}

[[nodiscard]] ArtLayout starling_layout() {
    std::ifstream in(starling_dir() / "layout.txt");
    std::stringstream text;
    text << in.rdbuf();
    ArtLayout l;
    std::string errors;
    REQUIRE(parse_art_layout(text.str(), l, errors, PanelKind::Starling));
    return l;
}

[[nodiscard]] Picture block(int w, int h, Colour c) {
    return {w, h,
            std::vector<Colour>(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), c)};
}

// Stand-in art: every part a solid block of its own colour, so any change in what's drawn shows.
[[nodiscard]] ArtPictures stand_in(const ArtLayout& layout) {
    ArtPictures art;
    std::uint32_t n = 0;
    for (const auto& [name, rect] : layout.parts) {
        ++n;
        art[name] = block(rect.w, rect.h, 0xff000000u | (n * 40503u & 0xffffffu));
    }
    for (const std::string& name : damage_art_names()) {
        ++n;
        art[name] = block(9, 7, 0xff000000u | (n * 40503u & 0xffffffu));
    }
    return art;
}

[[nodiscard]] PanelState starling_state() {
    PanelState s;
    s.panel = PanelKind::Starling;
    s.model = ModelId::XWing;
    s.nation = Nation::US;
    s.speed_mph = 300.0f;
    s.height_u = 250.0f;
    s.heading_deg = 117.0f;
    s.turn_deg_s = 23.0f;
    s.vz_u_s = -6.0f;
    s.pitch_deg = 12.0f;
    s.assisted = true;
    s.throttle = 0.8f;
    s.engines = 2;
    s.engine_share = {0.9f, 0.7f};
    s.engine_running = {true, true};
    s.revs = {0.8f, 0.8f};
    s.fuel = 0.61f;
    s.clock_h = 10;
    s.clock_m = 10;
    s.run_s = 205.0f;
    s.ammo[0] = {"L-7", 800};
    s.ammo_count = 1;
    s.message = "WAVE 3   KILLS 5";
    s.targeting = true;
    s.locked = true;
    s.aim_turn_deg = 11.0f;
    s.aim_pitch_deg = -4.0f;
    s.target_ft = 1240.0f;
    s.lead = true;
    s.health[static_cast<std::size_t>(Part::LeftWing)] = 0.4f;
    s.tick = 4321;
    return s;
}

[[nodiscard]] Canvas starling_painted(const PanelState& s, const ArtPictures& art) {
    const ArtLayout layout = starling_layout();
    Canvas c(kPanelW, kPanelH);
    paint_panel(c, layout, art, s);
    return c;
}

// The panel pixels that differ between two paintings lie within one of the named parts.
void only_changes_in(const Canvas& a, const Canvas& b, std::initializer_list<const char*> parts) {
    const ArtLayout layout = starling_layout();
    int changed = 0;
    int outside = 0;
    for (int y = 0; y < kPanelH; ++y) {
        for (int x = 0; x < kPanelW; ++x) {
            if (a.at(x, y) == b.at(x, y)) {
                continue;
            }
            ++changed;
            bool in = false;
            for (const char* part : parts) {
                const ArtRect r = *layout.find(part);
                in = in || (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h);
            }
            outside += in ? 0 : 1;
        }
    }
    CHECK(changed > 0);
    CHECK(outside == 0);
}

[[nodiscard]] int count_colour(const Canvas& c, Colour colour, ArtRect r) {
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += c.at(x, y) == colour ? 1 : 0;
        }
    }
    return n;
}

} // namespace

TEST_CASE("The XF-77 Starling has its own glass panel: dark gunmetal art and only secret planes "
          "fly glass") {
    const ArtLayout layout = starling_layout();
    for (const auto& [name, rect] : layout.parts) {
        CAPTURE(name);
        CHECK(std::filesystem::exists(starling_dir() / (name + ".png")));
        CHECK(rect.x >= 0);
        CHECK(rect.x + rect.w <= kPanelW);
        CHECK(rect.y + rect.h <= kPanelH);
    }
    // Dark gunmetal, not the pre-war olive or the jet's brass-trimmed black.
    CHECK(layout.fill == rgb(24, 27, 31));
    for (int i = 0; i < kPlaneTypes; ++i) {
        const PlaneType& p = plane_type(i);
        CAPTURE(p.id);
        CHECK(glass_panel(p.panel) == p.secret);
        if (!p.secret) {
            CHECK(p.panel == PanelKind::PreWar);
        }
    }
    CHECK(plane_type(PlaneId::F22A).panel == PanelKind::Jet);
    CHECK(plane_type(PlaneId::XWing).panel == PanelKind::Starling);
}

TEST_CASE("The Starling's instruments change only their own screens") {
    const ArtLayout layout = starling_layout();
    const ArtPictures art = stand_in(layout);
    const PanelState s = starling_state();
    const Canvas before = starling_painted(s, art);
    const auto changed = [&](const auto& edit, std::initializer_list<const char*> parts) {
        PanelState t = s;
        edit(t);
        only_changes_in(before, starling_painted(t, art), parts);
    };
    changed([](PanelState& t) { t.speed_mph += 300.0f; }, {"speed_face"});
    // Mach is on the speed face and reads the height, so both change with it.
    changed([](PanelState& t) { t.height_u += 40.0f; }, {"alt_face", "speed_face"});
    changed([](PanelState& t) { t.vz_u_s += 10.0f; }, {"alt_face"});
    changed([](PanelState& t) { t.fuel = 0.4f; }, {"engine_face"});
    changed([](PanelState& t) { t.throttle = 0.1f; }, {"engine_face"});
    changed([](PanelState& t) { t.ammo[0].rounds = 12; }, {"engine_face"});
    changed([](PanelState& t) { t.bank_deg = 40.0f; }, {"horizon_face"});
    changed([](PanelState& t) { t.pitch_deg = 30.0f; }, {"horizon_face"});
    changed([](PanelState& t) { t.turn_deg_s = 60.0f; }, {"horizon_face"});
    changed([](PanelState& t) { t.heading_deg += 40.0f; }, {"heading_face", "radar_face"});
    changed([](PanelState& t) { t.edge = true; }, {"caution_face"});
    changed([](PanelState& t) { t.clock_m = 59; }, {"clocks_face"});
    changed([](PanelState& t) { t.run_s += 30.0f; }, {"clocks_face"});
    changed([](PanelState& t) { t.aim_turn_deg = -30.0f; }, {"target_face"});
    changed([](PanelState& t) { t.targeting = false; }, {"target_face"});
    changed(
        [](PanelState& t) { t.radar.blips.push_back({0.4f, 0.4f, BlipKind::Fighter, 1, true}); },
        {"radar_face"});
    changed([](PanelState& t) { t.runway_closed_s = 60.0f; },
            {"clocks_face", "runway_lamp_yellow"});
}

TEST_CASE("On the Starling's round radar your escort is blue, teammates green and enemies red") {
    const ArtLayout layout = starling_layout();
    const ArtPictures art = stand_in(layout);
    const ArtRect face = *layout.find("radar_face");
    PanelState s = starling_state();
    s.radar.blips.clear();
    const auto marked = [&](BlipKind kind, Colour colour) {
        const auto count = [&](const PanelState& state) {
            return count_colour(starling_painted(state, art), colour, face);
        };
        PanelState with = s;
        with.radar.blips.push_back({0.4f, 0.4f, kind, 0, false});
        return count(with) - count(s);
    };
    CHECK(marked(BlipKind::Escort, kEscortArrow) == 9); // a 3 x 3 square
    CHECK(marked(BlipKind::Escort, kTeammateArrow) == 0);
    CHECK(marked(BlipKind::Teammate, kTeammateArrow) == 9);
    CHECK(marked(BlipKind::Teammate, kEscortArrow) == 0);
    CHECK(marked(BlipKind::Fighter, kWarn) == 9);
}

TEST_CASE("The Starling's speed and altitude dials always show a number") {
    const ArtLayout layout = starling_layout();
    const ArtPictures art = stand_in(layout);
    const ArtRect speed = *layout.find("speed_face");
    const ArtRect alt = *layout.find("alt_face");
    PanelState s = starling_state();
    for (int step = 0; step < 60; ++step) {
        CAPTURE(step);
        s.speed_mph = 40.0f + static_cast<float>(step) * 13.0f;
        s.height_u = 80.0f + static_cast<float>(step) * 8.0f;
        const Canvas c = starling_painted(s, art);
        // The digital windows (the amber digits) always carry a reading.
        CHECK(count_colour(c, kAccent, {speed.x + 6, speed.y + 35, 23, 7}) > 0);
        CHECK(count_colour(c, kAccent, {alt.x + 4, alt.y + 35, 27, 7}) > 0);
    }
}

TEST_CASE("The Starling's L-7 readout shows four charge cells and the total rounds") {
    const ArtLayout layout = starling_layout();
    const ArtPictures art = stand_in(layout);
    const ArtRect engine = *layout.find("engine_face");
    constexpr Colour kOrange = rgb(255, 100, 44);
    const auto cells = [&](int rounds) {
        PanelState s = starling_state();
        s.ammo[0] = {"L-7", rounds};
        return count_colour(starling_painted(s, art), kOrange, engine);
    };
    // Four 8 x 3 cells, each 200 rounds; the total on the engine screen beside them.
    CHECK(cells(800) == 4 * 8 * 3);
    CHECK(cells(400) == 4 * 4 * 3);
    CHECK(cells(0) == 0);
    PanelState full = starling_state();
    PanelState empty = starling_state();
    empty.ammo[0].rounds = 0;
    CHECK(starling_painted(full, art).pixels() != starling_painted(empty, art).pixels());
}

TEST_CASE("Damage upsets only the Starling screen it's on; shot down, every screen breaks and "
          "moves") {
    const ArtLayout layout = starling_layout();
    const ArtPictures art = stand_in(layout);
    const PanelState s = starling_state();
    const Canvas before = starling_painted(s, art);
    PanelState cracked = s;
    cracked.crack[static_cast<std::size_t>(Gauge::Radar)] = 1;
    only_changes_in(before, starling_painted(cracked, art), {"radar_face"});
    PanelState cut = s;
    cut.fault[static_cast<std::size_t>(Gauge::Airspeed)] = {0.0f, true};
    only_changes_in(before, starling_painted(cut, art), {"speed_face"});

    PanelState wreck = s;
    wreck.wrecked = true;
    wreck.message = "TAIL CUT LOOSE";
    wreck.shake = 100;
    const Canvas a = starling_painted(wreck, art);
    wreck.shake = 140;
    const Canvas b = starling_painted(wreck, art);
    for (const char* screen :
         {"caution_face", "engine_face", "radar_face", "heading_face", "speed_face", "target_face",
          "alt_face", "horizon_face", "clocks_face"}) {
        CAPTURE(screen);
        const ArtRect r = *layout.find(screen);
        int moved = 0;
        for (int y = r.y; y < r.y + r.h; ++y) {
            for (int x = r.x; x < r.x + r.w; ++x) {
                moved += a.at(x, y) != b.at(x, y) ? 1 : 0;
            }
        }
        CHECK(moved > 0);
    }
}

TEST_CASE("Power-on: the Starling's speed, height, engines and fuel run up from nothing") {
    const ArtLayout layout = starling_layout();
    const ArtPictures art = stand_in(layout);
    const PanelState s = starling_state();
    const auto at = [](PanelState t, float swing) {
        t.swing = swing;
        return t;
    };
    const Canvas none = starling_painted(at(s, 0.0f), art);
    const Canvas half = starling_painted(at(s, 0.5f), art);
    const Canvas whole = starling_painted(s, art);
    PanelState still = s;
    still.speed_mph = 0.0f;
    still.height_u = 0.0f;
    still.vz_u_s = 0.0f;
    const Canvas stopped = starling_painted(still, art);
    for (const char* face : {"speed_face", "alt_face"}) {
        CAPTURE(face);
        const ArtRect r = *layout.find(face);
        const auto px = [&](const Canvas& c) {
            std::vector<Colour> out;
            for (int y = r.y; y < r.y + r.h; ++y) {
                for (int x = r.x; x < r.x + r.w; ++x) {
                    out.push_back(c.at(x, y));
                }
            }
            return out;
        };
        CHECK(px(none) == px(stopped));
        CHECK(px(half) != px(stopped));
        CHECK(px(half) != px(whole));
        CHECK(px(whole) != px(stopped));
    }
    const ArtRect eng = *layout.find("engine_face");
    const Colour good = rgb(110, 220, 90);
    const auto thrust = [&](const Canvas& c) {
        return count_colour(c, kInk, {eng.x + 7, eng.y + 12, 3, 21}) +
               count_colour(c, kInk, {eng.x + 28, eng.y + 12, 3, 21});
    };
    const ArtRect fuel{eng.x + 4, eng.y + 49, 36, 2};
    CHECK(thrust(none) == 0);
    CHECK(count_colour(none, good, eng) == 0);
    CHECK(count_colour(none, kAccent, fuel) == 0);
    CHECK(thrust(whole) > thrust(half));
    CHECK(thrust(half) > 0);
    CHECK(count_colour(whole, good, eng) > count_colour(half, good, eng));
    CHECK(count_colour(whole, kAccent, fuel) > count_colour(half, kAccent, fuel));
    CHECK(count_colour(half, kAccent, fuel) > 0);
    // Springing past the reading, a full bar stays full.
    PanelState full = s;
    full.throttle = 1.0f;
    full.fuel = 1.0f;
    full.engine_share = {1.0f, 1.0f};
    const auto face_px = [&](const Canvas& c) {
        std::vector<Colour> out;
        const ArtRect r = eng;
        for (int y = r.y; y < r.y + r.h; ++y) {
            for (int x = r.x; x < r.x + r.w; ++x) {
                out.push_back(c.at(x, y));
            }
        }
        return out;
    };
    CHECK(face_px(starling_painted(at(full, 1.25f), art)) == face_px(starling_painted(full, art)));
}

TEST_CASE("Shot down, the Starling's runway lamp goes out: green, yellow and red alike") {
    const ArtLayout layout = starling_layout();
    ArtPictures art = stand_in(layout);
    art.erase("lamp_broken"); // so the cracked glass doesn't hide the lamp
    const ArtRect lamp = *layout.find("runway_lamp_green");
    const auto lamp_pixels = [&](const PanelState& t) {
        const Canvas c = starling_painted(t, art);
        std::vector<Colour> px;
        for (int y = lamp.y; y < lamp.y + lamp.h; ++y) {
            for (int x = lamp.x; x < lamp.x + lamp.w; ++x) {
                px.push_back(c.at(x, y));
            }
        }
        return px;
    };
    const auto states = [&](PanelState t) {
        t.runway_closed_s = 0.0f;
        auto open = lamp_pixels(t);
        t.runway_closed_s = 60.0f;
        auto closed = lamp_pixels(t);
        t.sos_used = true;
        auto used = lamp_pixels(t);
        return std::array{open, closed, used};
    };
    PanelState s = starling_state();
    const auto lit = states(s);
    CHECK(lit[0] != lit[1]);
    CHECK(lit[1] != lit[2]);
    s.wrecked = true;
    s.shake = 100;
    const auto out = states(s);
    CHECK(out[0] == out[1]);
    CHECK(out[1] == out[2]);
}
