#include "core/dashboard_art.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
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

[[nodiscard]] ArtLayout war_layout() {
    std::ifstream in(std::filesystem::path(WOF_ASSETS_DIR) / "dashboard" / "layout.txt");
    std::stringstream text;
    text << in.rdbuf();
    ArtLayout l;
    std::string errors;
    REQUIRE(parse_art_layout(text.str(), l, errors));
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

[[nodiscard]] std::uint64_t print_of(const PanelState& s) {
    const ArtLayout layout = war_layout();
    Canvas c(kPanelW, kPanelH);
    paint_panel(c, layout, stand_in(layout), s);
    Fnv1a h;
    for (const Colour p : c.pixels()) {
        h.add_u32(p);
    }
    return h.value();
}

[[nodiscard]] PanelState busy() {
    PanelState s;
    s.speed_mph = 187.0f;
    s.height_u = 231.0f;
    s.heading_deg = 117.0f;
    s.turn_deg_s = 23.0f;
    s.vz_u_s = -6.0f;
    s.pitch_deg = 12.0f;
    s.assisted = true;
    s.throttle = 0.8f;
    // The tach where 0.8 throttle put it before its revs came (#419), so the print still holds.
    s.revs = {engine_rpm(0.8f, true) / 3000.0f, engine_rpm(0.8f, true) / 3000.0f};
    s.fuel = 0.61f;
    s.clock_h = 10;
    s.clock_m = 10;
    s.run_s = 205.0f;
    s.ammo[0] = {".30", 812};
    s.ammo[1] = {".50", 77};
    s.ammo_count = 2;
    s.bombs = 1;
    s.bombs_full = 2;
    s.bomb_lb = 100.0f;
    s.stall = true;
    s.edge = true;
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

} // namespace

TEST_CASE("The pre-war panel is drawn exactly as before the jet panel came") {
    PanelState flying = busy();

    PanelState damaged = busy();
    damaged.crack[static_cast<std::size_t>(Gauge::Airspeed)] = 2;
    damaged.crack[static_cast<std::size_t>(Gauge::Ammo)] = 1;
    damaged.fault[static_cast<std::size_t>(Gauge::Airspeed)] = {7.0f, false};
    damaged.fault[static_cast<std::size_t>(Gauge::Compass)] = {0.0f, true};
    damaged.panel_marks.push_back({110, 36, false, 1});
    damaged.panel_marks.push_back({178, 59, true, 2});
    damaged.diagram_cracks = 2;

    PanelState wreck = busy();
    wreck.wrecked = true;
    wreck.shake = 1234;
    wreck.message = "TAIL CUT LOOSE";

    // Fingerprints taken before the jet panel was built (2026-11-30), and again on 2026-12-01 when
    // the status lamps became 15x6 bars (the only changes since), and again on 2026-12-02 when the
    // runway lamp became a bar like them, once more when it moved up three pixels and gained the
    // word SOS under it, and on 2026-12-05 when the ammunition counters went from four drums to
    // five (the only changes to the picture since: with four drums the old prints still match),
    // and again that day when the altimeter became a three-pointer (#259: new angles, and a third
    // needle, whose new layout line also gives every later part a new stand-in colour), and on
    // 2026-12-08 when the ammunition counter and the bomb box became one weapons box (#228, its
    // gun rows on five drums), and with the redone P-26A (#285) drawing the damage diagram, and on
    // 2026-12-09 when the damage diagram lost its modelling seams and was fitted to its box (#301);
    // and on 2026-12-10 when the panel grew two rows for the message strip, with the damage box
    // level with it and the gauges moved left (#322).
    CHECK(print_of(flying) == 13438613356582162092ull);
    CHECK(print_of(damaged) == 14316857669401032570ull);
    CHECK(print_of(wreck) == 11975641781867738074ull);
}

namespace {

[[nodiscard]] std::filesystem::path jet_dir() {
    return std::filesystem::path(WOF_ASSETS_DIR) / "dashboard_jet";
}

[[nodiscard]] ArtLayout jet_layout() {
    std::ifstream in(jet_dir() / "layout.txt");
    std::stringstream text;
    text << in.rdbuf();
    ArtLayout l;
    std::string errors;
    REQUIRE(parse_art_layout(text.str(), l, errors, PanelKind::Jet));
    return l;
}

[[nodiscard]] Canvas jet_painted(const PanelState& s, const ArtPictures& art) {
    const ArtLayout layout = jet_layout();
    Canvas c(kPanelW, kPanelH);
    paint_panel(c, layout, art, s);
    return c;
}

[[nodiscard]] PanelState jet_state() {
    PanelState s = busy();
    s.panel = PanelKind::Jet;
    s.model = ModelId::F22;
    s.engines = 2;
    s.ammo[0] = {"20mm", 480};
    s.ammo_count = 1;
    s.stall = false;
    s.edge = false;
    return s;
}

// The panel pixels that differ between two paintings lie within one of the named parts.
void only_changes_in(const Canvas& a, const Canvas& b, std::initializer_list<const char*> parts) {
    const ArtLayout layout = jet_layout();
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

[[nodiscard]] std::vector<std::string> words(const std::vector<Caution>& list) {
    std::vector<std::string> out;
    for (const Caution& c : list) {
        out.push_back(c.text);
    }
    return out;
}

} // namespace

TEST_CASE("Only the secret planes fly glass panels: the F-22A's jet and the XF-77 Starling's") {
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

TEST_CASE("Knots and Mach: sound is slower up high") {
    CHECK(knots_of(1000.0f) == doctest::Approx(868.976f));
    CHECK(mach_of(761.0f, 0.0f) == doctest::Approx(1.0f));
    CHECK(mach_of(660.0f, 36089.0f) == doctest::Approx(1.0f));
    CHECK(mach_of(660.0f, 60000.0f) == doctest::Approx(1.0f));
    CHECK(mach_of(1500.0f, 50000.0f) == doctest::Approx(2.27f).epsilon(0.01));
}

TEST_CASE("The warnings screen lists what's wrong, worst first, and nothing when all is well") {
    PanelState s;
    s.engines = 2;
    CHECK(cautions_of(s).empty());
    s.edge = true;
    s.low_fuel = true;
    s.leak_blink_hz = 2.0f;
    s.stall = true;
    s.own_blast = true;
    s.going_down = true;
    s.engine_burning = {true, false};
    s.engine_running = {true, false};
    CHECK(words(cautions_of(s)) == std::vector<std::string>{"GOING DOWN", "ENG L FIRE", "ENG R OUT",
                                                            "STALL", "OWN BLAST", "FUEL LEAK",
                                                            "FUEL LOW", "EDGE"});
    CHECK(cautions_of(s).back().tone == Tone::Notice);
    CHECK(cautions_of(s).front().tone == Tone::Warning);
}

TEST_CASE("The radar shows what's within its range: enemies, escort, drones and the edges") {
    const Rules rules;
    const float mile = u_per_mile(rules.scale);
    CHECK(mile == doctest::Approx(2308.0f).epsilon(0.01));
    World w;
    const float x = 14400.0f;
    w.bodies.push_back(new_plane(rules, PlaneId::F22A, x, x, 0.0f));
    w.bodies[0].z = 300.0f;
    const auto add = [&](PlaneId id, float east, float north, float z, bool friendly) {
        Body b = new_plane(rules, id, x + east * mile, x + north * mile, 180.0f);
        b.z = z;
        w.bodies.push_back(b);
        Pilot p;
        p.body = static_cast<int>(w.bodies.size()) - 1;
        p.friendly = friendly;
        w.pilots.push_back(p);
    };
    add(PlaneId::He51B, 1.0f, 2.0f, 400.0f, false);  // 1: higher
    add(PlaneId::Do23G, -2.0f, 0.5f, 100.0f, false); // 2: a bomber, lower
    add(PlaneId::P36A, 0.0f, -1.0f, 305.0f, true);   // 3: your escort, level
    add(PlaneId::Ar65E, 7.0f, 0.0f, 300.0f, false);  // 4: out of range at 5 miles
    add(PlaneId::Bf109B, 1.0f, 1.0f, 300.0f, false); // 5: going down
    w.bodies[5].damage.going_down = true;

    const RadarPicture r = radar_picture(w, 0, 1, 5.0f, rules.scale);
    REQUIRE(r.blips.size() == 3);
    CHECK(r.blips[0].x == doctest::Approx(0.2f));
    CHECK(r.blips[0].y == doctest::Approx(0.4f));
    CHECK(r.blips[0].height == 1);
    CHECK(r.blips[0].locked);
    CHECK(r.blips[0].kind == BlipKind::Fighter);
    CHECK(r.blips[1].kind == BlipKind::Bomber);
    CHECK(r.blips[1].height == -1);
    CHECK_FALSE(r.blips[1].locked);
    CHECK(r.blips[2].kind == BlipKind::Escort);
    CHECK(r.blips[2].height == 0);
    CHECK(r.west == doctest::Approx(-x / (5.0f * mile)));
    CHECK(r.south == doctest::Approx(-x / (5.0f * mile)));
    CHECK(radar_picture(w, 0, -1, 12.0f, rules.scale).blips.size() == 4); // the far one too

    w.pilots[2].leaving = true; // your escort heading home drops off
    CHECK(radar_picture(w, 0, -1, 5.0f, rules.scale).blips.size() == 2);
    Target drone;
    drone.kind = TargetKind::Drone;
    drone.x = x + 100.0f;
    drone.y = x;
    drone.z = 300.0f;
    w.targets.push_back(drone);
    Target bullseye;
    bullseye.x = x;
    bullseye.y = x;
    w.targets.push_back(bullseye);
    CHECK(radar_picture(w, 0, -1, 5.0f, rules.scale).blips.size() == 3); // not the bullseye
}

TEST_CASE("The jet's art is all shipped, and each reading changes only its own screen") {
    const ArtLayout layout = jet_layout();
    for (const auto& [name, rect] : layout.parts) {
        CAPTURE(name);
        CHECK(std::filesystem::exists(jet_dir() / (name + ".png")));
        CHECK(rect.x >= 0);
        CHECK(rect.x + rect.w <= kPanelW);
        CHECK(rect.y + rect.h <= kPanelH);
    }
    const ArtPictures art = stand_in(layout);
    const PanelState s = jet_state();
    const Canvas before = jet_painted(s, art);
    const auto changed = [&](const auto& edit, std::initializer_list<const char*> parts) {
        PanelState t = s;
        edit(t);
        only_changes_in(before, jet_painted(t, art), parts);
    };
    changed([](PanelState& t) { t.speed_mph += 300.0f; }, {"speed_face"});
    changed([](PanelState& t) { t.height_u += 40.0f; }, {"alt_face"});
    changed([](PanelState& t) { t.fuel = 0.2f; }, {"engine_face"});
    changed([](PanelState& t) { t.throttle = 0.1f; }, {"engine_face"});
    changed([](PanelState& t) { t.ammo[0].rounds = 12; }, {"engine_face"});
    changed([](PanelState& t) { t.bank_deg = 40.0f; }, {"horizon_face"});
    changed([](PanelState& t) { t.edge = true; }, {"caution_face"});
    changed([](PanelState& t) { t.clock_m = 59; }, {"clocks_face"});
    changed([](PanelState& t) { t.aim_turn_deg = -30.0f; }, {"target_face"});
    changed([](PanelState& t) { t.targeting = false; }, {"target_face"});
    changed(
        [](PanelState& t) { t.radar.blips.push_back({0.4f, 0.4f, BlipKind::Fighter, 1, true}); },
        {"radar_face"});
    changed([](PanelState& t) { t.runway_closed_s = 60.0f; },
            {"clocks_face", "runway_lamp_yellow"});
}

TEST_CASE("On the radar your escort is blue, teammates green and enemies red (#461)") {
    const ArtLayout layout = jet_layout();
    const ArtPictures art = stand_in(layout);
    const ArtRect face = *layout.find("radar_face");
    PanelState s = jet_state();
    s.radar.blips.clear();
    const auto marked = [&](BlipKind kind, Colour colour) {
        const auto count = [&](const PanelState& state) {
            const Canvas c = jet_painted(state, art);
            int n = 0;
            for (int y = face.y; y < face.y + face.h; ++y) {
                for (int x = face.x; x < face.x + face.w; ++x) {
                    n += c.at(x, y) == colour ? 1 : 0;
                }
            }
            return n;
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

TEST_CASE("Damage upsets only the screen it's on; shot down, every screen breaks and moves") {
    const ArtLayout layout = jet_layout();
    const ArtPictures art = stand_in(layout);
    const PanelState s = jet_state();
    const Canvas before = jet_painted(s, art);
    PanelState cracked = s;
    cracked.crack[static_cast<std::size_t>(Gauge::Radar)] = 1;
    only_changes_in(before, jet_painted(cracked, art), {"radar_face"});
    PanelState cut = s;
    cut.fault[static_cast<std::size_t>(Gauge::Airspeed)] = {0.0f, true};
    only_changes_in(before, jet_painted(cut, art), {"speed_face"});

    PanelState wreck = s;
    wreck.wrecked = true;
    wreck.message = "TAIL CUT LOOSE";
    wreck.shake = 100;
    const Canvas a = jet_painted(wreck, art);
    wreck.shake = 140;
    const Canvas b = jet_painted(wreck, art);
    for (const char* screen : {"caution_face", "engine_face", "radar_face", "speed_face",
                               "target_face", "alt_face", "horizon_face", "clocks_face"}) {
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

TEST_CASE("The glass panels' cracks land only on their screens; the pre-war panel's never on "
          "the radar") {
    const Rules rules;
    Body b = new_plane(rules, PlaneId::F22A, 0.0f, 0.0f, 0.0f);
    const DamageParams& d = plane_of(rules, b).damage;
    b.damage.fuselage = 0.0f;
    b.damage.left_wing = 0.0f;
    b.damage.engine = 0.0f;
    CockpitParams params;
    params.gauge_share = 1.0f;
    std::set<Gauge> jet;
    std::set<Gauge> starling;
    std::set<Gauge> war;
    for (std::uint64_t seed = 1; seed <= 60; ++seed) {
        CockpitDamage in_jet(seed);
        in_jet.update(b, d, params, PanelKind::Jet);
        for (const CockpitMark& m : in_jet.marks()) {
            jet.insert(m.gauge);
        }
        CockpitDamage in_starling(seed);
        in_starling.update(b, d, params, PanelKind::Starling);
        for (const CockpitMark& m : in_starling.marks()) {
            starling.insert(m.gauge);
        }
        CockpitDamage in_war(seed);
        in_war.update(b, d, params);
        for (const CockpitMark& m : in_war.marks()) {
            war.insert(m.gauge);
        }
    }
    CHECK(jet == std::set<Gauge>{Gauge::Airspeed, Gauge::Altimeter, Gauge::Compass, Gauge::Pitch,
                                 Gauge::Target, Gauge::Tach, Gauge::Clock, Gauge::Radar});
    CHECK(starling == jet);
    CHECK(war.count(Gauge::Radar) == 0);
    CHECK(war.size() == 14);
}

TEST_CASE("The speed and altitude tapes always show a number beside the readout") {
    const ArtLayout layout = jet_layout();
    const ArtPictures art = stand_in(layout);
    // The pixels of lettering in a tape's number column, clear of the boxed value in the middle.
    const auto lettering = [&layout](const Canvas& c, const char* face, int from_x, int to_x) {
        const ArtRect r = *layout.find(face);
        const int mid = r.y + 24;
        int count = 0;
        for (int y = r.y + 9; y <= r.y + r.h - 12; ++y) {
            for (int x = r.x + from_x; x < r.x + to_x; ++x) {
                count += std::abs(y - mid) > 6 && c.at(x, y) == kInk ? 1 : 0;
            }
        }
        return count;
    };
    PanelState s = jet_state();
    for (int step = 0; step < 200; ++step) {
        CAPTURE(step);
        s.speed_mph = 400.0f + static_cast<float>(step) * 1.7f;
        s.height_u = 200.0f + static_cast<float>(step) * 0.9f;
        const Canvas c = jet_painted(s, art);
        CHECK(lettering(c, "speed_face", 4, 22) > 0);
        CHECK(lettering(c, "alt_face", 14, 33) > 0);
    }
}

TEST_CASE("Power-on: only the damage diagram's box dims, on the pre-war and jet panels; the rest "
          "stays lit") {
    const ArtLayout war = war_layout();
    const ArtLayout jet = jet_layout();
    const ArtPictures war_art = stand_in(war);
    const ArtPictures jet_art = stand_in(jet);
    const auto painted = [&](PanelState s, float glow) {
        s.diagram_glow = glow;
        const bool is_jet = s.panel == PanelKind::Jet;
        Canvas c(kPanelW, kPanelH);
        paint_panel(c, is_jet ? jet : war, is_jet ? jet_art : war_art, s);
        return c;
    };
    // The box as it's drawn: the pre-war one grown to 79 x 79 beside the taller strip, the jet's
    // 3 px taller (arrange_layout).
    const ArtRect war_box = *war.find("damage_background");
    const ArtRect jet_box = *jet.find("damage_background");
    CHECK(war_box.x == 399);
    CHECK(war_box.y == 2);
    CHECK(war_box.w == 79);
    CHECK(war_box.h == 79);
    CHECK(jet_box.x == 402);
    CHECK(jet_box.y == 2);
    CHECK(jet_box.w == 76);
    CHECK(jet_box.h == 79);

    // Each panel flying, and with its diagram's glass cracked twice and the pilot hurt: the
    // cracks and the PILOT light dim with the rest of the box.
    const auto cracked = [](PanelState s) {
        s.diagram_cracks = 2;
        s.health[static_cast<std::size_t>(Part::Cockpit)] = 0.4f;
        return s;
    };
    for (const PanelState& s : {busy(), cracked(busy()), jet_state(), cracked(jet_state())}) {
        const bool is_jet = s.panel == PanelKind::Jet;
        CAPTURE(is_jet);
        CAPTURE(s.diagram_cracks);
        const ArtRect box = is_jet ? jet_box : war_box;
        const auto inside = [&box](int x, int y) {
            return x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h;
        };
        const Canvas lit = painted(s, 1.0f);
        CHECK(lit.pixels() == painted(s, 1.5f).pixels()); // no brighter than lit
        const Canvas dark = painted(s, 0.3f);
        const Canvas off = painted(s, 0.0f);
        int dimmed_wrong = 0;
        int black_wrong = 0;
        int outside_changed = 0;
        int changed = 0;
        for (int y = 0; y < kPanelH; ++y) {
            for (int x = 0; x < kPanelW; ++x) {
                const Colour was = lit.at(x, y);
                if (inside(x, y)) {
                    dimmed_wrong += dark.at(x, y) == dimmed(was, 0.3f) ? 0 : 1;
                    // Black, its alpha kept.
                    black_wrong += off.at(x, y) == (was & 0xff000000u) ? 0 : 1;
                    changed += dark.at(x, y) != was ? 1 : 0;
                } else {
                    outside_changed += dark.at(x, y) != was || off.at(x, y) != was ? 1 : 0;
                }
            }
        }
        CHECK(dimmed_wrong == 0);
        CHECK(black_wrong == 0);
        CHECK(outside_changed == 0);
        CHECK(changed > box.w * box.h / 2); // the box really is darker
    }
}

TEST_CASE("Power-on: the jet's speed, height, engines and fuel run up from nothing") {
    const ArtLayout layout = jet_layout();
    const ArtPictures art = stand_in(layout);
    const auto in = [&layout](const Canvas& c, const char* part) {
        const ArtRect r = *layout.find(part);
        std::vector<Colour> px;
        for (int y = r.y; y < r.y + r.h; ++y) {
            for (int x = r.x; x < r.x + r.w; ++x) {
                px.push_back(c.at(x, y));
            }
        }
        return px;
    };
    const auto at = [](PanelState s, float swing) {
        s.swing = swing;
        return s;
    };
    const PanelState s = jet_state(); // 187 mph, 231 u, 80% throttle, 61% fuel, two engines
    const Canvas none = jet_painted(at(s, 0.0f), art);
    const Canvas half = jet_painted(at(s, 0.5f), art);
    const Canvas whole = jet_painted(s, art);

    // Speed (knots, the box and Mach) and height (the climb too) read 0 at the start.
    PanelState still = s;
    still.speed_mph = 0.0f;
    still.height_u = 0.0f;
    still.vz_u_s = 0.0f;
    const Canvas stopped = jet_painted(still, art);
    for (const char* face : {"speed_face", "alt_face"}) {
        CAPTURE(face);
        CHECK(in(none, face) == in(stopped, face));
        CHECK(in(half, face) != in(stopped, face)); // counting up,
        CHECK(in(half, face) != in(whole, face));   // not there yet
        CHECK(in(whole, face) != in(stopped, face));
    }

    // The engines' bars and the fuel bar are empty, then rise.
    const ArtRect eng = *layout.find("engine_face");
    const Colour good = rgb(110, 220, 90); // a whole engine's health bar
    const auto count = [](const Canvas& c, Colour colour, ArtRect r) {
        int n = 0;
        for (int y = r.y; y < r.y + r.h; ++y) {
            for (int x = r.x; x < r.x + r.w; ++x) {
                n += c.at(x, y) == colour ? 1 : 0;
            }
        }
        return n;
    };
    const auto thrust = [&](const Canvas& c) {
        return count(c, kInk, {eng.x + 9, eng.y + 10, 3, 20}) +
               count(c, kInk, {eng.x + 29, eng.y + 10, 3, 20});
    };
    const ArtRect fuel_bar{eng.x, eng.y + 47, eng.w, 3};
    CHECK(thrust(none) == 0);
    CHECK(count(none, good, eng) == 0);
    CHECK(count(none, kAccent, fuel_bar) == 0);
    CHECK(thrust(whole) == 2 * 3 * 15); // 80% of 19 rows
    CHECK(count(whole, good, eng) == 2 * 2 * 19);
    CHECK(count(whole, kAccent, fuel_bar) == 3 * static_cast<int>(std::lround(0.61f * 36.0f)));
    CHECK(thrust(half) == 2 * 3 * 8);
    CHECK(count(half, good, eng) == 2 * 2 * 10);
    CHECK(count(half, kAccent, fuel_bar) == 3 * static_cast<int>(std::lround(0.305f * 36.0f)));
    // Their figures count up with them: 0 at the start, as with the throttle shut and no fuel.
    PanelState empty = s;
    empty.throttle = 0.0f;
    empty.fuel = 0.0f;
    const ArtRect figures{eng.x, eng.y + 33, eng.w, 12};
    CHECK(count(none, kInk, figures) == count(jet_painted(empty, art), kInk, figures));
    CHECK(count(none, kInk, figures) < count(whole, kInk, figures));

    // Springing past the reading, a full bar stays full and reads 100.
    PanelState full = s;
    full.throttle = 1.0f;
    full.fuel = 1.0f;
    CHECK(in(jet_painted(at(full, 1.25f), art), "engine_face") ==
          in(jet_painted(full, art), "engine_face"));
}

TEST_CASE("Shot down, the jet's runway lamp goes out: green, yellow and red alike") {
    const ArtLayout layout = jet_layout();
    ArtPictures art = stand_in(layout);
    art.erase("lamp_broken"); // so the cracked glass doesn't hide the lamp
    const ArtRect lamp = *layout.find("runway_lamp_green");
    const auto lamp_pixels = [&](const PanelState& t) {
        const Canvas c = jet_painted(t, art);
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
    PanelState s = jet_state();
    const auto lit = states(s);
    CHECK(lit[0] != lit[1]); // lit, the colour says which
    CHECK(lit[1] != lit[2]);
    s.wrecked = true;
    s.shake = 100;
    const auto out = states(s);
    CHECK(out[0] == out[1]); // shot down, all three are the same dull lamp
    CHECK(out[1] == out[2]);
}
