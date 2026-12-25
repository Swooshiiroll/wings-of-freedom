#include "core/dashboard.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

#include "core/camera.hpp"
#include "core/engine_revs.hpp"
#include "core/pixel_font.hpp"
#include "core/view_xf.hpp"
#include "core/wireframe.hpp"

#include <doctest/doctest.h>

using namespace wof;

TEST_CASE("Units: gauges read the nation's, and the setting rules arrows and banners") {
    CHECK(nation_units(Nation::US) == UnitSystem::Imperial);
    CHECK(nation_units(Nation::Germany) == UnitSystem::Metric);
    CHECK(units_of(Units::Nation, Nation::Germany) == UnitSystem::Metric);
    CHECK(units_of(Units::Imperial, Nation::Germany) == UnitSystem::Imperial);
    CHECK(units_of(Units::Metric, Nation::US) == UnitSystem::Metric);
    CHECK(height_text(140.0f, UnitSystem::Imperial) == "7,000 FT");
    CHECK(height_text(140.0f, UnitSystem::Metric) == "2,100 M");
    CHECK(height_diff_text(40.0f, UnitSystem::Imperial) == "+2,000");
    CHECK(height_diff_text(-12.0f, UnitSystem::Imperial) == "-600");
    CHECK(height_diff_text(0.5f, UnitSystem::Imperial) == "LEVEL");
    CHECK(grouped(1005.0f, 1) == "1,005");
}

TEST_CASE("Sliding in, the panel is pushed down whole rows: all of it at 1, none at 0") {
    CHECK(panel_slide_rows(0.0f, kPanelH) == 0); // in place, as always
    CHECK(panel_slide_rows(1.0f, kPanelH) == kPanelH);
    CHECK(panel_slide_rows(0.5f, kPanelH) == kPanelH / 2);
    CHECK(panel_slide_rows(0.5f, 80) == 40);
    CHECK(panel_slide_rows(0.25f, 82) == 21); // 20.5 to the nearest row
    CHECK(panel_slide_rows(0.004f, 82) == 0);
    CHECK(panel_slide_rows(0.995f, 82) == 82);
    // Held to the panel: never above its place, never further than all of it.
    CHECK(panel_slide_rows(-0.5f, kPanelH) == 0);
    CHECK(panel_slide_rows(1.7f, kPanelH) == kPanelH);
    CHECK(panel_slide_rows(std::nanf(""), kPanelH) == 0);
    CHECK(panel_slide_rows(0.5f, 0) == 0);
    // Every share in between is a whole row, falling as the panel comes up.
    int last = kPanelH;
    for (int i = 100; i >= 0; --i) {
        const int rows = panel_slide_rows(static_cast<float>(i) / 100.0f, kPanelH);
        CHECK(rows <= last);
        CHECK(rows >= 0);
        last = rows;
    }
}

TEST_CASE("An ammunition counter has five drums, up to 99,999 rounds, and holds there") {
    CHECK(kAmmoDrums == 5);
    CHECK(kAmmoCounterMax == 99999);
    CHECK(ammo_digits(0) == "00000");
    CHECK(ammo_digits(60) == "00060");
    CHECK(ammo_digits(9999) == "09999");  // the old four drums' most
    CHECK(ammo_digits(12000) == "12000"); // the Beaufighter's .303s with both ammo boxes
    CHECK(ammo_digits(99999) == "99999");
    // Past what it can show it stops at 99,999; it never reads below nought.
    CHECK(ammo_digits(100000) == "99999");
    CHECK(ammo_digits(123456) == "99999");
    CHECK(ammo_digits(-5) == "00000");
    // Each drum on its own reads the same digit, the left one the ten thousands.
    for (const int rounds : {0, 507, 9999, 12000, 54321, 99999, 250000, -1}) {
        CAPTURE(rounds);
        const std::string digits = ammo_digits(rounds);
        REQUIRE(digits.size() == static_cast<std::size_t>(kAmmoDrums));
        for (int drum = 0; drum < kAmmoDrums; ++drum) {
            CHECK(ammo_digit(rounds, drum) == digits[static_cast<std::size_t>(drum)] - '0');
        }
    }
    CHECK(ammo_digit(12000, 0) == 1);
    CHECK(ammo_digit(12000, 1) == 2);
    CHECK(ammo_digit(54321, 4) == 1);
}

TEST_CASE("The altimeter is a three-pointer: hundreds, thousands and tens of thousands") {
    const UnitSystem us = UnitSystem::Imperial;
    const UnitSystem de = UnitSystem::Metric;
    const auto feet = [](float ft) { return ft / kFeetPerU; };
    const auto metres = [](float m) { return m / kMetresPerFoot / kFeetPerU; };
    // How far a needle is from a share of a turn (0..1), the short way round, in turns: a metric
    // height can come back a hair under a whole turn.
    const auto off = [](float angle, float share) {
        const float d = angle / 360.0f - share;
        return std::abs(d - std::round(d));
    };
    const auto reads = [&off](AltimeterAngles a, float hundreds, float thousands, float tens) {
        CHECK(off(a.hundreds, hundreds) < 1e-4f);
        CHECK(off(a.thousands, thousands) < 1e-4f);
        CHECK(off(a.ten_thousands, tens) < 1e-4f);
        // Each stays within one turn.
        for (const float angle : {a.hundreds, a.thousands, a.ten_thousands}) {
            CHECK(angle >= 0.0f);
            CHECK(angle < 360.0f);
        }
    };
    reads(altimeter_angles(0.0f, us), 0.0f, 0.0f, 0.0f);
    reads(altimeter_angles(-20.0f, us), 0.0f, 0.0f, 0.0f); // never below the ground's 0
    reads(altimeter_angles(feet(12345.0f), us), 0.345f, 0.2345f, 0.12345f);
    // 43,000 ft: the long needle at 0, the short at 3, the third at 4.3. The short needle no
    // longer stops or starts round again above 30,000 ft.
    reads(altimeter_angles(feet(43000.0f), us), 0.0f, 0.3f, 0.43f);
    reads(altimeter_angles(feet(65000.0f), us), 0.0f, 0.5f, 0.65f); // the ceiling (#259)
    // 15,250 ft: a quarter round the hundreds, the thousands at 5.25, the third at 1.525.
    reads(altimeter_angles(feet(15250.0f), us), 0.25f, 0.525f, 0.1525f);
    // Metres in metric, on the same three needles.
    reads(altimeter_angles(metres(4321.0f), de), 0.321f, 0.4321f, 0.04321f);
    reads(altimeter_angles(metres(5000.0f), de), 0.0f, 0.5f, 0.05f);
    reads(altimeter_angles(metres(12345.0f), de), 0.345f, 0.2345f, 0.12345f);
    // The ceiling, 65,000 ft, is 19,812 m.
    reads(altimeter_angles(feet(65000.0f), de), 0.812f, 0.9812f, 0.19812f);
    // Each needle goes once round per ten of the one before.
    CHECK(altimeter_angles(feet(1000.0f), us).hundreds == doctest::Approx(0.0f));
    CHECK(altimeter_angles(feet(1000.0f), us).thousands == doctest::Approx(36.0f));
    CHECK(altimeter_angles(feet(10000.0f), us).thousands == doctest::Approx(0.0f));
    CHECK(altimeter_angles(feet(10000.0f), us).ten_thousands == doctest::Approx(36.0f));
}

TEST_CASE("Needles: the readings sit where the dial faces mark them, and stop at the ends") {
    const UnitSystem us = UnitSystem::Imperial;
    const UnitSystem de = UnitSystem::Metric;
    CHECK(airspeed_angle(0.0f, us) == doctest::Approx(-150.0f));
    CHECK(airspeed_angle(300.0f, us) == doctest::Approx(0.0f));
    // Room for the fastest dive (a P-36A with the engine upgrade, about 530 mph, 855 km/h).
    CHECK(airspeed_angle(540.0f, us) < 150.0f);
    CHECK(airspeed_angle(540.0f, de) < 150.0f);
    CHECK(airspeed_angle(900.0f, us) == doctest::Approx(150.0f));
    CHECK(std::abs(airspeed_angle(500.0f / kKmhPerMph, de)) < 0.01f); // 500 of 1,000 km/h
    CHECK(turn_angle(120.0f) == doctest::Approx(45.0f));
    CHECK(turn_angle(-400.0f) == doctest::Approx(-45.0f));
    CHECK(climb_angle(0.0f, us) == doctest::Approx(-90.0f)); // 9 o'clock
    CHECK(climb_angle(5.0f, us) > -50.0f);                   // 15,000 ft/min reads clearly
    CHECK(climb_angle(-5.0f, us) < -130.0f);
    CHECK(climb_angle(1000.0f, us) == doctest::Approx(80.0f)); // stops at the end
    CHECK(climb_angle(-1000.0f, de) == doctest::Approx(-260.0f));
    CHECK(pitch_gauge_angle(0.0f) == doctest::Approx(90.0f));
    CHECK(pitch_gauge_angle(40.0f) == doctest::Approx(40.0f));
    // The engine recipes' rpm (the fallback sounds) still follows the throttle.
    CHECK(engine_rpm(1.0f, true) == doctest::Approx(3000.0f));
    CHECK(engine_rpm(0.0f, true) == doctest::Approx(500.0f)); // idle
    CHECK(engine_rpm(1.0f, false) == doctest::Approx(0.0f));
    // The tachometer reads revs as a share of the engine's rating (#419): stopped at the bottom,
    // the default idle at the first notch up, rated at the last tick, and held there past it.
    CHECK(tach_angle(0.0f) == doctest::Approx(-135.0f));
    CHECK(tach_angle(RevsParams{}.idle_share) == doctest::Approx(-90.0f));
    CHECK(tach_angle(0.5f) == doctest::Approx(0.0f));
    CHECK(tach_angle(1.0f) == doctest::Approx(135.0f));
    CHECK(tach_angle(1.04f) == doctest::Approx(135.0f));
    CHECK(gauge_angle(0.0f) == doctest::Approx(-60.0f));
    CHECK(gauge_angle(1.0f) == doctest::Approx(60.0f));
}

TEST_CASE("The targeting needles move out from the middle, spread near it, stopping at the edge") {
    CHECK(aim_needle(0.0f, 45.0f) == 0.0f);
    CHECK(aim_needle(45.0f, 45.0f) == doctest::Approx(1.0f));
    CHECK(aim_needle(-90.0f, 45.0f) == doctest::Approx(-1.0f));
    CHECK(aim_needle(5.0f, 45.0f) > 5.0f / 45.0f);
    CHECK(aim_needle(-5.0f, 45.0f) == doctest::Approx(-aim_needle(5.0f, 45.0f)));
}

TEST_CASE("The next wave is offered on the strip, under warnings and notices") {
    MessageInput in;
    in.status = "WAVE 2";
    in.offer = "PRESS N FOR THE NEXT WAVE";
    CHECK(panel_message(in).text == in.offer);
    CHECK(panel_message(in).tone == Tone::Notice);
    in.notice = "ENEMY DOWN";
    in.notice_s = 1.0f;
    CHECK(panel_message(in).text == "ENEMY DOWN");
    in.edge_warning = true;
    CHECK(panel_message(in).text == "EDGE OF THE BATTLE AREA");
}

TEST_CASE("Points just won stand out on the status line, and on nothing louder (#469)") {
    MessageInput in;
    in.status = "WAVE 4   KILLS 8   POINTS 1,240 + 120";
    in.status_accent = " + 120";
    CHECK(panel_message(in).text == in.status);
    CHECK(panel_message(in).accent == " + 120");
    CHECK(panel_message(in).hold < 0.0f);
    in.notice = "WAVE 5";
    in.notice_s = 1.0f;
    CHECK(panel_message(in).text == "WAVE 5");
    CHECK(panel_message(in).accent.empty());
}

TEST_CASE("The message strip says the loudest thing first") {
    MessageInput in;
    in.status = "WAVE 1";
    CHECK(panel_message(in).text == "WAVE 1");
    in.notice = "ENEMY DOWN";
    in.notice_s = 1.0f;
    CHECK(panel_message(in).text == "ENEMY DOWN");
    CHECK(panel_message(in).tone == Tone::Notice);
    in.edge_warning = true;
    CHECK(panel_message(in).text == "EDGE OF THE BATTLE AREA");
    in.going_down = true;
    CHECK(panel_message(in).text == "GOING DOWN");
    in.downed_by = "TAIL CUT LOOSE";
    CHECK(panel_message(in).text == "GOING DOWN: TAIL CUT LOOSE");
    in.own_blast_s = 1.0f;
    in.own_blast_damage = 12.4f;
    CHECK(panel_message(in).text == "OWN BLAST -12");
    in.edge_countdown_s = 6.2f;
    CHECK(panel_message(in).text == "RETURN TO THE BATTLE AREA 7");
    CHECK(panel_message(in).tone == Tone::Warning);
}

TEST_CASE("The pixel font draws digits and capitals; lower case draws as capitals") {
    CHECK(glyph_of('a') == glyph_of('A'));
    CHECK(glyph_of('0') != 0);
    CHECK(glyph_of('~') == 0);
    CHECK(text_width("ABC") == 11);
    CHECK(glyph_pixel(glyph_of('1'), 1, 0)); // the 1's tip, in the middle column
    CHECK_FALSE(glyph_pixel(glyph_of('1'), 0, 0));
}

TEST_CASE("With each panel size, the camera keeps your plane and shadow in view to the top") {
    CameraParams p;
    for (const int size : {96, 80, 64}) {
        const float view_h = static_cast<float>(270 - size);
        for (float heading = 0.0f; heading < 360.0f; heading += 45.0f) {
            for (float z = 0.0f; z <= 600.0f; z += 100.0f) {
                Body b;
                b.x = 1000.0f;
                b.y = 2000.0f;
                b.z = z;
                b.heading_deg = heading;
                Camera cam;
                cam.snap_to(b, p, view_h, ground_zoom(z, 600.0f, 0.25f));
                const ViewXf xf = make_view(cam.focus(), z, 600.0f, 0.25f, 480,
                                            static_cast<int>(view_h), cam.drop());
                const ScreenPt plane = xf.at(b.x, b.y, z);
                const ScreenPt shadow = xf.at(b.x, b.y, 0.0f);
                CAPTURE(size);
                CAPTURE(heading);
                CAPTURE(z);
                CHECK(plane.y >= kCameraPlaneHalf - 1.0f);
                CHECK(plane.y <= view_h - 4.0f);
                CHECK(shadow.y <= view_h);
            }
        }
    }
}

TEST_CASE("A model's wireframe stays near its middle") {
    for (const WireLine& line : top_wireframe(fighter_model())) {
        CHECK(std::abs(line.x0) < 14.0f);
        CHECK(std::abs(line.y0) < 14.0f);
    }
}

namespace {

float drawn_length(const std::vector<WireLine>& lines) {
    float sum = 0.0f;
    for (const WireLine& w : lines) {
        sum += std::hypot(w.x1 - w.x0, w.y1 - w.y0);
    }
    return sum;
}

constexpr Rgb8 kGrey{120, 120, 120};

} // namespace

TEST_CASE("The wireframe draws a surface's outside edge only, with no seams between its blocks") {
    // A wing built from two panels side by side: only the outline of the two together (#301).
    const std::vector<Block> wing = {
        box(-8.0f, -4.0f, 0.0f, 2.0f, 0.0f, 0.2f, kGrey, Part::LeftWing),
        box(-4.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.2f, kGrey, Part::LeftWing)};
    const std::vector<WireLine> lines = top_wireframe(wing);
    CHECK(drawn_length(lines) == doctest::Approx(2.0f * (8.0f + 2.0f)).epsilon(0.001));
    for (const WireLine& w : lines) {
        CHECK_FALSE((std::abs(w.x0 + 4.0f) < 0.01f && std::abs(w.x1 + 4.0f) < 0.01f)); // no seam
    }
    // A block inside another of its surface adds nothing.
    const std::vector<Block> inner = {box(-8.0f, -2.0f, 0.0f, 4.0f, 0.0f, 0.2f, kGrey, Part::Tail),
                                      box(-6.0f, -4.0f, 1.0f, 3.0f, 0.0f, 0.2f, kGrey, Part::Tail)};
    CHECK(drawn_length(top_wireframe(inner)) ==
          doctest::Approx(2.0f * (6.0f + 4.0f)).epsilon(0.001));
    // Two parts are two outlines, even touching.
    const std::vector<Block> two = {
        box(-8.0f, -4.0f, 0.0f, 2.0f, 0.0f, 0.2f, kGrey, Part::LeftWing),
        box(-4.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.2f, kGrey, Part::Engine)};
    CHECK(drawn_length(top_wireframe(two)) == doctest::Approx(2.0f * 12.0f).epsilon(0.001));
}

TEST_CASE("A biplane's upper and lower wings each keep their whole outline") {
    // Their heights don't meet, so they're two surfaces of the one part (owner, #301).
    const std::vector<Block> wings = {
        box(-8.0f, -1.0f, 0.0f, 2.0f, 0.0f, 0.2f, kGrey, Part::LeftWing),  // lower
        box(-9.0f, -1.0f, 0.5f, 2.5f, 3.0f, 3.2f, kGrey, Part::LeftWing)}; // upper, staggered
    CHECK(drawn_length(top_wireframe(wings)) ==
          doctest::Approx(2.0f * (7.0f + 2.0f) + 2.0f * (8.0f + 2.0f)).epsilon(0.001));
}

TEST_CASE("Wing and tail lines stop at the filled body; the engine keeps its whole outline") {
    const std::vector<Block> plane = {
        box(-1.0f, 1.0f, -6.0f, 6.0f, 0.0f, 1.0f, kGrey, Part::Fuselage),
        box(-6.0f, 6.0f, 0.0f, 2.0f, 0.3f, 0.5f, kGrey, Part::LeftWing),
        box(-3.0f, 3.0f, -6.0f, -5.0f, 0.3f, 0.5f, kGrey, Part::Tail),
        box(-0.8f, 0.8f, 4.0f, 6.0f, 0.1f, 0.9f, kGrey, Part::Engine)};
    float engine = 0.0f;
    for (const WireLine& w : top_wireframe(plane)) {
        if (w.part == Part::LeftWing || w.part == Part::Tail) {
            CAPTURE(w.x0);
            CAPTURE(w.x1);
            CHECK(std::abs((w.x0 + w.x1) * 0.5f) >= 0.99f); // never across the body
        }
        if (w.part == Part::Engine) {
            engine += std::hypot(w.x1 - w.x0, w.y1 - w.y0);
        }
    }
    CHECK(engine ==
          doctest::Approx(2.0f * (1.6f + 2.0f)).epsilon(0.001)); // inside the body, all of it
}

TEST_CASE("Paint never changes a plane's damage wireframe") {
    std::vector<Block> structure = {
        box(-1.0f, 1.0f, -6.0f, 6.0f, 0.0f, 1.0f, kGrey, Part::Fuselage),
        box(-6.0f, 6.0f, 0.0f, 2.0f, 0.3f, 0.5f, kGrey, Part::LeftWing)};
    std::vector<Block> painted = structure;
    Block band = box(-1.5f, 1.5f, -1.0f, 3.0f, -0.1f, 1.1f, kGrey, Part::Fuselage);
    band.detail = true; // a paint band wider than the body
    painted.push_back(band);
    CHECK(drawn_length(top_wireframe(painted)) ==
          doctest::Approx(drawn_length(top_wireframe(structure))));
}

TEST_CASE("A stopped engine says why while you glide, under fire and runway warnings") {
    MessageInput in;
    in.status = "WAVE 1";
    in.notice = "ENEMY DOWN";
    in.notice_s = 1.0f;
    in.edge_warning = true;
    in.engine_out = "FUEL TANK RUPTURED";
    CHECK(panel_message(in).text == "FUEL TANK RUPTURED: GLIDE");
    CHECK(panel_message(in).tone == Tone::Warning);
    in.turning_back = true;
    CHECK(panel_message(in).text == "RUNWAY CLOSED: TURNING BACK");
    in.fire = true;
    CHECK(panel_message(in).text == "ENGINE FIRE! DIVE FAST TO PUT IT OUT");
}

TEST_CASE("A fuel leak blinks the FUEL lamp: once a second at the least, faster as it worsens") {
    CHECK(leak_blink_hz(0.0f, 1.0f, 6.0f) == 0.0f);
    CHECK(leak_blink_hz(0.01f, 1.0f, 6.0f) == doctest::Approx(1.05f));
    CHECK(leak_blink_hz(0.5f, 1.0f, 6.0f) == doctest::Approx(3.5f));
    CHECK(leak_blink_hz(1.0f, 1.0f, 6.0f) == doctest::Approx(6.0f));
    CHECK(leak_blink_hz(3.0f, 1.0f, 6.0f) == doctest::Approx(6.0f)); // never past the worst

    // No leak: dark, or steady while the fuel is low.
    for (std::uint32_t tick = 0; tick < 120; ++tick) {
        CHECK_FALSE(fuel_lamp_lit(0.0f, false, tick));
        CHECK(fuel_lamp_lit(0.0f, true, tick));
    }
    // At 1 Hz it's half a second on, half a second off.
    int lit = 0;
    for (std::uint32_t tick = 0; tick < 60; ++tick) {
        lit += fuel_lamp_lit(1.0f, false, tick) ? 1 : 0;
    }
    CHECK(lit == 30);
    CHECK(fuel_lamp_lit(1.0f, false, 0));
    CHECK(fuel_lamp_lit(1.0f, false, 29));
    CHECK_FALSE(fuel_lamp_lit(1.0f, false, 30));
    CHECK_FALSE(fuel_lamp_lit(1.0f, false, 59));
    CHECK(fuel_lamp_lit(1.0f, false, 60));
    // At 6 Hz, 5 ticks on and 5 off.
    for (std::uint32_t tick = 0; tick < 60; ++tick) {
        CHECK(fuel_lamp_lit(6.0f, false, tick) == (tick % 10 < 5));
    }
    // A leak blinks it even when the fuel is low.
    CHECK_FALSE(fuel_lamp_lit(1.0f, true, 30));
}

TEST_CASE("The slip ball rests centred, thrown off going down and sloshing in a stall") {
    PanelState s;
    CHECK(ball_place(s) == 0.0f);
    s.stall = true;
    s.tick = 4; // sin(1.0)
    CHECK(ball_place(s) == doctest::Approx(0.8415f).epsilon(0.001));
    s.going_down = true;
    s.turn_deg_s = -10.0f;
    CHECK(ball_place(s) == 1.0f);
    s.turn_deg_s = 10.0f;
    CHECK(ball_place(s) == -1.0f);
}

TEST_CASE("A held button takes the message strip, red but for the target's; a notice isn't red") {
    MessageInput in;
    in.edge_countdown_s = 5.0f;
    in.hold_name = "SOS";
    in.hold_share = 0.6f;
    const Message held = panel_message(in);
    CHECK(held.text == "SOS");
    CHECK(held.tone == Tone::Warning);
    CHECK(held.hold == doctest::Approx(0.6f));

    // The target button's isn't an emergency: a notice, still over everything (#472).
    in.hold_name = "SIGHTING TARGET";
    in.hold_tone = Tone::Notice;
    const Message target = panel_message(in);
    CHECK(target.text == "SIGHTING TARGET");
    CHECK(target.tone == Tone::Notice);
    CHECK(target.hold == doctest::Approx(0.6f));

    MessageInput said;
    said.notice = "ZOOM: FAR";
    said.notice_s = 1.0f;
    const Message zoom = panel_message(said);
    CHECK(zoom.tone == Tone::Notice);
    CHECK(zoom.hold < 0.0f);
}

TEST_CASE("With a pad's button given for a key, the strip's offers name the button") {
    MessageInput in;
    in.fire = true;
    in.bottles = 1;
    in.extinguish_key = std::string(1, static_cast<char>(0x80 + 15)); // LT's token
    CHECK(panel_message(in).text.find(in.extinguish_key) != std::string::npos);
}
