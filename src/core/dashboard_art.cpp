#include "core/dashboard_art.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>

#include "core/fighter.hpp"
#include "core/hash.hpp"
#include "core/panel_painter.hpp"
#include "core/pixel_font.hpp"
#include "core/text.hpp"
#include "core/units.hpp"
#include "core/weapons_box.hpp"
#include "core/wireframe.hpp"

namespace wof {
namespace {

// Every part the panel can't do without.
constexpr std::array kNeeded = {
    "panel_background",
    "airspeed_face",
    "airspeed_needle",
    "altimeter_face",
    "altimeter_needle_long",
    "altimeter_needle_short",
    "compass_face",
    "compass_card",
    "compass_north",
    "compass_letters",
    "turnbank_face",
    "turnbank_tube",
    "turnbank_ball",
    "turnbank_needle",
    "climb_face",
    "climb_needle",
    "pitch_face",
    "pitch_needle",
    "target_face",
    "target_needle_turn",
    "target_needle_pitch",
    "tach_face",
    "tach_needle",
    "fuel_face",
    "fuel_needle",
    "oil_face",
    "oil_needle",
    "clock_face",
    "clock_hand_hour",
    "clock_hand_minute",
    "weapons_background",
    "weapons_drum",
    "weapons_label",
    "weapons_lamp_on",
    "weapons_lamp_off",
    "weapons_dot_on",
    "weapons_dot_off",
    "weapons_pick_on",
    "weapons_pick_off",
    "lamp_stall_on",
    "lamp_stall_off",
    "lamp_engine_on",
    "lamp_engine_off",
    "lamp_fuel_on",
    "lamp_fuel_off",
    "lamp_edge_on",
    "lamp_edge_off",
    "lamp_down_on",
    "lamp_down_off",
    "lamp_blast_on",
    "lamp_blast_off",
    "message_background",
    "damage_background",
    "damage_pilot_light",
};

// And the jet's.
constexpr std::array kJetNeeded = {
    "panel_background", "caution_face",       "engine_face",       "radar_face",
    "heading_face",     "speed_face",         "target_face",       "alt_face",
    "horizon_face",     "clocks_face",        "runway_lamp_green", "runway_lamp_yellow",
    "runway_lamp_red",  "message_background", "damage_background", "damage_pilot_light",
};

void face(Painter& p, const std::string& dial, UnitSystem units) {
    p.image(dial + "_face");
    p.markings(dial, units);
}

void compass(const PanelState& s, Painter& p) {
    const ArtRect dial = p.rect("compass_face");
    const ArtRect card = p.rect("compass_card");
    p.image("compass_face");
    const GaugeFault& fault = s.fault[static_cast<std::size_t>(Gauge::Compass)];
    if (fault.blank) {
        p.image("compass_lubber");
        return;
    }
    // The card turns under the mark, wagging like the needles.
    const float rim = static_cast<float>(card.h) * 0.5f;
    const auto card_gauge = static_cast<std::size_t>(Gauge::Compass);
    const float turn = -(s.heading_deg + fault.jitter_deg + s.wag_deg[card_gauge] +
                         Painter::arc_deg(s.quiver_px[card_gauge], rim));
    for (int a = 30; a < 360; a += 30) {
        if (a % 90 != 0) {
            const Point out = Painter::polar(dial, turn + static_cast<float>(a), rim - 0.5f);
            const Point in = Painter::polar(dial, turn + static_cast<float>(a), rim - 2.0f);
            p.canvas().line(out.x, out.y, in.x, in.y, p.layout().colour("compass_card"));
        }
    }
    const std::array<const char*, 4> letters = {"N", "E", "S", "W"};
    for (int i = 0; i < 4; ++i) {
        const Point at = Painter::polar(dial, turn + static_cast<float>(i) * 90.0f, rim - 4.0f);
        p.text_at(at.x, at.y, letters[static_cast<std::size_t>(i)],
                  p.layout().colour(i == 0 ? "compass_north" : "compass_letters"));
    }
    p.image("compass_lubber");
}

// The airspeed dial's stall marks, a pixel wide just inside its rim: red up to the stall speed,
// amber for the warning's margin above it. They move up in a turn, and sit lower with flaps fitted.
void stall_arcs(const PanelState& s, Painter& p, UnitSystem units) {
    const ArtRect dial = p.rect("airspeed_face");
    if (s.stall_mph <= 0.0f || dial.w <= 0) {
        return;
    }
    const float radius = static_cast<float>(dial.w) * 0.5f - 3.0f;
    const float from = airspeed_angle(0.0f, units);
    const float stall = airspeed_angle(s.stall_mph, units);
    const float top = airspeed_angle(s.stall_mph + s.stall_warn_mph, units);
    for (float a = from; a <= top; a += 1.0f) {
        const Colour colour = a <= stall ? kWarn : kAccent;
        const Point at = Painter::polar(dial, a, radius);
        p.canvas().set(static_cast<int>(std::floor(at.x)), static_cast<int>(std::floor(at.y)),
                       colour);
    }
}

// At power-on (PanelState::swing) the needles below swing up from where each dial reads zero, but
// the altimeter rounds to the altitude like a real one climbing: it reads the height swung up, so
// its needles go round through whole turns, past the height by the swing's overshoot and back. The
// compass card, the clock and the targeting gauge don't swing.
void dials(const PanelState& s, Painter& p) {
    const UnitSystem units = nation_units(s.nation);
    const int engines = std::clamp(s.engines, 1, 2);

    face(p, "airspeed", units);
    stall_arcs(s, p, units);
    p.use(s, Gauge::Airspeed, 163.0f);
    p.swings_from(airspeed_angle(0.0f, units), s.swing);
    p.needle("airspeed_needle", p.rect("airspeed_face"), airspeed_angle(s.speed_mph, units));
    p.image("airspeed_hub");

    const ArtRect alt = p.rect("altimeter_face");
    // The height swung up (exactly the height at 1), not the needles: no swings_from here.
    const AltimeterAngles heights = altimeter_angles(s.height_u * s.swing, units);
    face(p, "altimeter", units);
    p.use(s, Gauge::Altimeter, 205.0f);
    // A three-pointer: the small third needle (tens of thousands) under the other two.
    p.needle("altimeter_needle_third", alt, heights.ten_thousands, Painter::Tip::Triangle);
    p.needle("altimeter_needle_short", alt, heights.thousands);
    p.needle("altimeter_needle_long", alt, heights.hundreds);
    p.image("altimeter_hub");

    compass(s, p);

    // The turn needle, and the ball in its tube (ball_place, wagging).
    const ArtRect turn = p.rect("turnbank_face");
    face(p, "turnbank", units);
    p.use(s, Gauge::TurnBank, 160.0f);
    p.swings_from(turn_angle(0.0f), s.swing); // the needle; the ball doesn't
    p.needle("turnbank_needle", turn, turn_angle(s.turn_deg_s));
    p.image("turnbank_hub");
    p.image("turnbank_tube");
    const int run = (p.rect("turnbank_tube").w - p.rect("turnbank_ball").w) / 2;
    const float slide = (ball_place(s) + s.ball_wag) * static_cast<float>(run) + s.ball_quiver_px;
    p.image("turnbank_ball", std::clamp(static_cast<int>(std::lround(slide)), -run, run));

    face(p, "climb", units);
    p.use(s, Gauge::Climb, 196.0f);
    p.swings_from(climb_angle(0.0f, units), s.swing);
    p.needle("climb_needle", p.rect("climb_face"), climb_angle(s.vz_u_s, units));
    p.image("climb_hub");

    face(p, "pitch", units);
    p.use(s, Gauge::Pitch, 150.0f);
    p.swings_from(pitch_gauge_angle(0.0f), s.swing);
    if (s.assisted) {
        p.image("pitch_assist_zone");
    }
    p.needle("pitch_needle", p.rect("pitch_face"), pitch_gauge_angle(s.pitch_deg));
    p.image("pitch_hub");

    const ArtRect tach = p.rect("tach_face");
    face(p, "tach", units);
    p.use(s, Gauge::Tach, 215.0f);
    p.swings_from(tach_angle(0.0f), s.swing);
    for (int e = engines - 1; e >= 0; --e) {
        const auto i = static_cast<std::size_t>(e);
        p.needle(e == 0 ? "tach_needle" : "tach_needle_2", tach, tach_angle(s.revs[i]));
    }
    p.image("tach_hub");

    face(p, "fuel", units);
    p.use(s, Gauge::Fuel, 170.0f);
    p.swings_from(gauge_angle(0.0f), s.swing);
    p.needle("fuel_needle", p.rect("fuel_face"), gauge_angle(s.fuel));
    p.image("fuel_hub");

    // Oil pressure falls with the engine's damage, and flutters when it's critical.
    const ArtRect oil = p.rect("oil_face");
    face(p, "oil", units);
    p.use(s, Gauge::Oil, 188.0f);
    p.swings_from(gauge_angle(0.0f), s.swing);
    for (int e = engines - 1; e >= 0; --e) {
        const auto i = static_cast<std::size_t>(e);
        const float share = s.engine_running[i] ? s.engine_share[i] : 0.0f;
        float pressure = 0.7f * share;
        if (share > 0.0f && share < 0.25f) {
            pressure += 0.08f * std::sin(static_cast<float>(s.tick) * 0.5f + static_cast<float>(e));
        }
        p.needle(e == 0 ? "oil_needle" : "oil_needle_2", oil, gauge_angle(pressure));
    }
    p.image("oil_hub");

    const ArtRect clock = p.rect("clock_face");
    face(p, "clock", units);
    p.use(s, Gauge::Clock, 160.0f);
    p.image("clock_run_dial");
    if (const ArtRect* inner = p.layout().find("clock_run_dial")) {
        // The small dial: the time since the run started.
        p.needle("clock_run_hand_second", *inner, std::fmod(s.run_s, 60.0f) * 6.0f);
        p.needle("clock_run_hand_minute", *inner, std::fmod(s.run_s / 60.0f, 60.0f) * 6.0f);
    }
    const float hour = static_cast<float>(s.clock_h % 12) + static_cast<float>(s.clock_m) / 60.0f;
    p.needle("clock_hand_hour", clock, hour * 30.0f);
    p.needle("clock_hand_minute", clock, static_cast<float>(s.clock_m) * 6.0f);
    p.image("clock_hub");
    p.done();
}

// The targeting gauge: a vertical line for the turn, a level one for the pitch, both on the
// centre ring when lined up; the range under them.
void target(const PanelState& s, Painter& p) {
    const ArtRect dial = p.rect("target_face");
    p.image("target_face");
    p.image("target_ring");
    const GaugeFault& fault = s.fault[static_cast<std::size_t>(Gauge::Target)];
    if (s.wrecked || (s.targeting && fault.blank)) {
        return;
    }
    if (!s.targeting) {
        // The words above and below the ring, no needles.
        const ArtRect ring = p.rect("target_ring");
        const auto centred = [&](const char* words, int top) {
            p.canvas().text(static_cast<int>(dial.cx()) - text_width(words) / 2, top, words, kInk);
        };
        centred("LEAD", ring.y - kGlyphH - 2);
        centred("OFF", ring.y + ring.h + 2);
        return;
    }
    // The needles travel three quarters of the way out; with no enemy they park there.
    const float reach = static_cast<float>(dial.w) * 0.5f - 4.0f;
    const float travel = reach * 0.75f;
    const float thrown = fault.jitter_deg * 0.5f; // pixels: a cracked dial's needles
    const float x = (s.locked ? aim_needle(s.aim_turn_deg, 45.0f) * travel : -travel) + thrown;
    const float y = (s.locked ? -aim_needle(s.aim_pitch_deg, 20.0f) * travel : travel) - thrown;
    const float tall = std::sqrt(std::max(0.0f, reach * reach - x * x));
    const float wide = std::sqrt(std::max(0.0f, reach * reach - y * y));
    p.canvas().line(dial.cx() + x, dial.cy() - tall, dial.cx() + x, dial.cy() + tall,
                    p.layout().colour("target_needle_turn"));
    p.canvas().line(dial.cx() - wide, dial.cy() + y, dial.cx() + wide, dial.cy() + y,
                    p.layout().colour("target_needle_pitch"));
    if (s.locked && s.auto_holding) {
        const ArtRect lead = p.rect("target_lead");
        p.canvas().text(lead.x, lead.y, "AUTO", p.layout().colour("target_lead"));
    } else if (s.locked && s.lead) {
        p.image("target_lead");
    }
    if (s.locked) { // with no target the parked needles say so
        const bool imperial = nation_units(s.nation) == UnitSystem::Imperial;
        const float v = imperial ? s.target_ft : s.target_ft * kMetresPerFoot;
        const std::string range =
            std::to_string(static_cast<int>(std::lround(v / 10.0f)) * 10) + (imperial ? "FT" : "M");
        const int wide_px = text_width(range) + 2;
        const int left = static_cast<int>(dial.cx()) - wide_px / 2;
        const int top = static_cast<int>(dial.cy()) + 9;
        p.canvas().fill({left, top, wide_px, kGlyphH + 2}, kDark);
        p.canvas().text(left + 1, top + 1, range, kInk);
    }
    if (s.locked && s.on_target) {
        p.image("target_hit_rim");
    }
}

// The weapons box (issue #228, design/dashboard.md): a row for each gun calibre (its name and four
// 7x7 drums of one digit each), then, below a divider, a row for each heavy weapon (its name, the
// selected lamp, and a lamp for each round). The places are weapons_box()'s, from the box's corner.
void weapons(const PanelState& s, Painter& p) {
    const ArtRect box = p.rect("weapons_background");
    p.image("weapons_background");
    if (box.w <= 0) {
        return;
    }
    Canvas& c = p.canvas();
    const WeaponsBox rows = weapons_box(s);
    const Colour label = p.layout().colour("weapons_label");
    const Colour drum = p.layout().colour("weapons_drum");
    // A cracked heavy-weapons display blinks its lamps; shot down, they all go out.
    const bool blank = s.fault[static_cast<std::size_t>(Gauge::Bombs)].blank;
    for (const WeaponRow& row : rows.rows) {
        const int top = box.y + row.top;
        const int name_x =
            row.kind == RowKind::Gun ? gun_name_x(text_width(row.name)) : kWeaponNameX;
        c.text(box.x + name_x, top + 1, row.name, label);
        if (row.kind == RowKind::Gun) {
            // A cracked counter's frozen drums are already in its rounds (CockpitDamage).
            const std::string digits = ammo_digits(row.rounds);
            for (int cell = 0; cell < kAmmoDrums; ++cell) {
                const int x = box.x + kGunDrumX + kWeaponCellPitch * cell;
                c.fill({x, top, kWeaponRowH, kWeaponRowH}, drum);
                c.text(x + 2, top + 1, digits.substr(static_cast<std::size_t>(cell), 1),
                       row.rounds > 0 ? kInk : kWarn);
            }
            continue;
        }
        if (blank) {
            continue;
        }
        p.image_at(row.selected && !s.wrecked ? "weapons_pick_on" : "weapons_pick_off",
                   box.x + kWeaponPickX, top);
        for (const LampSpot& lamp : row.lamps) {
            const bool lit = lamp.lit && !s.wrecked;
            const char* part = lamp.size == 7 ? (lit ? "weapons_lamp_on" : "weapons_lamp_off")
                                              : (lit ? "weapons_dot_on" : "weapons_dot_off");
            p.image_at(part, box.x + lamp.x, box.y + lamp.y);
        }
    }
    if (rows.divider >= 0) { // between the guns and the heavy weapons: a dark line over a light one
        c.fill({box.x + kWeaponPickX, box.y + rows.divider, 58, 1}, rgb(26, 26, 20));
        c.fill({box.x + kWeaponPickX, box.y + rows.divider + 1, 58, 1}, rgb(104, 108, 74));
    }
}

void lamps(const PanelState& s, Painter& p) {
    bool engine_out = false;
    for (int e = 0; e < std::clamp(s.engines, 1, 2); ++e) {
        engine_out = engine_out || !s.engine_running[static_cast<std::size_t>(e)];
    }
    // Burning, the engine light flashes.
    const bool engine = s.engine_fire ? (s.tick / 8u) % 2u == 0u : engine_out;
    // Close to a stall the STALL light flashes; stalled, it stays on.
    const bool stall = s.stall || (s.stall_warning && (s.tick / 8u) % 2u == 0u);
    // A fuel leak makes the FUEL light blink, faster the worse it is; low fuel alone keeps it on.
    const bool fuel = fuel_lamp_lit(s.leak_blink_hz, s.low_fuel, s.tick);
    const std::array<std::pair<const char*, bool>, 6> lit = {{{"stall", stall},
                                                              {"engine", engine},
                                                              {"fuel", fuel},
                                                              {"edge", s.edge},
                                                              {"down", s.going_down},
                                                              {"blast", s.own_blast}}};
    for (const auto& [name, on] : lit) {
        const std::string lamp = std::string("lamp_") + name;
        p.image(lamp + "_label");
        if (s.wrecked) {
            p.image(lamp + "_off");
            const ArtRect at = p.rect(lamp + "_off");
            p.stamp("lamp_broken_bar", at.x + at.w / 2, at.y + at.h / 2);
            continue;
        }
        p.image(lamp + (on ? "_on" : "_off"));
    }
}

// The runway (design/base.md): the timer's needle sweeps down the closed time, and the lamp says
// green open, yellow closed (an SOS to call), red closed with the SOS used.
void runway(const PanelState& s, Painter& p) {
    const ArtRect dial = p.rect("runway_face");
    if (dial.w <= 0) {
        return; // a custom panel without it
    }
    p.image("runway_face");
    p.use(s, Gauge::Runway, 180.0f);
    p.swings_from(0.0f, s.swing); // from straight up, where it reads open
    if (s.runway_closed_s > 0.0f || s.wrecked) {
        const float share = s.runway_full_s > 0.0f ? s.runway_closed_s / s.runway_full_s : 0.0f;
        p.needle("runway_needle", dial, 360.0f * std::min(1.0f, share));
    }
    p.done();
    p.image("runway_hub");
    const char* lamp = s.runway_closed_s <= 0.0f ? "runway_lamp_green"
                       : s.sos_used              ? "runway_lamp_red"
                                                 : "runway_lamp_yellow";
    p.image("runway_lamp_label");
    p.image(lamp);
    if (s.wrecked) { // shot down: it goes out, under cracked glass like the status lamps
        p.put_out(lamp);
        const ArtRect at = p.rect(lamp);
        p.stamp("lamp_broken_bar", at.x + at.w / 2, at.y + at.h / 2);
    }
}

} // namespace

// The plane's wireframe, each part shaded by what's left of it, the body filled; the pilot has a
// light of their own.
void damage_diagram(const PanelState& s, Painter& p) {
    const ArtRect box = p.rect("damage_background");
    p.stretched("damage_background");
    const auto health = [&s](Part part) { return s.health[static_cast<std::size_t>(part)]; };
    const std::vector<Block> model = airframe_model(s.model);
    const std::vector<WireLine> lines = top_wireframe(model);
    const std::vector<std::vector<WirePoint>> body = body_shapes(model);
    // Nose up, at about a 28 u span across the box, a bigger plane shrunk until what's drawn fits:
    // 3 px inside the box, and above the PILOT light and label, centred in that space.
    float left = 0.0f;
    float right = 0.0f;
    float back = 0.0f;
    float front = 0.0f;
    const auto reach = [&](float x, float y) {
        left = std::min(left, x);
        right = std::max(right, x);
        back = std::min(back, y);
        front = std::max(front, y);
    };
    for (const WireLine& w : lines) {
        reach(w.x0, w.y0);
        reach(w.x1, w.y1);
    }
    for (const std::vector<WirePoint>& shape : body) {
        for (const WirePoint& w : shape) {
            reach(w.x, w.y);
        }
    }
    constexpr int kInset = 3;
    const int label_top = std::min(p.rect("damage_pilot_light").y, p.rect("damage_pilot_label").y);
    const float room_left = static_cast<float>(box.x + kInset);
    const float room_right = static_cast<float>(box.x + box.w - 1 - kInset);
    const float room_top = static_cast<float>(box.y + kInset);
    const float room_bottom = static_cast<float>(label_top - kInset);
    const float usual = static_cast<float>(std::min(box.w, box.h) - 8) / 28.0f;
    // A pixel kept spare each way for the snap to a whole pixel below, which can move it half a
    // pixel (a box of odd size, #322).
    const float scale =
        std::min({usual, (room_right - room_left - 1.0f) / std::max(right - left, 1.0f),
                  (room_bottom - room_top - 1.0f) / std::max(front - back, 1.0f)});
    // Its middle on a whole pixel, snapped to 1/64 px first: the room's middle across is a half
    // pixel, and a hair's difference in a model's numbers (one compiler's maths against another's)
    // mustn't tip it one way on Windows and the other on Linux.
    const auto whole = [](float v) { return std::floor(std::round(v * 64.0f) / 64.0f + 0.5f); };
    const float ox = whole((room_left + room_right) * 0.5f - (left + right) * 0.5f * scale);
    const float oy = whole((room_top + room_bottom) * 0.5f + (back + front) * 0.5f * scale);
    // What a line shows: its part's health, or gone with what it hangs from (a twin's engine with
    // its lost wing, drawn as the wing is).
    const auto shown = [&](const WireLine& w) {
        return w.mount != Part::Fuselage && health(w.mount) <= 0.0f ? 0.0f : health(w.part);
    };
    // The parts that are gone (grey) or those still there.
    const auto draw_lines = [&](bool gone) {
        for (const WireLine& w : lines) {
            if (w.part != Part::Cockpit && (shown(w) <= 0.0f) == gone) {
                p.canvas().line(ox + w.x0 * scale, oy - w.y0 * scale, ox + w.x1 * scale,
                                oy - w.y1 * scale, damage_tint(shown(w)));
            }
        }
    };
    draw_lines(true); // first, under the rest
    for (const std::vector<WirePoint>& shape : body) {
        std::vector<Point> outline;
        for (const WirePoint& w : shape) {
            outline.push_back({ox + w.x * scale, oy - w.y * scale});
        }
        p.canvas().polygon(outline, damage_tint(health(Part::Fuselage)));
    }
    draw_lines(false);
    p.image("damage_pilot_label");
    const ArtRect light = p.rect("damage_pilot_light");
    p.image("damage_pilot_light");
    p.canvas().fill({light.x + 1, light.y + 1, light.w - 2, light.h - 2},
                    damage_tint(health(Part::Cockpit)));
}

namespace {

// Each gauge's place on the panel, by Gauge (the radar is only the jet's).
constexpr std::array<const char*, kGauges> kGaugeParts = {
    "airspeed_face", "altimeter_face",     "compass_face",       "turnbank_face", "climb_face",
    "pitch_face",    "target_face",        "tach_face",          "fuel_face",     "oil_face",
    "clock_face",    "weapons_background", "weapons_background", "runway_face",   ""};

// A gauge's crack: by its dial's size, or the box one. The guns' and the heavy weapons' cracks
// share the weapons box: each is centred in its own part of it (above or below the divider, or
// the middle with no heavy weapons), kept inside the box.
void crack(Painter& p, const PanelState& s, Gauge g, int variant) {
    const ArtRect r = p.rect(kGaugeParts[static_cast<std::size_t>(g)]);
    if (r.w <= 0) {
        return;
    }
    const std::string letter(1, static_cast<char>('a' + variant % kCrackVariants));
    if (g == Gauge::Ammo || g == Gauge::Bombs) {
        const int split = weapons_box(s).split;
        const int middle = g == Gauge::Ammo ? split / 2 : (split + r.h) / 2;
        constexpr int kHalf = 12; // the box crack picture is 24 tall
        p.stamp("crack_box_" + letter, r.x + r.w / 2, r.y + std::clamp(middle, kHalf, r.h - kHalf));
        return;
    }
    const int size = r.w >= 48 ? 48 : r.w >= 38 ? 38 : r.w >= 30 ? 30 : r.w >= 24 ? 24 : 16;
    p.stamp("crack_" + std::to_string(size) + "_" + letter, r.x + r.w / 2, r.y + r.h / 2);
}

} // namespace

std::string panel_picture(bool tear, int variant) {
    return std::string(tear ? "tear_" : "hole_") + static_cast<char>('a' + variant % 3);
}

namespace {

// Cockpit damage over the instruments: the marks and cracked gauges, or, shot down, everything.
void wear(const PanelState& s, Painter& p) {
    if (!s.wrecked) {
        // Holes and tears never on the message strip, the damage diagram or the warning lamps; the
        // diagram's glass cracks, off centre so the plane still reads.
        std::vector<ArtRect> keep = {p.rect("message_background"), p.rect("damage_background")};
        for (const char* lamp : {"stall", "engine", "fuel", "edge", "down", "blast"}) {
            keep.push_back(p.rect(std::string("lamp_") + lamp + "_off"));
            keep.push_back(p.rect(std::string("lamp_") + lamp + "_label"));
        }
        keep.push_back(p.rect("runway_lamp_green"));
        keep.push_back(p.rect("runway_lamp_label"));
        for (const PanelMark& m : s.panel_marks) {
            p.stamp(panel_picture(m.tear, m.variant), m.x, m.y, keep);
        }
        const ArtRect diagram = p.rect("damage_background");
        if (s.diagram_cracks > 0 && diagram.w > 0) {
            p.stamp("crack_48_a", diagram.x + diagram.w / 2 + 14, diagram.y + diagram.h / 2 - 14);
        }
        if (s.diagram_cracks > 1 && diagram.w > 0) {
            p.stamp("crack_48_b", diagram.x + diagram.w / 2 - 14, diagram.y + diagram.h / 2 + 12);
        }
        for (int i = 0; i < kGauges; ++i) {
            const int cracked = s.crack[static_cast<std::size_t>(i)];
            if (cracked > 0) {
                crack(p, s, static_cast<Gauge>(i), cracked - 1);
            }
        }
        return;
    }
    struct Wound {
        int x;
        int y;
        bool tear;
        int variant;
    };
    constexpr std::array<Wound, 10> kWounds = {{{35, 36, false, 0},
                                                {90, 38, false, 1},
                                                {196, 14, false, 2},
                                                {316, 58, false, 0},
                                                {357, 28, false, 1},
                                                {470, 12, false, 2},
                                                {160, 60, true, 1},
                                                {262, 60, true, 0},
                                                {386, 54, true, 2},
                                                {92, 56, true, 0}}};
    for (const Wound& w : kWounds) {
        p.stamp(panel_picture(w.tear, w.variant), w.x, w.y);
    }
    for (int i = 0; i < kGauges; ++i) {
        crack(p, s, static_cast<Gauge>(i), (i * 3 + 2) % kCrackVariants);
    }
    const ArtRect diagram = p.rect("damage_background");
    p.stamp("crack_diagram", diagram.x + diagram.w / 2, diagram.y + diagram.h / 2);
    // The message strip cracks near its ends, so its words still read.
    const ArtRect strip = p.rect("message_background");
    for (const int at : {50, 354}) {
        p.stamp("strip_crack", strip.x + at, strip.y + strip.h / 2);
    }
}

} // namespace

// Shot down, the strip is a broken LCD: its words jitter left and right, leave copies of
// themselves to the sides, tear between rows and flicker. `shake` counts about 60 a second.
void broken_words(Canvas& c, const ArtRect& strip, std::string_view words, Colour colour,
                  std::uint32_t shake) {
    const auto roll = [shake](std::uint32_t spell, int salt) {
        return hash2(0, static_cast<int>(shake / spell), salt, 5);
    };
    const std::uint64_t flicker = roll(3u, 1) % 16u;
    if (flicker == 0u) {
        return; // cut out altogether
    }
    const Colour strength = flicker <= 2u ? 0x60u : 0xffu;

    // A throw to either side: a small one, or now and then a big one.
    const auto thrown = [](std::uint64_t r, int least, int most) {
        const auto far = least + static_cast<int>(r % static_cast<unsigned>(most - least + 1));
        return (r & 0x100u) != 0u ? far : -far;
    };
    const std::uint64_t jolt = roll(4u, 0);
    const bool lurch = jolt % 5u == 0u;
    const int jump = thrown(jolt >> 16u, lurch ? 4 : 0, lurch ? 8 : 2);
    const std::uint64_t ripped = roll(4u, 2);
    const int tear = ripped % 6u == 0u ? thrown(ripped >> 16u, 2, 4) : 0;
    const int tear_row = 1 + static_cast<int>((ripped >> 32u) % (kGlyphH - 1));
    const std::uint64_t echo = roll(6u, 3);
    const int ghost = thrown(echo >> 16u, 3, 9);

    Canvas ink(strip.w, kGlyphH);
    ink.text_centred(strip.cx() - static_cast<float>(strip.x), 0, words, colour);
    const int top = static_cast<int>(std::floor(strip.cy())) - kGlyphH / 2;
    const auto copy = [&](int shift, Colour alpha) {
        for (int row = 0; row < kGlyphH; ++row) {
            const int dx = shift + (row >= tear_row ? tear : 0);
            for (int col = 0; col < strip.w; ++col) {
                const Colour px = ink.at(col, row);
                const int x = col + dx;
                if (px != 0u && x >= 0 && x < strip.w) {
                    c.set(strip.x + x, top + row, (px & 0x00ffffffu) | (alpha << 24u));
                }
            }
        }
    };
    if (lurch || echo % 4u != 0u) {
        copy(jump + ghost, strength / 3u);
    }
    if (lurch) {
        copy(jump - ghost, strength / 4u); // thrown hard, a copy on both sides
    }
    copy(jump, strength);
}

std::vector<std::string> damage_art_names() {
    std::vector<std::string> names;
    for (const char* size : {"48", "38", "30", "24", "16", "box"}) {
        for (int v = 0; v < kCrackVariants; ++v) {
            names.push_back(std::string("crack_") + size + "_" + static_cast<char>('a' + v));
        }
    }
    for (int v = 0; v < 3; ++v) {
        names.push_back(panel_picture(false, v));
        names.push_back(panel_picture(true, v));
    }
    for (const char* one : {"crack_diagram", "lamp_broken", "lamp_broken_bar", "strip_crack",
                            "canopy_big", "canopy_mid", "canopy_small"}) {
        names.emplace_back(one);
    }
    return names;
}

const ArtRect* ArtLayout::find(std::string_view name) const noexcept {
    const auto found = parts.find(name);
    return found == parts.end() ? nullptr : &found->second;
}

Colour ArtLayout::colour(std::string_view name) const noexcept {
    const auto found = colours.find(name);
    return found == colours.end() ? kInk : found->second;
}

// The owner's art was drawn 480 x 80. The panel is two rows taller, for the message strip (owner,
// 2026-12-10), so the parts that have to follow are moved here rather than in the art: the strip
// grows, and the damage box with it, to end level. On the pre-war panel the box stays square, so
// the gauges between the bombs box and it move left, spaced evenly, and the strip is shorter.
void arrange_layout(ArtLayout& layout, PanelKind panel) {
    constexpr int kShift = 3;
    const bool jet = glass_panel(panel);
    for (auto& [name, r] : layout.parts) {
        if (name == "message_background") {
            r.h += kStripExtra;
            r.w -= jet ? 0 : kShift;
        } else if (name == "damage_background") {
            const int grow = kStripExtra + 1; // the strip ended a pixel lower
            r.h += grow;
            if (!jet) {
                r.x -= kShift;
                r.w += grow;
            }
        } else if (name.starts_with("damage_pilot")) {
            r.x -= jet ? 0 : 1;
            r.y += kStripExtra + 1;
        } else if (!jet && name != "panel_background" && r.x >= 160) {
            r.x -= kShift;
        }
    }
}

bool parse_art_layout(std::string_view text, ArtLayout& layout, std::string& errors,
                      PanelKind panel) {
    const std::size_t errors_before = errors.size();
    int line = 0;
    while (!text.empty()) {
        const auto end = text.find('\n');
        std::string_view row = trim(text.substr(0, end));
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        ++line;
        if (row.empty() || row.front() == '#') {
            continue;
        }
        const auto word = [&row] {
            const auto space = row.find_first_of(" \t");
            const std::string_view w = row.substr(0, space);
            row = space == std::string_view::npos ? std::string_view{} : trim(row.substr(space));
            return w;
        };
        const std::string_view name = word();
        const int wanted = name == "fill" ? 3 : 7;
        std::array<int, 7> v{};
        bool ok = true;
        for (int i = 0; i < wanted; ++i) {
            ok = parse_int(word(), v[static_cast<std::size_t>(i)]) && ok;
        }
        if (!ok || !row.empty()) {
            report_line(errors, line, "bad layout line for " + std::string(name));
            continue;
        }
        if (name == "fill") {
            layout.fill = rgb(v[0], v[1], v[2]);
        } else {
            layout.parts[std::string(name)] = {v[0], v[1], v[2], v[3]};
            layout.colours[std::string(name)] = rgb(v[4], v[5], v[6]);
        }
    }
    const auto need = [&](const char* needed) {
        if (layout.find(needed) == nullptr) {
            errors += std::string("layout has no ") + needed + "\n";
        }
    };
    if (glass_panel(panel)) {
        std::for_each(kJetNeeded.begin(), kJetNeeded.end(), need);
    } else {
        std::for_each(kNeeded.begin(), kNeeded.end(), need);
    }
    arrange_layout(layout, panel);
    return errors.size() == errors_before;
}

Colour dimmed(Colour c, float glow) noexcept {
    if (glow >= 1.0f) {
        return c;
    }
    const float k = std::max(glow, 0.0f);
    const auto channel = [c, k](unsigned shift) {
        const auto v = static_cast<float>((c >> shift) & 0xffu) * k;
        return static_cast<Colour>(std::lround(v)) << shift;
    };
    return (c & 0xff000000u) | channel(16u) | channel(8u) | channel(0u);
}

void paint_panel(Canvas& c, const ArtLayout& layout, const ArtPictures& art, const PanelState& s) {
    c.clear(layout.fill);
    Painter p(c, layout, art);
    if (s.panel == PanelKind::Jet) {
        paint_jet_panel(p, s);
    } else if (s.panel == PanelKind::Starling) {
        paint_starling_panel(p, s);
    } else {
        p.image("panel_background");
        p.stretched("message_background");
        const ArtRect strip = p.rect("message_background");
        const Colour said = s.tone == Tone::Warning  ? kWarn
                            : s.tone == Tone::Notice ? kAccent
                                                     : kInk;
        if (s.wrecked) {
            broken_words(c, strip, s.message, said, s.shake);
        } else {
            p.strip_words(strip.cx(), strip.cy(), s.message, said, s.hold, s.pad_family, s.accent,
                          kAccent);
        }
        lamps(s, p);
        weapons(s, p);
        dials(s, p);
        target(s, p);
        runway(s, p);
        damage_diagram(s, p);
        wear(s, p);
    }
    // Powering on (the mission intro): the damage diagram's box dark, everything in it alike (the
    // plane, the PILOT light, any crack); the rest of the panel lit.
    if (s.diagram_glow < 1.0f) {
        const ArtRect box = p.rect("damage_background");
        for (int y = std::max(box.y, 0); y < std::min(box.y + box.h, c.height()); ++y) {
            for (int x = std::max(box.x, 0); x < std::min(box.x + box.w, c.width()); ++x) {
                c.put(x, y, dimmed(c.at(x, y), s.diagram_glow));
            }
        }
    }
}

} // namespace wof
