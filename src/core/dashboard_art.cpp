#include "core/dashboard_art.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>

#include "core/fighter.hpp"
#include "core/hash.hpp"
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

    // The gauge the next needles belong to: cracked, they jitter or cut out; shot down, they
    // hang at `slump_deg`, twitching.
    void use(const PanelState& s, Gauge g, float slump_deg = 180.0f) {
        const auto i = static_cast<std::size_t>(g);
        fault_ = s.fault[i];
        slump_.reset();
        if (s.wrecked) {
            const auto spell = static_cast<int>(s.shake / 6u);
            const auto twitch =
                static_cast<float>(hash2(0, static_cast<int>(i), spell, 4) % 7u) - 3.0f;
            fault_ = {};
            slump_ = slump_deg + twitch;
        }
    }
    void done() {
        fault_ = {};
        slump_.reset();
    }
    [[nodiscard]] const GaugeFault& fault() const noexcept { return fault_; }

    // A needle about a dial's middle: as long as its part reaches above it, two pixels wide if
    // the part is, with a short tail.
    void needle(std::string_view name, const ArtRect& dial, float angle) {
        const ArtRect* r = l_.find(name);
        if (r == nullptr || fault_.blank) {
            return;
        }
        if (slump_) {
            angle = *slump_;
            *slump_ -= 65.0f; // a second needle hangs apart from the first
        } else {
            angle += fault_.jitter_deg;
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

    // A picture centred at (cx, cy), leaving alone any pixel inside the `keep` rectangles.
    void stamp(std::string_view name, int cx, int cy, const std::vector<ArtRect>& keep = {}) {
        const auto found = art_.find(name);
        if (found == art_.end()) {
            return;
        }
        const Picture& p = found->second;
        for (int row = 0; row < p.h; ++row) {
            for (int col = 0; col < p.w; ++col) {
                const int x = cx - p.w / 2 + col;
                const int y = cy - p.h / 2 + row;
                const bool kept = std::any_of(keep.begin(), keep.end(), [x, y](const ArtRect& r) {
                    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
                });
                const Colour c =
                    p.pixels[static_cast<std::size_t>(row) * static_cast<std::size_t>(p.w) +
                             static_cast<std::size_t>(col)];
                if (!kept && (c >> 24u) != 0u) {
                    c_.set(x, y, c);
                }
            }
        }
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
    GaugeFault fault_;
    std::optional<float> slump_;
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
    // The card turns under the mark.
    const float turn = -(s.heading_deg + fault.jitter_deg);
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
    p.use(s, Gauge::Airspeed, 163.0f);
    p.needle("airspeed_needle", p.rect("airspeed_face"), airspeed_angle(s.speed_mph, units));
    p.image("airspeed_hub");

    const ArtRect alt = p.rect("altimeter_face");
    const AltimeterAngles heights = altimeter_angles(s.height_u, units);
    face(p, "altimeter", units);
    p.use(s, Gauge::Altimeter, 205.0f);
    p.needle("altimeter_needle_short", alt, heights.thousands);
    p.needle("altimeter_needle_long", alt, heights.hundreds);
    p.image("altimeter_hub");

    compass(s, p);

    // The turn needle, and the ball in its tube: centred in a coordinated turn, thrown about in
    // a stall or a spin.
    const ArtRect turn = p.rect("turnbank_face");
    face(p, "turnbank", units);
    p.use(s, Gauge::TurnBank, 160.0f);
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
    p.use(s, Gauge::Climb, 196.0f);
    p.needle("climb_needle", p.rect("climb_face"), climb_angle(s.vz_u_s, units));
    p.image("climb_hub");

    face(p, "pitch", units);
    p.use(s, Gauge::Pitch, 150.0f);
    if (s.assisted) {
        p.image("pitch_assist_zone");
    }
    p.needle("pitch_needle", p.rect("pitch_face"), pitch_gauge_angle(s.pitch_deg));
    p.image("pitch_hub");

    const ArtRect tach = p.rect("tach_face");
    face(p, "tach", units);
    p.use(s, Gauge::Tach, 215.0f);
    for (int e = engines - 1; e >= 0; --e) {
        const auto i = static_cast<std::size_t>(e);
        p.needle(e == 0 ? "tach_needle" : "tach_needle_2", tach,
                 rpm_angle(engine_rpm(s.throttle, s.engine_running[i])));
    }
    p.image("tach_hub");

    face(p, "fuel", units);
    p.use(s, Gauge::Fuel, 170.0f);
    p.needle("fuel_needle", p.rect("fuel_face"), gauge_angle(s.fuel));
    p.image("fuel_hub");

    // Oil pressure falls with the engine's damage, and flutters when it's critical.
    const ArtRect oil = p.rect("oil_face");
    face(p, "oil", units);
    p.use(s, Gauge::Oil, 188.0f);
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
            if (s.fault[static_cast<std::size_t>(Gauge::Ammo)].blank) {
                continue;
            }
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
    if (s.fault[static_cast<std::size_t>(Gauge::Bombs)].blank) {
        return;
    }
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
        if (s.wrecked) {
            p.image(lamp + "_off");
            const ArtRect at = p.rect(lamp + "_off");
            p.stamp("lamp_broken", at.x + at.w / 2, at.y + at.h / 2);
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
    if (s.runway_closed_s > 0.0f || s.wrecked) {
        const float share = s.runway_full_s > 0.0f ? s.runway_closed_s / s.runway_full_s : 0.0f;
        p.needle("runway_needle", dial, 360.0f * std::min(1.0f, share));
    }
    p.done();
    p.image("runway_hub");
    const char* lamp = s.runway_closed_s <= 0.0f ? "runway_lamp_green"
                       : s.sos_used              ? "runway_lamp_red"
                                                 : "runway_lamp_yellow";
    p.image(lamp);
    if (s.wrecked) {
        const ArtRect at = p.rect(lamp);
        p.stamp("lamp_broken", at.x + at.w / 2, at.y + at.h / 2);
    }
}

// The plane's wireframe, each part shaded by what's left of it, the body filled; the pilot has a
// light of their own.
void damage(const PanelState& s, Painter& p) {
    const ArtRect box = p.rect("damage_background");
    p.image("damage_background");
    const auto health = [&s](Part part) { return s.health[static_cast<std::size_t>(part)]; };
    const std::vector<Block> model = plane_model(s.model);
    // About a 28 u span across the box, nose up; a much bigger plane is shrunk to fit.
    float reach = 0.0f;
    for (const Block& b : model) {
        for (const Vec3& c : b.corners) {
            reach = std::max({reach, std::abs(c.x), std::abs(c.y)});
        }
    }
    const float across = reach > 16.0f ? reach * 2.4f : 28.0f;
    const float scale = static_cast<float>(std::min(box.w, box.h) - 8) / across;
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

// Each gauge's place on the panel, by Gauge.
constexpr std::array<const char*, kGauges> kGaugeParts = {
    "airspeed_face", "altimeter_face",  "compass_face",     "turnbank_face", "climb_face",
    "pitch_face",    "target_face",     "tach_face",        "fuel_face",     "oil_face",
    "clock_face",    "ammo_background", "bombs_background", "runway_face"};

// A gauge's crack: by its dial's size, or the box one.
void crack(Painter& p, Gauge g, int variant) {
    const ArtRect r = p.rect(kGaugeParts[static_cast<std::size_t>(g)]);
    if (r.w <= 0) {
        return;
    }
    const std::string letter(1, static_cast<char>('a' + variant % kCrackVariants));
    std::string name = "crack_box_" + letter;
    if (g != Gauge::Ammo && g != Gauge::Bombs) {
        const int size = r.w >= 48 ? 48 : r.w >= 38 ? 38 : r.w >= 30 ? 30 : r.w >= 24 ? 24 : 16;
        name = "crack_" + std::to_string(size) + "_" + letter;
    }
    p.stamp(name, r.x + r.w / 2, r.y + r.h / 2);
}

[[nodiscard]] std::string panel_picture(bool tear, int variant) {
    return std::string(tear ? "tear_" : "hole_") + static_cast<char>('a' + variant % 3);
}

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
                crack(p, static_cast<Gauge>(i), cracked - 1);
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
        crack(p, static_cast<Gauge>(i), (i * 3 + 2) % kCrackVariants);
    }
    const ArtRect diagram = p.rect("damage_background");
    p.stamp("crack_diagram", diagram.x + diagram.w / 2, diagram.y + diagram.h / 2);
    // The message strip cracks near its ends, so its words still read.
    const ArtRect strip = p.rect("message_background");
    for (const int at : {50, 354}) {
        p.stamp("strip_crack", strip.x + at, strip.y + strip.h / 2);
    }
}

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

} // namespace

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
    for (const char* one : {"crack_diagram", "lamp_broken", "strip_crack", "canopy_big",
                            "canopy_mid", "canopy_small"}) {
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
    const Colour said = s.tone == Tone::Warning ? kWarn : s.tone == Tone::Notice ? kAccent : kInk;
    if (s.wrecked) {
        broken_words(c, strip, s.message, said, s.shake);
    } else {
        p.text_at(strip.cx(), strip.cy(), s.message, said);
    }
    lamps(s, p);
    bombs(s, p);
    ammunition(s, p);
    dials(s, p);
    target(s, p);
    runway(s, p);
    damage(s, p);
    wear(s, p);
}

} // namespace wof
