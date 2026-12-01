#include "core/dashboard_art.hpp"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "core/hash.hpp"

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
    s.fuel = 0.61f;
    s.clock_h = 10;
    s.clock_m = 10;
    s.run_s = 205.0f;
    s.ammo[0] = {".30", 812};
    s.ammo[1] = {".50", 77};
    s.ammo_count = 2;
    s.bombs = 1;
    s.bombs_full = 2;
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

    // Fingerprints taken before the jet panel was built (2026-11-30).
    CHECK(print_of(flying) == 120239937982702758ull);
    CHECK(print_of(damaged) == 15757851713259468307ull);
    CHECK(print_of(wreck) == 1816532285728046865ull);
}
