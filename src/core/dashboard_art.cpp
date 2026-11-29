#include "core/dashboard_art.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/fighter.hpp"
#include "core/pixel_font.hpp"
#include "core/text.hpp"
#include "core/units.hpp"
#include "core/wireframe.hpp"

namespace wof {
namespace {

constexpr Colour kInk = rgb(230, 226, 204);
constexpr Colour kAccent = rgb(240, 188, 60);
constexpr Colour kWarn = rgb(232, 60, 44);
constexpr Colour kDark = rgb(18, 19, 16);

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
    "ammo_background",
    "ammo_drum",
    "ammo_label",
    "bombs_background",
    "bombs_lamp_on",
    "bombs_lamp_off",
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

class Painter {
  public:
    Painter(Canvas& c, const ArtLayout& l, const ArtPictures& art) : c_(c), l_(l), art_(art) {}

    // A part where the layout puts it (or shifted from there), if there is one.
    void image(std::string_view name, int dx = 0, int dy = 0) {
        const ArtRect* r = l_.find(name);
        const auto p = art_.find(name);
        if (r != nullptr && p != art_.end()) {
            c_.blit(p->second, r->x + dx, r->y + dy);
        }
    }

    // A dial's markings in the plane's units: "_de" for metric if there, else "_us" or plain.
    void markings(const std::string& dial, UnitSystem units) {
        if (units == UnitSystem::Metric && l_.find(dial + "_markings_de") != nullptr) {
            image(dial + "_markings_de");
        } else if (l_.find(dial + "_markings_us") != nullptr) {
            image(dial + "_markings_us");
        } else {
            image(dial + "_markings");
        }
    }

    // A needle about a dial's middle: as long as its part reaches above it, two pixels wide if
    // the part is, with a short tail.
    void needle(std::string_view name, const ArtRect& dial, float angle) {
        const ArtRect* r = l_.find(name);
        if (r == nullptr) {
            return;
        }
        const float length = dial.cy() - static_cast<float>(r->y);
        const Colour colour = l_.colour(name);
        const Point tip = polar(dial, angle, length);
        const Point tail = polar(dial, angle + 180.0f, length * 0.2f);
        c_.line(tail.x, tail.y, tip.x, tip.y, colour);
        if (r->w >= 2) {
            const Point side = polar(dial, angle + 90.0f, 1.0f);
            c_.line(side.x, side.y, tip.x, tip.y, colour);
        }
    }

    [[nodiscard]] static Point polar(const ArtRect& dial, float angle, float radius) {
        const float a = angle * std::numbers::pi_v<float> / 180.0f;
        return {dial.cx() + std::sin(a) * radius, dial.cy() - std::cos(a) * radius};
    }

    void text_at(float cx, float cy, std::string_view words, Colour colour) {
        c_.text_centred(cx, static_cast<int>(std::floor(cy)) - kGlyphH / 2, words, colour);
    }

    Canvas& canvas() { return c_; }
    const ArtLayout& layout() const { return l_; }
    ArtRect rect(std::string_view name) const {
        const ArtRect* r = l_.find(name);
        return r != nullptr ? *r : ArtRect{};
    }

  private:
    Canvas& c_;
    const ArtLayout& l_;
    const ArtPictures& art_;
};

void face(Painter& p, const std::string& dial, UnitSystem units) {
    p.image(dial + "_face");
    p.markings(dial, units);
}

void compass(const PanelState& s, Painter& p) {
    const ArtRect dial = p.rect("compass_face");
    const ArtRect card = p.rect("compass_card");
    p.image("compass_face");
    const float turn = -s.heading_deg; // the card turns under the mark
    const float rim = static_cast<float>(card.h) * 0.5f;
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

void dials(const PanelState& s, Painter& p) {
    const UnitSystem units = nation_units(s.nation);
    const int engines = std::clamp(s.engines, 1, 2);

    face(p, "airspeed", units);
    p.needle("airspeed_needle", p.rect("airspeed_face"), airspeed_angle(s.speed_mph, units));
    p.image("airspeed_hub");

    const ArtRect alt = p.rect("altimeter_face");
    const AltimeterAngles heights = altimeter_angles(s.height_u, units);
    face(p, "altimeter", units);
    p.needle("altimeter_needle_short", alt, heights.thousands);
    p.needle("altimeter_needle_long", alt, heights.hundreds);
    p.image("altimeter_hub");

    compass(s, p);

    // The turn needle, and the ball in its tube: centred in a coordinated turn, thrown about in
    // a stall or a spin.
    const ArtRect turn = p.rect("turnbank_face");
    face(p, "turnbank", units);
    p.needle("turnbank_needle", turn, turn_angle(s.turn_deg_s));
    p.image("turnbank_hub");
    p.image("turnbank_tube");
    float ball = 0.0f;
    if (s.going_down) {
        ball = s.turn_deg_s < 0.0f ? 1.0f : -1.0f;
    } else if (s.stall) {
        ball = std::sin(static_cast<float>(s.tick) * 0.25f);
    }
    const int run = (p.rect("turnbank_tube").w - p.rect("turnbank_ball").w) / 2;
    p.image("turnbank_ball", static_cast<int>(std::lround(ball * static_cast<float>(run))));

    face(p, "climb", units);
    p.needle("climb_needle", p.rect("climb_face"), climb_angle(s.vz_u_s, units));
    p.image("climb_hub");

    face(p, "pitch", units);
    if (s.assisted) {
        p.image("pitch_assist_zone");
    }
    p.needle("pitch_needle", p.rect("pitch_face"), pitch_gauge_angle(s.pitch_deg));
    p.image("pitch_hub");

    const ArtRect tach = p.rect("tach_face");
    face(p, "tach", units);
    for (int e = engines - 1; e >= 0; --e) {
        const auto i = static_cast<std::size_t>(e);
        p.needle(e == 0 ? "tach_needle" : "tach_needle_2", tach,
                 rpm_angle(engine_rpm(s.throttle, s.engine_running[i])));
    }
    p.image("tach_hub");

    face(p, "fuel", units);
    p.needle("fuel_needle", p.rect("fuel_face"), gauge_angle(s.fuel));
    p.image("fuel_hub");

    // Oil pressure falls with the engine's damage, and flutters when it's critical.
    const ArtRect oil = p.rect("oil_face");
    face(p, "oil", units);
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
}

// The targeting gauge: a vertical line for the turn, a level one for the pitch, both on the
// centre ring when lined up; the range under them.
void target(const PanelState& s, Painter& p) {
    const ArtRect dial = p.rect("target_face");
    p.image("target_face");
    p.image("target_ring");
    if (!s.targeting) {
        // The words above and below the ring, no needles.
        const ArtRect ring = p.rect("target_ring");
        const auto centred = [&](const char* words, int top) {
            p.canvas().text(static_cast<int>(dial.cx()) - text_width(words) / 2, top, words, kInk);
        };
        centred("TARGETING", ring.y - kGlyphH - 2);
        centred("OFF", ring.y + ring.h + 2);
        return;
    }
    // The needles travel three quarters of the way out; with no enemy they park there.
    const float reach = static_cast<float>(dial.w) * 0.5f - 4.0f;
    const float travel = reach * 0.75f;
    const float x = s.locked ? aim_needle(s.aim_turn_deg, 45.0f) * travel : -travel;
    const float y = s.locked ? -aim_needle(s.aim_pitch_deg, 20.0f) * travel : travel;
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

// A counter per gun calibre: its label, and four drums of one digit each; more than one are
// stacked, shorter, to fit the box.
void ammunition(const PanelState& s, Painter& p) {
    const ArtRect box = p.rect("ammo_background");
    const ArtRect drum = p.rect("ammo_drum");
    const ArtRect label = p.rect("ammo_label");
    p.image("ammo_background");
    const int n = std::clamp(s.ammo_count, 0, static_cast<int>(s.ammo.size()));
    if (n == 0) {
        return;
    }
    const int apart = n == 1 ? 0 : std::min(drum.h + 1, (box.h - 2) / n);
    const int tall = n == 1 ? drum.h : apart - 1;
    const int first = drum.y + drum.h / 2 - (apart * (n - 1)) / 2 - tall / 2;
    for (int i = 0; i < n; ++i) {
        const AmmoCounter& a = s.ammo[static_cast<std::size_t>(i)];
        const int top = first + apart * i;
        const int text_y = top + (tall - kGlyphH) / 2;
        p.canvas().text(label.x + label.w - text_width(a.label), text_y, a.label,
                        p.layout().colour("ammo_label"));
        const std::string digits = std::to_string(10000 + std::clamp(a.rounds, 0, 9999)).substr(1);
        for (int place = 0; place < 4; ++place) {
            const int x = drum.x + place * (drum.w + 1);
            p.canvas().fill({x, top, drum.w, tall}, p.layout().colour("ammo_drum"));
            p.canvas().text(x + (drum.w - kGlyphW) / 2, text_y,
                            digits.substr(static_cast<std::size_t>(place), 1),
                            a.rounds > 0 ? kInk : kWarn);
        }
    }
}

// A light per bomb on the rack, in a row; the two lamp parts set where it starts and how far
// apart they are.
void bombs(const PanelState& s, Painter& p) {
    p.image("bombs_background");
    if (s.bombs_full <= 0) {
        return;
    }
    p.image("bombs_title");
    const ArtRect on = p.rect("bombs_lamp_on");
    const ArtRect off = p.rect("bombs_lamp_off");
    const int apart = off.x - on.x;
    for (int i = 0; i < std::min(s.bombs_full, 6); ++i) {
        if (i < s.bombs) {
            p.image("bombs_lamp_on", apart * i);
        } else {
            p.image("bombs_lamp_off", apart * i - apart);
        }
    }
}

void lamps(const PanelState& s, Painter& p) {
    bool engine_out = false;
    for (int e = 0; e < std::clamp(s.engines, 1, 2); ++e) {
        engine_out = engine_out || !s.engine_running[static_cast<std::size_t>(e)];
    }
    // Burning, the engine light flashes.
    const bool engine = s.engine_fire ? (s.tick / 8u) % 2u == 0u : engine_out;
    const std::array<std::pair<const char*, bool>, 6> lit = {{{"stall", s.stall},
                                                              {"engine", engine},
                                                              {"fuel", s.low_fuel},
                                                              {"edge", s.edge},
                                                              {"down", s.going_down},
                                                              {"blast", s.own_blast}}};
    for (const auto& [name, on] : lit) {
        const std::string lamp = std::string("lamp_") + name;
        p.image(lamp + "_label");
        p.image(lamp + (on ? "_on" : "_off"));
    }
}

// The plane's wireframe, each part shaded by what's left of it, the body filled; the pilot has a
// light of their own.
void damage(const PanelState& s, Painter& p) {
    const ArtRect box = p.rect("damage_background");
    p.image("damage_background");
    // About a 28 u span across the box, nose up.
    const float scale = static_cast<float>(std::min(box.w, box.h) - 8) / 28.0f;
    const auto health = [&s](Part part) { return s.health[static_cast<std::size_t>(part)]; };
    const std::vector<Block> model = plane_model(s.model);
    const std::vector<WireLine> lines = top_wireframe(model);
    // The parts that are gone (grey) or those still there.
    const auto draw_lines = [&](bool gone) {
        for (const WireLine& w : lines) {
            if (w.part != Part::Cockpit && (health(w.part) <= 0.0f) == gone) {
                p.canvas().line(box.cx() + w.x0 * scale, box.cy() - w.y0 * scale,
                                box.cx() + w.x1 * scale, box.cy() - w.y1 * scale,
                                damage_tint(health(w.part)));
            }
        }
    };
    draw_lines(true); // first, under the rest
    for (const std::vector<WirePoint>& shape : body_shapes(model)) {
        std::vector<Point> outline;
        for (const WirePoint& w : shape) {
            outline.push_back({box.cx() + w.x * scale, box.cy() - w.y * scale});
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

} // namespace

const ArtRect* ArtLayout::find(std::string_view name) const noexcept {
    const auto found = parts.find(name);
    return found == parts.end() ? nullptr : &found->second;
}

Colour ArtLayout::colour(std::string_view name) const noexcept {
    const auto found = colours.find(name);
    return found == colours.end() ? kInk : found->second;
}

bool parse_art_layout(std::string_view text, ArtLayout& layout, std::string& errors) {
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
    for (const char* needed : kNeeded) {
        if (layout.find(needed) == nullptr) {
            errors += std::string("layout has no ") + needed + "\n";
        }
    }
    return errors.size() == errors_before;
}

void paint_panel(Canvas& c, const ArtLayout& layout, const ArtPictures& art, const PanelState& s) {
    c.clear(layout.fill);
    Painter p(c, layout, art);
    p.image("panel_background");
    p.image("message_background");
    const ArtRect strip = p.rect("message_background");
    p.text_at(strip.cx(), strip.cy(), s.message,
              s.tone == Tone::Warning  ? kWarn
              : s.tone == Tone::Notice ? kAccent
                                       : kInk);
    lamps(s, p);
    bombs(s, p);
    ammunition(s, p);
    dials(s, p);
    target(s, p);
    damage(s, p);
}

} // namespace wof
