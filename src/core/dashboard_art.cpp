#include "core/dashboard_art.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/fighter.hpp"
#include "core/text.hpp"
#include "core/wireframe.hpp"

namespace wof {
namespace {

constexpr Colour kInk = rgb(230, 226, 204);
constexpr Colour kAccent = rgb(240, 188, 60);
constexpr Colour kWarn = rgb(232, 60, 44);

// Every part the panel can't do without (a few are optional: see below).
constexpr std::array kNeeded = {
    "panel_background",
    "airspeed_face",
    "airspeed_markings_us",
    "airspeed_needle",
    "airspeed_hub",
    "altimeter_face",
    "altimeter_markings_us",
    "altimeter_needle_long",
    "altimeter_needle_short",
    "altimeter_hub",
    "compass_face",
    "compass_card",
    "compass_lubber",
    "turnbank_face",
    "turnbank_tube",
    "turnbank_ball",
    "turnbank_needle",
    "climb_face",
    "climb_markings_us",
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
    "ammo_digits_0_to_9",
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
};

// Draws the parts of one panel into a list.
class Painter {
  public:
    Painter(const ArtLayout& layout, std::vector<ArtDraw>& into) : l_(layout), out_(into) {}

    // A part where the layout puts it, if it has it; the new entry, or nullptr.
    ArtDraw* image(std::string_view name) {
        const ArtRect* r = l_.find(name);
        if (r == nullptr) {
            return nullptr;
        }
        ArtDraw d;
        d.part = std::string(name);
        d.x = r->x;
        d.y = r->y;
        d.w = r->w;
        d.h = r->h;
        out_.push_back(std::move(d));
        return &out_.back();
    }

    // A part turned about a dial's middle.
    void turned(std::string_view name, const ArtRect& dial, float angle) {
        if (ArtDraw* d = image(name)) {
            d->angle_deg = angle;
            d->pivot_x = dial.cx();
            d->pivot_y = dial.cy();
        }
    }

    // A part slid from where it is.
    void slid(std::string_view name, float dx, float dy) {
        if (ArtDraw* d = image(name)) {
            d->x += dx;
            d->y += dy;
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

    // The new entry, to adjust.
    ArtDraw& text(float x, float y, std::string words, Colour colour, float scale = 4.0f,
                  bool right = false) {
        ArtDraw d;
        d.kind = ArtDraw::Kind::Text;
        d.x = x;
        d.y = y;
        d.text = std::move(words);
        d.colour = colour;
        d.scale = scale;
        d.right = right;
        out_.push_back(std::move(d));
        return out_.back();
    }

    void line(float x0, float y0, float x1, float y1, Colour colour) {
        ArtDraw d;
        d.kind = ArtDraw::Kind::Line;
        d.x = x0;
        d.y = y0;
        d.w = x1;
        d.h = y1;
        d.colour = colour;
        out_.push_back(std::move(d));
    }

    void dot(float x, float y, float radius, Colour colour) {
        ArtDraw d;
        d.kind = ArtDraw::Kind::Dot;
        d.x = x;
        d.y = y;
        d.w = radius;
        d.colour = colour;
        out_.push_back(std::move(d));
    }

  private:
    const ArtLayout& l_;
    std::vector<ArtDraw>& out_;
};

void dials(const ArtLayout& l, const PanelState& s, Painter& p) {
    const UnitSystem units = nation_units(s.nation);
    const auto dial = [&](const char* face) { return *l.find(face); };

    const ArtRect air = dial("airspeed_face");
    p.image("airspeed_face");
    p.markings("airspeed", units);
    p.turned("airspeed_needle", air, airspeed_angle(s.speed_mph, units));
    p.image("airspeed_hub");

    const ArtRect alt = dial("altimeter_face");
    const AltimeterAngles heights = altimeter_angles(s.height_u, units);
    p.image("altimeter_face");
    p.markings("altimeter", units);
    p.turned("altimeter_needle_short", alt, heights.thousands);
    p.turned("altimeter_needle_long", alt, heights.hundreds);
    p.image("altimeter_hub");

    const ArtRect compass = dial("compass_face");
    p.image("compass_face");
    p.turned("compass_card", compass, -s.heading_deg); // the card turns under the mark
    p.image("compass_lubber");

    const ArtRect turn = dial("turnbank_face");
    p.image("turnbank_face");
    p.markings("turnbank", units);
    p.image("turnbank_tube");
    float ball = 0.0f;
    if (s.going_down) {
        ball = s.turn_deg_s < 0.0f ? 1.0f : -1.0f;
    } else if (s.stall) {
        ball = std::sin(static_cast<float>(s.tick) * 0.25f);
    }
    const float run = (l.find("turnbank_tube")->w - l.find("turnbank_ball")->w) * 0.5f;
    p.slid("turnbank_ball", ball * run, 0.0f);
    p.turned("turnbank_needle", turn, turn_angle(s.turn_deg_s));
    p.image("turnbank_hub");

    const ArtRect climb = dial("climb_face");
    p.image("climb_face");
    p.markings("climb", units);
    p.turned("climb_needle", climb, climb_angle(s.vz_u_s, units));
    p.image("climb_hub");

    const ArtRect pitch = dial("pitch_face");
    p.image("pitch_face");
    p.markings("pitch", units);
    if (s.assisted) {
        p.image("pitch_assist_zone");
    }
    p.turned("pitch_needle", pitch, pitch_gauge_angle(s.pitch_deg));
    p.image("pitch_hub");

    const ArtRect tach = dial("tach_face");
    const int engines = std::clamp(s.engines, 1, 2);
    p.image("tach_face");
    p.markings("tach", units);
    for (int e = engines - 1; e >= 0; --e) {
        const auto i = static_cast<std::size_t>(e);
        p.turned(e == 0 ? "tach_needle" : "tach_needle_2", tach,
                 rpm_angle(engine_rpm(s.throttle, s.engine_running[i])));
    }
    p.image("tach_hub");

    const ArtRect fuel = dial("fuel_face");
    p.image("fuel_face");
    p.markings("fuel", units);
    p.turned("fuel_needle", fuel, gauge_angle(s.fuel));
    p.image("fuel_hub");

    // Oil pressure falls with the engine's damage, and flutters when it's critical.
    const ArtRect oil = dial("oil_face");
    p.image("oil_face");
    p.markings("oil", units);
    for (int e = engines - 1; e >= 0; --e) {
        const auto i = static_cast<std::size_t>(e);
        const float share = s.engine_running[i] ? s.engine_share[i] : 0.0f;
        float pressure = 0.7f * share;
        if (share > 0.0f && share < 0.25f) {
            pressure += 0.08f * std::sin(static_cast<float>(s.tick) * 0.5f + static_cast<float>(e));
        }
        p.turned(e == 0 ? "oil_needle" : "oil_needle_2", oil, gauge_angle(pressure));
    }
    p.image("oil_hub");

    const ArtRect clock = dial("clock_face");
    p.image("clock_face");
    p.markings("clock", units);
    p.image("clock_run_dial");
    if (const ArtRect* inner = l.find("clock_run_dial")) {
        // The small dial: the time since the run started.
        p.turned("clock_run_hand_minute", *inner, std::fmod(s.run_s / 60.0f, 60.0f) * 6.0f);
        p.turned("clock_run_hand_second", *inner, std::fmod(s.run_s, 60.0f) * 6.0f);
    }
    const float hour = static_cast<float>(s.clock_h % 12) + static_cast<float>(s.clock_m) / 60.0f;
    p.turned("clock_hand_hour", clock, hour * 30.0f);
    p.turned("clock_hand_minute", clock, static_cast<float>(s.clock_m) * 6.0f);
    p.image("clock_hub");
}

void target(const ArtLayout& l, const PanelState& s, Painter& p) {
    if (!s.targeting) {
        return; // its place stays empty
    }
    const ArtRect face = *l.find("target_face");
    p.image("target_face");
    p.image("target_ring");
    // The needles travel three quarters of the way out; with no enemy they park there.
    const float travel = (face.w * 0.5f - face.w * (16.0f / 152.0f)) * 0.75f;
    const float x = s.locked ? aim_needle(s.aim_turn_deg, 45.0f) * travel : -travel;
    const float y = s.locked ? -aim_needle(s.aim_pitch_deg, 20.0f) * travel : travel;
    p.slid("target_needle_pitch", 0.0f, y);
    p.slid("target_needle_turn", x, 0.0f);
    if (s.locked && s.lead) {
        p.image("target_lead");
    }
    const bool imperial = nation_units(s.nation) == UnitSystem::Imperial;
    if (s.locked) { // with no target the parked needles say so
        const float v = imperial ? s.target_ft : s.target_ft * kMetresPerFoot;
        std::string range =
            std::to_string(static_cast<int>(std::lround(v / 10.0f)) * 10) + (imperial ? "FT" : "M");
        p.text(face.cx(), face.cy() + face.h * 0.28f, std::move(range), kInk).plate = true;
    }
    if (s.locked && s.on_target) {
        p.image("target_hit_rim");
    }
}

// A counter per gun calibre: its label, and four drums of one digit each.
void ammunition(const ArtLayout& l, const PanelState& s, Painter& p) {
    const ArtRect box = *l.find("ammo_background");
    const ArtRect drum = *l.find("ammo_drum");
    p.image("ammo_background");
    const int n = std::clamp(s.ammo_count, 0, static_cast<int>(s.ammo.size()));
    if (n == 0) {
        return;
    }
    // One counter sits on the layout's drum; more are stacked about it, shrunk to fit the box.
    const float pitch = std::min(drum.h + 8.0f, (box.h - 4.0f) / static_cast<float>(n));
    const float k = std::min(1.0f, (pitch - 4.0f) / drum.h);
    for (int i = 0; i < n; ++i) {
        const AmmoCounter& a = s.ammo[static_cast<std::size_t>(i)];
        const float middle =
            drum.cy() + (static_cast<float>(i) - static_cast<float>(n - 1) * 0.5f) * pitch;
        const float w = drum.w * k;
        const float h = drum.h * k;
        p.text(drum.x - 12.0f, middle, a.label, kInk, 4.0f * k, true);
        const std::string digits = std::to_string(10000 + std::clamp(a.rounds, 0, 9999)).substr(1);
        for (int place = 0; place < 4; ++place) {
            const float x = drum.x + static_cast<float>(place) * (drum.w + 4.0f) * k;
            if (ArtDraw* d = p.image("ammo_drum")) {
                d->x = x;
                d->y = middle - h * 0.5f;
                d->w = w;
                d->h = h;
            }
            if (ArtDraw* d = p.image("ammo_digits_0_to_9")) {
                const float digit_h = d->h * k;
                d->src_x = static_cast<float>(digits[static_cast<std::size_t>(place)] - '0') * 0.1f;
                d->src_w = 0.1f;
                d->x = x;
                d->y = middle - digit_h * 0.5f;
                d->w = w;
                d->h = digit_h;
                d->colour = a.rounds > 0 ? rgb(255, 255, 255) : rgb(232, 90, 70);
            }
        }
    }
}

// A light per bomb on the rack, in a row after the title; the first two lamp parts set where the
// row starts and how far apart they are.
void bombs(const ArtLayout& l, const PanelState& s, Painter& p) {
    p.image("bombs_background");
    if (s.bombs_full <= 0) {
        return;
    }
    p.image("bombs_title");
    const ArtRect on = *l.find("bombs_lamp_on");
    const ArtRect off = *l.find("bombs_lamp_off");
    const float apart = off.cx() - on.cx();
    for (int i = 0; i < std::min(s.bombs_full, 6); ++i) {
        const bool lit = i < s.bombs;
        const ArtRect& art = lit ? on : off;
        if (ArtDraw* d = p.image(lit ? "bombs_lamp_on" : "bombs_lamp_off")) {
            d->x = on.cx() + apart * static_cast<float>(i) - art.w * 0.5f;
        }
    }
}

void lamps(const PanelState& s, Painter& p) {
    bool engine_out = false;
    for (int e = 0; e < std::clamp(s.engines, 1, 2); ++e) {
        engine_out = engine_out || !s.engine_running[static_cast<std::size_t>(e)];
    }
    const std::array<std::pair<const char*, bool>, 6> lit = {{{"stall", s.stall},
                                                              {"engine", engine_out},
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

void damage(const ArtLayout& l, const PanelState& s, Painter& p) {
    const ArtRect box = *l.find("damage_background");
    p.image("damage_background");
    // About a 28 u span across the box, nose up.
    const float scale = (std::min(box.w, box.h) - 32.0f) / 28.0f;
    float cockpit = 0.0f;
    int cockpit_n = 0;
    for (const WireLine& w : top_wireframe(plane_model(s.model))) {
        const Stage stage = s.stages[static_cast<std::size_t>(w.part)];
        if (w.part == Part::Cockpit) {
            cockpit += w.y0; // the pilot is a mark of its own
            ++cockpit_n;
            continue;
        }
        if (stage != Stage::Destroyed) {
            p.line(box.cx() + w.x0 * scale, box.cy() - w.y0 * scale, box.cx() + w.x1 * scale,
                   box.cy() - w.y1 * scale, stage_tint(stage));
        }
    }
    if (cockpit_n > 0) {
        p.dot(box.cx(), box.cy() - cockpit / static_cast<float>(cockpit_n) * scale,
              std::max(6.0f, scale * 0.9f),
              stage_tint(s.stages[static_cast<std::size_t>(Part::Cockpit)]));
    }
}

} // namespace

const ArtRect* ArtLayout::find(std::string_view name) const noexcept {
    const auto found = parts.find(name);
    return found == parts.end() ? nullptr : &found->second;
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
        const int wanted = name == "canvas" ? 2 : name == "fill" ? 3 : 4;
        std::array<float, 4> v{};
        bool ok = true;
        for (int i = 0; i < wanted; ++i) {
            ok = parse_float(std::string(word()), v[static_cast<std::size_t>(i)]) && ok;
        }
        if (!ok || !row.empty()) {
            report_line(errors, line, "bad layout line for " + std::string(name));
            continue;
        }
        if (name == "canvas") {
            layout.width = v[0];
            layout.height = v[1];
        } else if (name == "fill") {
            layout.fill =
                rgb(static_cast<int>(v[0]), static_cast<int>(v[1]), static_cast<int>(v[2]));
        } else {
            layout.parts[std::string(name)] = {v[0], v[1], v[2], v[3]};
        }
    }
    for (const char* needed : kNeeded) {
        if (layout.find(needed) == nullptr) {
            errors += std::string("layout has no ") + needed + "\n";
        }
    }
    return errors.size() == errors_before;
}

std::vector<ArtDraw> panel_art(const ArtLayout& layout, const PanelState& s) {
    std::vector<ArtDraw> out;
    for (const char* needed : kNeeded) {
        if (layout.find(needed) == nullptr) {
            return out; // not a panel
        }
    }
    out.reserve(200);
    Painter p(layout, out);
    p.image("panel_background");
    damage(layout, s, p);

    const ArtRect strip = *layout.find("message_background");
    p.image("message_background");
    p.text(strip.cx(), strip.cy(), s.message,
           s.tone == Tone::Warning  ? kWarn
           : s.tone == Tone::Notice ? kAccent
                                    : kInk);
    lamps(s, p);
    bombs(layout, s, p);
    ammunition(layout, s, p);
    dials(layout, s, p);
    target(layout, s, p);
    return out;
}

std::array<ArtPoint, 4> art_corners(const ArtDraw& d) noexcept {
    std::array<ArtPoint, 4> corners{
        {{d.x, d.y}, {d.x + d.w, d.y}, {d.x + d.w, d.y + d.h}, {d.x, d.y + d.h}}};
    if (d.angle_deg == 0.0f) {
        return corners;
    }
    const float angle = d.angle_deg * std::numbers::pi_v<float> / 180.0f;
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    for (ArtPoint& p : corners) {
        const float x = p.x - d.pivot_x;
        const float y = p.y - d.pivot_y; // down the screen, so this turn is clockwise
        p = {d.pivot_x + x * c - y * s, d.pivot_y + x * s + y * c};
    }
    return corners;
}

float art_scale(PanelSize size) noexcept {
    return static_cast<float>(panel_height(size)) /
           static_cast<float>(panel_height(PanelSize::Medium));
}

} // namespace wof
