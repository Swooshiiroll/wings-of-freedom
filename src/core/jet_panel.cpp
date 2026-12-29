// The jet's glass cockpit (design/jet_panel.md), in the pre-war panel's materials. The screen
// frames and everything that never changes are art (assets/dashboard_jet); the readings are drawn
// here into those frames. Cockpit damage cracks screens and makes them glitch.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

#include "core/mp_screens.hpp"
#include "core/panel_painter.hpp"
#include "core/units.hpp"

namespace wof {
namespace {

constexpr Colour kDimInk = rgb(128, 124, 104);
constexpr Colour kGood = rgb(110, 220, 90);
constexpr Colour kBrass = rgb(152, 139, 97);
constexpr Colour kSky = rgb(92, 118, 140);
constexpr Colour kEarth = rgb(122, 90, 62);

// The XF-77 Starling's panel (design/starling_panel.md): dark gunmetal, steel bezels and amber/red
// CRTs. Its instruments are the jet's kind (a glass panel), read through round dials and a round
// radar, with the L-7 laser's four charge cells.
constexpr Colour kStarSteel = rgb(72, 80, 90);
constexpr Colour kStarSteelLight = rgb(150, 160, 172);
constexpr Colour kStarSteelDark = rgb(36, 40, 46);
constexpr Colour kStarCrt = rgb(8, 10, 12);
constexpr Colour kStarDim = rgb(166, 136, 86);
constexpr Colour kStarGrid = rgb(92, 68, 34);
constexpr Colour kStarOrange = rgb(255, 100, 44);
constexpr Colour kStarSky = rgb(44, 72, 100);
constexpr Colour kStarEarth = rgb(104, 68, 46);

constexpr float kRad = std::numbers::pi_v<float> / 180.0f;

// The screens, and the frame each gauge's crack lands on, by Gauge ("" : not on this panel).
constexpr std::array<const char*, kGauges> kScreenOf = {"speed_face",
                                                        "alt_face",
                                                        "heading_face",
                                                        "horizon_face",
                                                        "alt_face",
                                                        "horizon_face",
                                                        "target_face",
                                                        "engine_face",
                                                        "engine_face",
                                                        "engine_face",
                                                        "clocks_face",
                                                        "engine_face",
                                                        "",
                                                        "clocks_face",
                                                        "radar_face"};
constexpr std::array<const char*, 8> kScreens = {"engine_face",  "radar_face",  "heading_face",
                                                 "speed_face",   "target_face", "alt_face",
                                                 "horizon_face", "clocks_face"};

// How a screen is upset: the first jitter among its gauges, and whether it has cut out.
[[nodiscard]] GaugeFault screen_fault(const PanelState& s, std::string_view screen) {
    GaugeFault out;
    for (int g = 0; g < kGauges; ++g) {
        if (screen != kScreenOf[static_cast<std::size_t>(g)]) {
            continue;
        }
        const GaugeFault& f = s.fault[static_cast<std::size_t>(g)];
        out.blank = out.blank || f.blank;
        if (out.jitter_deg == 0.0f) {
            out.jitter_deg = f.jitter_deg;
        }
    }
    return out;
}

[[nodiscard]] float jitter_of(const PanelState& s, Gauge g) noexcept {
    return s.fault[static_cast<std::size_t>(g)].jitter_deg;
}

// Shot down, a reading is scrambled: thrown by up to `most` either way.
[[nodiscard]] float scrambled(const PanelState& s, int salt, float most) noexcept {
    if (!s.wrecked) {
        return 0.0f;
    }
    const std::uint64_t h = hash2(0, static_cast<int>(s.shake / 8u), salt, 21);
    return (static_cast<float>(h % 2001u) / 1000.0f - 1.0f) * most;
}

[[nodiscard]] std::string two(int v) {
    return (v < 10 ? "0" : "") + std::to_string(v);
}

void cautions(const PanelState& s, Painter& p, int top = 5) {
    const ArtRect r = p.rect("caution_face");
    const std::vector<Caution> list = cautions_of(s);
    const int rows = std::max(0, (r.h - top) / 8);
    for (int i = 0; i < std::min(rows, static_cast<int>(list.size())); ++i) {
        const Caution& c = list[static_cast<std::size_t>(i)];
        p.canvas().text(r.x + 5, r.y + top + 8 * i, c.text,
                        c.tone == Tone::Warning ? kWarn : kAccent);
    }
}

// A share (0..1) as the bars show it at power-on: `swing` of the way up from empty, and never past
// full, however far the swing overshoots.
[[nodiscard]] float rising(float share, float swing) noexcept {
    return std::clamp(share * swing, 0.0f, 1.0f);
}

// Per engine a thrust bar and a health bar, then fuel and the gun's rounds on drums. At power-on
// the bars and their figures rise from empty; their colours are the real readings'.
void engines(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("engine_face");
    Canvas& c = p.canvas();
    const int top = r.y + 10;
    constexpr int kTall = 21;
    for (int e = 0; e < std::clamp(s.engines, 1, 2); ++e) {
        const auto i = static_cast<std::size_t>(e);
        const int x = r.x + 7 + e * 20;
        const float thrust =
            rising(s.engine_running[i] ? std::clamp(s.throttle, 0.0f, 1.0f) : 0.0f, s.swing);
        const int t = static_cast<int>(std::lround(thrust * static_cast<float>(kTall - 2)));
        c.fill({x + 2, top + kTall - 1 - t, 3, t}, kInk);
        const float h = std::clamp(s.engine_share[i], 0.0f, 1.0f);
        const Colour hc = h > 0.66f ? kGood : h > 0.33f ? kAccent : kWarn;
        const int hh =
            static_cast<int>(std::lround(rising(h, s.swing) * static_cast<float>(kTall - 2)));
        c.fill({x + 8, top + kTall - 1 - hh, 2, hh}, hc);
        const int pct = static_cast<int>(std::lround(thrust * 100.0f));
        c.text_centred(static_cast<float>(x) + 5.5f, top + kTall + 2, std::to_string(pct),
                       h <= 0.0f ? kWarn : kInk);
    }
    const float fuel = std::clamp(s.fuel, 0.0f, 1.0f);
    const float shown = rising(fuel, s.swing);
    const std::string pct = std::to_string(static_cast<int>(std::lround(shown * 100.0f)));
    c.text(r.x + r.w - 4 - text_width(pct), r.y + 40, pct, kInk);
    c.fill(
        {r.x + 4, r.y + 47, static_cast<int>(std::lround(shown * static_cast<float>(r.w - 8))), 3},
        fuel < kLowFuelShare ? kWarn : kAccent);
    if (s.ammo_count > 0) {
        const AmmoCounter& a = s.ammo[0];
        c.text(r.x + 3, r.y + 56, a.label, kInk);
        const std::string digits = std::to_string(1000 + std::clamp(a.rounds, 0, 999)).substr(1);
        for (int place = 0; place < 3; ++place) {
            const int x = r.x + r.w - 21 + place * 6;
            c.fill({x, r.y + 54, 5, 9}, kDark);
            c.text(x + 1, r.y + 56, digits.substr(static_cast<std::size_t>(place), 1),
                   a.rounds > 0 ? kInk : kWarn);
        }
    }
}

void dashed(Canvas& c, float x0, float y0, float x1, float y1, Colour colour) {
    const float len = std::hypot(x1 - x0, y1 - y0);
    for (int i = 0; i <= static_cast<int>(len); ++i) {
        if (i % 5 < 3) {
            const float t = len > 0.0f ? static_cast<float>(i) / len : 0.0f;
            c.set(static_cast<int>(std::floor(x0 + (x1 - x0) * t)),
                  static_cast<int>(std::floor(y0 + (y1 - y0) * t)), colour);
        }
    }
}

// The square north-up map: the sweep, the area's edges, home, your escort and the enemy, and you.
void radar(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("radar_face");
    Canvas& c = p.canvas();
    const ArtRect m{r.x + 2, r.y + 2, r.w - 4, r.h - 4};
    const float cx = m.cx();
    const float cy = m.cy();
    const float half = static_cast<float>(std::min(m.w, m.h)) * 0.5f - 1.0f;

    // The sweep, once round in four seconds, running out to the square's sides.
    const std::uint32_t clock = s.wrecked ? s.shake : s.tick;
    const float at = static_cast<float>(clock % 240u) * 1.5f;
    for (int k = 0; k < 10; ++k) {
        const float a = (at - static_cast<float>(k) * 3.0f) * kRad;
        const float dx = std::sin(a);
        const float dy = -std::cos(a);
        const float len = half / std::max(std::abs(dx), std::abs(dy));
        c.line(cx, cy, cx + dx * len, cy + dy * len, rgb(110, 220, 90, 130 - k * 12));
    }

    // The battle area's edges, where they're within reach.
    const RadarPicture& seen = s.radar;
    const auto sx = [&](float x) { return cx + std::clamp(x, -1.0f, 1.0f) * half; };
    const auto sy = [&](float y) { return cy - std::clamp(y, -1.0f, 1.0f) * half; };
    for (const float x : {seen.west, seen.east}) {
        if (std::abs(x) <= 1.0f) {
            dashed(c, sx(x), sy(seen.north), sx(x), sy(seen.south), kAccent);
        }
    }
    for (const float y : {seen.south, seen.north}) {
        if (std::abs(y) <= 1.0f) {
            dashed(c, sx(seen.west), sy(y), sx(seen.east), sy(y), kAccent);
        }
    }

    // Home, your runway: south, on the area's edge, or pointed to from the scope's foot.
    const int hx = static_cast<int>(cx);
    const int hy = static_cast<int>(cy - std::clamp(seen.south, -0.8f, 0.8f) * half);
    c.set(hx, hy - 3, kInk);
    c.fill({hx - 1, hy - 2, 3, 1}, kInk);
    c.fill({hx - 2, hy - 1, 5, 1}, kInk);
    c.fill({hx - 3, hy, 7, 1}, kInk);
    c.fill({hx - 2, hy + 1, 5, 3}, kInk);
    c.fill({hx, hy + 2, 1, 2}, kDark);

    // You, pointing your heading.
    const float h = s.heading_deg * kRad;
    const auto point = [&](float ahead, float side) {
        return Point{cx + std::sin(h) * ahead + std::cos(h) * side,
                     cy - std::cos(h) * ahead + std::sin(h) * side};
    };
    const Point from = point(4.0f, 0.0f);
    const Point to = point(11.0f, 0.0f);
    c.line(from.x, from.y, to.x, to.y, kDimInk);
    c.polygon({point(6.0f, 0.0f), point(-4.0f, 4.0f), point(-2.0f, 0.0f), point(-4.0f, -4.0f)},
              kInk);

    // The planes, over your own so one on top of you still shows, a symbol's width inside the
    // frame.
    const auto inside = [](float v, int lo, int size) {
        return std::clamp(static_cast<int>(std::floor(v)), lo + 4, lo + size - 5);
    };
    for (const Blip& b : seen.blips) {
        const int x = inside(cx + b.x * half, m.x, m.w);
        const int y = inside(cy - b.y * half, m.y, m.h);
        if (b.kind == BlipKind::Escort || b.kind == BlipKind::Teammate) {
            c.fill({x - 1, y - 1, 3, 3},
                   b.kind == BlipKind::Escort ? kEscortArrow : kTeammateArrow);
            continue;
        }
        if (b.kind == BlipKind::Bomber) {
            c.fill({x - 3, y - 1, 7, 3}, kWarn);
            c.fill({x - 1, y - 2, 3, 5}, kWarn);
        } else {
            c.fill({x - 1, y - 1, 3, 3}, kWarn);
        }
        if (b.locked) {
            c.frame({x - 4, y - 4, 9, 9}, kInk);
        }
        // Higher, lower or level, beside it.
        const int mx = x + (b.locked ? 6 : 4);
        if (b.height > 0) {
            c.set(mx + 1, y - 1, kInk);
            c.set(mx, y, kInk);
            c.set(mx + 2, y, kInk);
        } else if (b.height < 0) {
            c.set(mx, y, kInk);
            c.set(mx + 2, y, kInk);
            c.set(mx + 1, y + 1, kInk);
        } else {
            c.fill({mx, y - 1, 3, 1}, kInk);
            c.fill({mx, y + 1, 3, 1}, kInk);
        }
    }

    // The range, on its own dark patch so an edge line never runs through it.
    const std::string range = std::to_string(static_cast<int>(std::lround(seen.miles))) + " MI";
    c.fill({m.x + 1, m.y + 1, text_width(range) + 2, kGlyphH + 2}, kDark);
    c.text(m.x + 2, m.y + 2, range, kDimInk);
}

void heading_tape(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("heading_face");
    Canvas& c = p.canvas();
    float heading = s.heading_deg + jitter_of(s, Gauge::Compass) + scrambled(s, 1, 90.0f);
    heading = std::fmod(std::fmod(heading, 360.0f) + 360.0f, 360.0f);
    for (int d = -90; d < 450; d += 10) {
        const float x = r.cx() + (static_cast<float>(d) - heading) * 1.45f;
        if (x < static_cast<float>(r.x) + 5.0f || x > static_cast<float>(r.x + r.w) - 5.0f) {
            continue;
        }
        const int deg = (d + 360) % 360;
        if (deg % 30 == 0) {
            const std::string t = deg == 0     ? "N"
                                  : deg == 90  ? "E"
                                  : deg == 180 ? "S"
                                  : deg == 270 ? "W"
                                               : std::to_string(1000 + deg).substr(1);
            c.text_centred(x, r.y + 3, t, deg == 0 ? kAccent : deg % 90 == 0 ? kInk : kDimInk);
        } else {
            c.fill({static_cast<int>(x), r.y + 4, 1, 3}, kDimInk);
        }
    }
    const int deg = static_cast<int>(std::lround(heading)) % 360;
    const int x = static_cast<int>(r.cx()) - 9;
    c.fill({x, r.y, 18, r.h}, kBrass);
    c.fill({x + 1, r.y + 1, 16, r.h - 2}, kDark);
    c.text(x + 4, r.y + 3, std::to_string(1000 + deg).substr(1), kInk);
}

// A tape: ticks and numbers sliding past a boxed value in the middle.
struct Tape {
    float value = 0.0f;
    float per_px = 1.0f; // pixels per unit
    int tick = 1;        // a tick this often
    int major = 1;       // and a longer, numbered one this often
    int top = 0;         // the most the tape shows
};

// At power-on the speed and the height run up from 0 (PanelState::swing), tape, box and figures
// alike, past the reading as the needles overshoot it.
void speed_tape(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("speed_face");
    Canvas& c = p.canvas();
    const float knots =
        std::max(0.0f, knots_of(s.speed_mph) + jitter_of(s, Gauge::Airspeed) * 2.0f +
                           scrambled(s, 2, 200.0f)) *
        s.swing;
    const Tape tape{knots, 0.26f, 25, 50, 2000}; // 13 px a number: one always shows
    const int mid = r.y + 24;
    for (int v = 0; v <= tape.top; v += tape.tick) {
        const int y =
            mid - static_cast<int>(std::lround((static_cast<float>(v) - tape.value) * tape.per_px));
        if (y < r.y + 11 || y > r.y + r.h - 14) {
            continue;
        }
        const bool major = v % tape.major == 0;
        c.fill({r.x + r.w - (major ? 8 : 6), y, major ? 5 : 3, 1}, major ? kInk : kDimInk);
        if (major && std::abs(y - mid) > 6) {
            c.text(r.x + 5, y - 2, std::to_string(v), kInk);
        }
    }
    const std::string now = std::to_string(static_cast<int>(std::lround(knots)));
    const int w = std::max(19, text_width(now) + 6);
    c.fill({r.x + 3, mid - 5, w, 11}, kBrass);
    c.fill({r.x + 4, mid - 4, w - 2, 9}, kDark);
    c.text(r.x + 3 + (w - text_width(now)) / 2, mid - 2, now, kAccent);
    const float feet = s.height_u * kFeetPerU;
    const int hundredths = static_cast<int>(std::lround(mach_of(knots / 0.868976f, feet) * 100.0f));
    const std::string mach =
        (hundredths >= 100 ? std::to_string(hundredths / 100) : std::string()) + "." +
        two(hundredths % 100);
    c.text(r.x + 11, r.y + r.h - 9, mach, kInk);
}

void alt_tape(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("alt_face");
    Canvas& c = p.canvas();
    const float feet =
        std::max(0.0f, s.height_u * kFeetPerU + jitter_of(s, Gauge::Altimeter) * 40.0f +
                           scrambled(s, 3, 3000.0f)) *
        s.swing;
    const Tape tape{feet, 0.013f, 500, 1000, 70000}; // 13 px a number, likewise
    const int mid = r.y + 24;
    for (int v = 0; v <= tape.top; v += tape.tick) {
        const int y =
            mid - static_cast<int>(std::lround((static_cast<float>(v) - tape.value) * tape.per_px));
        if (y < r.y + 11 || y > r.y + r.h - 14) {
            continue;
        }
        const bool major = v % tape.major == 0;
        c.fill({r.x + 3, y, major ? 5 : 3, 1}, major ? kInk : kDimInk);
        if (major && std::abs(y - mid) > 6) {
            const std::string t = std::to_string(v / 1000) + "K";
            c.text(r.x + r.w - 4 - text_width(t), y - 2, t, kInk);
        }
    }
    const std::string now = std::to_string(static_cast<int>(std::lround(feet / 10.0f)) * 10);
    const int w = text_width(now) + 6;
    c.fill({r.x + r.w - 3 - w, mid - 5, w, 11}, kBrass);
    c.fill({r.x + r.w - 2 - w, mid - 4, w - 2, 9}, kDark);
    c.text(r.x + r.w - w, mid - 2, now, kAccent);
    // Climb or dive, in thousands of feet a minute (from 0 at power-on, as the pre-war needle).
    const int tenths = static_cast<int>(std::lround(
        (s.vz_u_s * kFeetPerU * 60.0f + jitter_of(s, Gauge::Climb) * 200.0f) * s.swing / 100.0f));
    const int size = std::abs(tenths);
    std::string climb = tenths < 0 ? "-" : "+";
    climb += std::to_string(size / 10);
    if (size < 100) {
        climb += "." + std::to_string(size % 10);
    }
    climb += "K";
    c.text(r.x + r.w - 4 - text_width(climb), r.y + r.h - 9, climb, kInk);
}

// The targeting aid, as the pre-war dial: a line for the turn and one for the climb.
void targeting(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("target_face");
    Canvas& c = p.canvas();
    const float cx = r.cx();
    const float cy = r.cy();
    if (!s.targeting) {
        c.text_centred(cx, static_cast<int>(cy) - 14, "LEAD", kInk);
        c.text_centred(cx, static_cast<int>(cy) + 9, "OFF", kInk);
        return;
    }
    const float wide = static_cast<float>(r.w) * 0.5f - 8.0f;
    const float tall = static_cast<float>(r.h) * 0.5f - 8.0f;
    const float thrown = jitter_of(s, Gauge::Target) * 0.5f;
    const float x = std::clamp(
        (s.locked ? aim_needle(s.aim_turn_deg, 45.0f) * wide : -wide) + thrown, -wide, wide);
    const float y = std::clamp(
        (s.locked ? -aim_needle(s.aim_pitch_deg, 20.0f) * tall : tall) - thrown, -tall, tall);
    c.line(cx + x, static_cast<float>(r.y) + 9.0f, cx + x, static_cast<float>(r.y + r.h) - 12.0f,
           kInk);
    c.line(static_cast<float>(r.x) + 5.0f, cy + y, static_cast<float>(r.x + r.w) - 5.0f, cy + y,
           kAccent);
    if (s.locked && s.auto_holding) {
        c.text_centred(cx, r.y + 4, "AUTO", kAccent);
    } else if (s.locked && s.lead) {
        c.text_centred(cx, r.y + 4, "LEAD", kAccent);
    }
    if (s.locked) {
        const std::string range =
            std::to_string(static_cast<int>(std::lround(s.target_ft / 10.0f)) * 10) + "FT";
        const int w = text_width(range) + 4;
        c.fill({static_cast<int>(cx) - w / 2, r.y + r.h - 11, w, 8}, kDark);
        c.text_centred(cx, r.y + r.h - 9, range, kInk);
    }
    if (s.locked && s.on_target) {
        c.frame({r.x + 2, r.y + 2, r.w - 4, r.h - 4}, kGood);
    }
}

// The attitude indicator, narrow, with the turn needle and the slip ball under it.
void horizon(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("horizon_face");
    Canvas& c = p.canvas();
    const ArtRect a{r.x + 3, r.y + 3, r.w - 6, r.h - 17};
    const float cx = a.cx();
    const float cy = a.cy();
    const float b = (s.bank_deg + jitter_of(s, Gauge::Pitch) + scrambled(s, 4, 90.0f)) * kRad;
    const float pitch = s.pitch_deg + jitter_of(s, Gauge::Pitch) * 0.4f + scrambled(s, 5, 25.0f);
    for (int y = a.y; y < a.y + a.h; ++y) {
        for (int x = a.x; x < a.x + a.w; ++x) {
            const float d = (static_cast<float>(x) + 0.5f - cx) * std::sin(b) +
                            (static_cast<float>(y) + 0.5f - cy) * std::cos(b) - pitch;
            c.set(x, y, std::abs(d) < 0.6f ? kInk : d > 0.0f ? kEarth : kSky);
        }
    }
    for (const int deg : {-20, -10, 10, 20}) {
        const float off = pitch - static_cast<float>(deg);
        const float mx = cx + std::sin(b) * off;
        const float my = cy + std::cos(b) * off;
        const float half = std::abs(deg) == 10 ? 5.0f : 8.0f;
        const float x0 = mx - std::cos(b) * half;
        const float y0 = my + std::sin(b) * half;
        const float x1 = mx + std::cos(b) * half;
        const float y1 = my - std::sin(b) * half;
        const auto in = [&a](float x, float y) {
            return x >= static_cast<float>(a.x) && x < static_cast<float>(a.x + a.w) &&
                   y >= static_cast<float>(a.y) && y < static_cast<float>(a.y + a.h);
        };
        if (in(x0, y0) && in(x1, y1)) {
            c.line(x0, y0, x1, y1, rgb(230, 226, 204, 170));
        }
    }
    const int ix = static_cast<int>(cx);
    const int iy = static_cast<int>(cy);
    c.fill({ix - 10, iy, 6, 2}, kAccent);
    c.fill({ix + 5, iy, 6, 2}, kAccent);
    c.fill({ix - 5, iy + 2, 2, 2}, kAccent);
    c.fill({ix + 4, iy + 2, 2, 2}, kAccent);
    c.fill({ix, iy, 2, 2}, kAccent);

    // As the pre-war turn-and-bank: the needle's turn rate (full at 120 degrees a second), and
    // the ball thrown about in a stall or a spin.
    const int y = r.y + r.h - 12;
    const int mid = r.x + r.w / 2;
    const float turn =
        std::clamp((s.turn_deg_s + jitter_of(s, Gauge::TurnBank)) / 120.0f, -1.0f, 1.0f);
    c.fill({mid - 1 + static_cast<int>(std::lround(turn * 11.0f)), y, 3, 4}, kInk);
    float ball = 0.0f;
    if (s.going_down) {
        ball = s.turn_deg_s < 0.0f ? 1.0f : -1.0f;
    } else if (s.stall) {
        ball = std::sin(static_cast<float>(s.tick) * 0.25f);
    }
    c.fill({mid - 1 + static_cast<int>(std::lround(ball * 9.0f)), y + 6, 3, 3}, kInk);
}

// Clock, time flown, and the runway: green open, yellow closed with an SOS to call, red closed
// with it used.
void clocks(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("clocks_face");
    Canvas& c = p.canvas();
    c.text_centred(r.cx(), r.y + 11, two(s.clock_h) + ":" + two(s.clock_m), kInk);
    const int flown = static_cast<int>(s.run_s);
    c.text_centred(r.cx(), r.y + 29, two(std::min(99, flown / 60)) + ":" + two(flown % 60), kInk);
    const bool open = s.runway_closed_s <= 0.0f;
    const char* lamp = open         ? "runway_lamp_green"
                       : s.sos_used ? "runway_lamp_red"
                                    : "runway_lamp_yellow";
    p.image(lamp);
    if (s.wrecked) {
        p.put_out(lamp); // shot down: it goes out (the cracked glass goes over it in wear)
    }
    const int left = static_cast<int>(std::ceil(s.runway_closed_s));
    // Under Runway Usage Once there's no clock: it opens with the wave's clear (#361).
    const std::string words = open            ? std::string("OPEN")
                              : s.runway_once ? std::string("CLOSED") // (owner)
                                              : std::to_string(left / 60) + ":" + two(left % 60);
    c.text_centred(r.cx(), r.y + 52, words, open ? kGood : s.sos_used ? kWarn : kAccent);
}

// ---- The XF-77 Starling's instruments (design/starling_panel.md) ----

// A point on a round dial, clockwise from north.
[[nodiscard]] Point star_polar(float cx, float cy, float radius, float deg) noexcept {
    const float a = deg * kRad;
    return {cx + std::sin(a) * radius, cy - std::cos(a) * radius};
}

// Two engine bars with their health, then fuel, then the L-7's four charge cells (one a cannon)
// and its total rounds.
void starling_engines(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("engine_face");
    Canvas& c = p.canvas();
    const int top = r.y + 12;
    constexpr int kTall = 21;
    for (int e = 0; e < std::clamp(s.engines, 1, 2); ++e) {
        const auto i = static_cast<std::size_t>(e);
        const int x = r.x + 7 + e * 20;
        const float thrust =
            rising(s.engine_running[i] ? std::clamp(s.throttle, 0.0f, 1.0f) : 0.0f, s.swing);
        const int t = static_cast<int>(std::lround(thrust * static_cast<float>(kTall - 2)));
        c.fill({x, top, 3, kTall}, rgb(30, 34, 38));
        c.fill({x, top + kTall - 1 - t, 3, t}, kInk);
        const float h = std::clamp(s.engine_share[i], 0.0f, 1.0f);
        const Colour hc = h > 0.66f ? kGood : h > 0.33f ? kAccent : kWarn;
        const int hh =
            static_cast<int>(std::lround(rising(h, s.swing) * static_cast<float>(kTall - 2)));
        c.fill({x + 6, top, 2, kTall}, rgb(30, 34, 38));
        c.fill({x + 6, top + kTall - 1 - hh, 2, hh}, hc);
        const int pct = static_cast<int>(std::lround(thrust * 100.0f));
        c.text_centred(static_cast<float>(x) + 5.5f, top + kTall + 2, std::to_string(pct),
                       h <= 0.0f ? kWarn : kInk);
    }
    const float fuel = std::clamp(s.fuel, 0.0f, 1.0f);
    const float shown = rising(fuel, s.swing);
    const std::string pct = std::to_string(static_cast<int>(std::lround(shown * 100.0f)));
    c.text(r.x + r.w - 4 - text_width(pct), r.y + 43, pct, kInk);
    c.fill({r.x + 4, r.y + 49, 36, 2}, rgb(30, 34, 38));
    c.fill({r.x + 4, r.y + 49, static_cast<int>(std::lround(shown * 36.0f)), 2},
           fuel < kLowFuelShare ? kWarn : kAccent);
    if (s.ammo_count > 0) {
        const AmmoCounter& a = s.ammo[0];
        c.text(r.x + 4, r.y + 53, a.label, kInk);
        const int rounds = std::clamp(a.rounds, 0, 999);
        const std::string digits = std::to_string(1000 + rounds).substr(1);
        c.text(r.x + 29, r.y + 53, digits, kAccent);
        const int per = rounds / 4; // one of the four cannons, at most 200
        for (int k = 0; k < 4; ++k) {
            const int cx = r.x + 4 + k * 9;
            c.fill({cx, r.y + 60, 8, 3}, rgb(30, 34, 38));
            const int lit = std::clamp(per * 8 / 200, 0, 8);
            if (lit > 0) {
                c.fill({cx, r.y + 60, lit, 3}, kStarOrange);
            }
        }
    }
}

// The round radar scope: the same north-up picture the jet's square scope draws, inside a circle.
void starling_radar(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("radar_face");
    Canvas& c = p.canvas();
    const float cx = r.cx();
    const float cy = r.cy();
    const float radius = 25.0f;
    const RadarPicture& seen = s.radar;

    // The sweep: once round in four seconds, amber rays fading behind it.
    const std::uint32_t clock = s.wrecked ? s.shake : s.tick;
    const float at = static_cast<float>(clock % 240u) * 1.5f;
    for (int k = 0; k < 12; ++k) {
        const float a = at - static_cast<float>(k) * 2.0f;
        const Point from = star_polar(cx, cy, 2.0f, a);
        const Point to = star_polar(cx, cy, radius, a);
        const float f = 1.0f - static_cast<float>(k) / 12.0f;
        c.line(from.x, from.y, to.x, to.y,
               rgb(100 + static_cast<int>(f * 110.0f), 66 + static_cast<int>(f * 74.0f),
                   28 + static_cast<int>(f * 26.0f)));
    }
    // The rings and crosshair.
    for (const float at_r : {radius / 3.0f, radius * 2.0f / 3.0f}) {
        c.ring(cx, cy, at_r, kStarGrid);
    }
    c.line(cx - radius, cy, cx + radius, cy, kStarGrid);
    c.line(cx, cy - radius, cx, cy + radius, kStarGrid);

    // The battle area's edges, clipped to the glass.
    const auto sx = [&](float x) { return cx + std::clamp(x, -1.0f, 1.0f) * radius; };
    const auto sy = [&](float y) { return cy - std::clamp(y, -1.0f, 1.0f) * radius; };
    const auto dashed = [&](float x0, float y0, float x1, float y1, Colour col) {
        const float len = std::hypot(x1 - x0, y1 - y0);
        const int n = static_cast<int>(len);
        for (int i = 0; i <= n; ++i) {
            if (i % 5 >= 3) {
                continue;
            }
            const float t = len > 0.0f ? static_cast<float>(i) / len : 0.0f;
            const float x = x0 + (x1 - x0) * t;
            const float y = y0 + (y1 - y0) * t;
            if (std::hypot(x - cx, y - cy) <= radius) {
                c.set(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y)), col);
            }
        }
    };
    for (const float x : {seen.west, seen.east}) {
        if (std::abs(x) <= 1.0f) {
            dashed(sx(x), sy(seen.north), sx(x), sy(seen.south), kStarDim);
        }
    }
    for (const float y : {seen.south, seen.north}) {
        if (std::abs(y) <= 1.0f) {
            dashed(sx(seen.west), sy(y), sx(seen.east), sy(y), kStarDim);
        }
    }

    // Home, your runway: south, on the area's edge, or pointed to from the scope's foot.
    const int hx = static_cast<int>(std::round(cx));
    const int hy = static_cast<int>(std::round(cy - std::clamp(seen.south, -0.8f, 0.8f) * radius));
    c.set(hx, hy - 3, kInk);
    c.fill({hx - 1, hy - 2, 3, 1}, kInk);
    c.fill({hx - 2, hy - 1, 5, 1}, kInk);
    c.fill({hx - 3, hy, 7, 1}, kInk);
    c.fill({hx - 2, hy + 1, 5, 3}, kInk);
    c.fill({hx, hy + 2, 1, 2}, kStarCrt);

    // You, pointing your heading.
    const float h = s.heading_deg * kRad;
    const auto point = [&](float ahead, float side) {
        return Point{cx + std::sin(h) * ahead + std::cos(h) * side,
                     cy - std::cos(h) * ahead + std::sin(h) * side};
    };
    c.line(point(4.0f, 0.0f).x, point(4.0f, 0.0f).y, point(11.0f, 0.0f).x, point(11.0f, 0.0f).y,
           kStarDim);
    c.polygon({point(6.0f, 0.0f), point(-4.0f, 4.0f), point(-2.0f, 0.0f), point(-4.0f, -4.0f)},
              kInk);

    // The planes, kept inside the glass; over your own so one on top of you still shows.
    for (const Blip& b : seen.blips) {
        float bx = std::clamp(b.x, -1.0f, 1.0f) * radius;
        float by = -std::clamp(b.y, -1.0f, 1.0f) * radius;
        const float d = std::hypot(bx, by);
        const float most = radius - 6.0f;
        if (d > most) {
            bx *= most / d;
            by *= most / d;
        }
        const int x = static_cast<int>(std::round(cx + bx));
        const int y = static_cast<int>(std::round(cy + by));
        if (b.kind == BlipKind::Escort || b.kind == BlipKind::Teammate) {
            c.fill({x - 1, y - 1, 3, 3},
                   b.kind == BlipKind::Escort ? kEscortArrow : kTeammateArrow);
            continue;
        }
        if (b.kind == BlipKind::Bomber) {
            c.fill({x - 3, y - 1, 7, 3}, kWarn);
            c.fill({x - 1, y - 2, 3, 5}, kWarn);
        } else {
            c.fill({x - 1, y - 1, 3, 3}, kWarn);
        }
        if (b.locked) {
            c.frame({x - 4, y - 4, 9, 9}, kInk);
        }
        const int mx = x + (b.locked ? 6 : 4);
        if (b.height > 0) {
            c.set(mx + 1, y - 1, kInk);
            c.set(mx, y, kInk);
            c.set(mx + 2, y, kInk);
        } else if (b.height < 0) {
            c.set(mx, y, kInk);
            c.set(mx + 2, y, kInk);
            c.set(mx + 1, y + 1, kInk);
        } else {
            c.fill({mx, y - 1, 3, 1}, kInk);
            c.fill({mx, y + 1, 3, 1}, kInk);
        }
    }
    // The range, on a dark patch at the foot of the glass.
    const std::string range = std::to_string(static_cast<int>(std::lround(seen.miles))) + " MI";
    const int w = text_width(range);
    c.fill({static_cast<int>(cx) - w / 2 - 1, r.y + r.h - 14, w + 2, 7}, kStarCrt);
    c.text_centred(cx, r.y + r.h - 13, range, kAccent);
}

// The heading tape, in the Starling's steel and amber.
void starling_heading(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("heading_face");
    Canvas& c = p.canvas();
    float heading = s.heading_deg + jitter_of(s, Gauge::Compass) + scrambled(s, 1, 90.0f);
    heading = std::fmod(std::fmod(heading, 360.0f) + 360.0f, 360.0f);
    for (int d = -90; d < 450; d += 10) {
        const float x = r.cx() + (static_cast<float>(d) - heading) * 1.45f;
        if (x < static_cast<float>(r.x) + 5.0f || x > static_cast<float>(r.x + r.w) - 5.0f) {
            continue;
        }
        const int deg = (d + 360) % 360;
        if (deg % 30 == 0) {
            const std::string t = deg == 0     ? "N"
                                  : deg == 90  ? "E"
                                  : deg == 180 ? "S"
                                  : deg == 270 ? "W"
                                               : std::to_string(1000 + deg).substr(1);
            c.text_centred(x, r.y + 2, t, deg == 0 ? kAccent : deg % 90 == 0 ? kInk : kStarDim);
        } else {
            c.fill({static_cast<int>(x), r.y + 6, 1, 2}, kStarDim);
        }
    }
    const int deg = static_cast<int>(std::lround(heading)) % 360;
    const int x = static_cast<int>(r.cx()) - 9;
    c.fill({x, r.y, 18, r.h}, kStarSteel);
    c.fill({x + 1, r.y + 1, 16, r.h - 2}, kStarCrt);
    c.text(x + 4, r.y + 3, std::to_string(1000 + deg).substr(1), kInk);
}

// A round speed dial in knots, with a digital window and Mach below it.
void starling_speed(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("speed_face");
    Canvas& c = p.canvas();
    const float knots =
        std::max(0.0f, knots_of(s.speed_mph) + jitter_of(s, Gauge::Airspeed) * 2.0f +
                           scrambled(s, 2, 200.0f)) *
        s.swing;
    const float cx = static_cast<float>(r.x) + 17.5f;
    const float cy = static_cast<float>(r.y) + 16.5f;
    const float a = -135.0f + 270.0f * std::clamp(knots / 800.0f, 0.0f, 1.0f);
    const Point tip = star_polar(cx, cy, 12.0f, a);
    const Point tail = star_polar(cx, cy, -2.0f, a);
    c.line(tail.x, tail.y, tip.x, tip.y, kAccent);
    c.disc(cx, cy, 2.0f, kStarSteelLight);
    c.disc(cx, cy, 1.0f, kStarSteelDark);
    c.text_centred(static_cast<float>(r.x) + 17.5f, r.y + 36,
                   std::to_string(static_cast<int>(std::lround(knots))), kAccent);
    const float feet = s.height_u * kFeetPerU;
    const int hundredths = static_cast<int>(std::lround(mach_of(knots / 0.868976f, feet) * 100.0f));
    const std::string mach =
        (hundredths >= 100 ? std::to_string(hundredths / 100) : std::string()) + "." +
        two(hundredths % 100);
    c.text_centred(static_cast<float>(r.x) + 17.5f, r.y + 46, mach, kInk);
}

// A round altitude dial in feet, with a digital window and climb below it.
void starling_alt(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("alt_face");
    Canvas& c = p.canvas();
    const float feet =
        std::max(0.0f, s.height_u * kFeetPerU + jitter_of(s, Gauge::Altimeter) * 40.0f +
                           scrambled(s, 3, 3000.0f)) *
        s.swing;
    const float cx = static_cast<float>(r.x) + 17.5f;
    const float cy = static_cast<float>(r.y) + 16.5f;
    const float a = -135.0f + 270.0f * std::clamp(feet / 70000.0f, 0.0f, 1.0f);
    const Point tip = star_polar(cx, cy, 12.0f, a);
    const Point tail = star_polar(cx, cy, -2.0f, a);
    c.line(tail.x, tail.y, tip.x, tip.y, kAccent);
    c.disc(cx, cy, 2.0f, kStarSteelLight);
    c.disc(cx, cy, 1.0f, kStarSteelDark);
    const std::string now = std::to_string(static_cast<int>(std::lround(feet / 10.0f)) * 10);
    c.text_centred(static_cast<float>(r.x) + 17.5f, r.y + 36, now, kAccent);
    const int tenths = static_cast<int>(std::lround(
        (s.vz_u_s * kFeetPerU * 60.0f + jitter_of(s, Gauge::Climb) * 200.0f) * s.swing / 100.0f));
    const int size = std::abs(tenths);
    std::string climb = tenths < 0 ? "-" : "+";
    climb += std::to_string(size / 10);
    if (size < 100) {
        climb += "." + std::to_string(size % 10);
    }
    climb += "K";
    c.text_centred(static_cast<float>(r.x) + 17.5f, r.y + 46, climb, kInk);
}

// The round attitude indicator, with the turn needle and slip ball under it.
void starling_horizon(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("horizon_face");
    Canvas& c = p.canvas();
    const float cx = static_cast<float>(r.x) + 21.0f;
    const float cy = static_cast<float>(r.y) + 21.0f;
    constexpr float kR = 17.0f;
    const float b = (s.bank_deg + jitter_of(s, Gauge::Pitch) + scrambled(s, 4, 90.0f)) * kRad;
    const float pitch = s.pitch_deg + jitter_of(s, Gauge::Pitch) * 0.4f + scrambled(s, 5, 25.0f);
    for (int y = static_cast<int>(cy - kR); y <= static_cast<int>(cy + kR); ++y) {
        for (int x = static_cast<int>(cx - kR); x <= static_cast<int>(cx + kR); ++x) {
            const float dx = static_cast<float>(x) + 0.5f - cx;
            const float dy = static_cast<float>(y) + 0.5f - cy;
            if (dx * dx + dy * dy > kR * kR) {
                continue;
            }
            const float d = dx * std::sin(b) + dy * std::cos(b) - pitch;
            c.set(x, y, std::abs(d) < 0.6f ? kAccent : d > 0.0f ? kStarEarth : kStarSky);
        }
    }
    for (const int deg : {-20, -10, 10, 20}) {
        const float off = pitch - static_cast<float>(deg);
        const float mx = cx + std::sin(b) * off;
        const float my = cy + std::cos(b) * off;
        const float half = std::abs(deg) == 10 ? 5.0f : 8.0f;
        const Point a{mx - std::cos(b) * half, my + std::sin(b) * half};
        const Point e{mx + std::cos(b) * half, my - std::sin(b) * half};
        if (std::hypot(a.x - cx, a.y - cy) <= kR - 1.0f &&
            std::hypot(e.x - cx, e.y - cy) <= kR - 1.0f) {
            c.line(a.x, a.y, e.x, e.y, kInk);
        }
    }
    const int ix = static_cast<int>(cx);
    const int iy = static_cast<int>(cy);
    c.fill({ix - 10, iy, 6, 2}, kAccent);
    c.fill({ix + 5, iy, 6, 2}, kAccent);
    c.fill({ix - 5, iy + 2, 2, 2}, kAccent);
    c.fill({ix + 4, iy + 2, 2, 2}, kAccent);
    c.fill({ix, iy, 2, 2}, kAccent);
    const int y = r.y + 46;
    const int mid = static_cast<int>(r.x + r.w / 2);
    c.fill({mid - 15, y, 30, 1}, kStarSteelDark);
    const float turn =
        std::clamp((s.turn_deg_s + jitter_of(s, Gauge::TurnBank)) / 120.0f, -1.0f, 1.0f);
    c.fill({mid - 1 + static_cast<int>(std::lround(turn * 11.0f)), y - 2, 3, 4}, kInk);
    float ball = 0.0f;
    if (s.going_down) {
        ball = s.turn_deg_s < 0.0f ? 1.0f : -1.0f;
    } else if (s.stall) {
        ball = std::sin(static_cast<float>(s.tick) * 0.25f);
    }
    c.fill({mid - 12, r.y + 53, 24, 1}, kStarSteelDark);
    c.fill({mid - 1 + static_cast<int>(std::lround(ball * 9.0f)), r.y + 52, 3, 3}, kInk);
}

// Time, time flown and the runway: the static labels and the XF-77 STARLING plate are in the art.
void starling_clocks(const PanelState& s, Painter& p) {
    const ArtRect r = p.rect("clocks_face");
    Canvas& c = p.canvas();
    c.text_centred(r.cx(), r.y + 11, two(s.clock_h) + ":" + two(s.clock_m), kInk);
    const int flown = static_cast<int>(s.run_s);
    c.text_centred(r.cx(), r.y + 27, two(std::min(99, flown / 60)) + ":" + two(flown % 60), kInk);
    const bool open = s.runway_closed_s <= 0.0f;
    const char* lamp = open         ? "runway_lamp_green"
                       : s.sos_used ? "runway_lamp_red"
                                    : "runway_lamp_yellow";
    p.image(lamp);
    if (s.wrecked) {
        p.put_out(lamp);
    }
    const int left = static_cast<int>(std::ceil(s.runway_closed_s));
    const std::string words = open            ? std::string("OPEN")
                              : s.runway_once ? std::string("CLOSED")
                                              : std::to_string(left / 60) + ":" + two(left % 60);
    c.text(r.x + 4, r.y + 42, words, open ? kGood : s.sos_used ? kWarn : kAccent);
}

// ---- the screens' glitches ----

[[nodiscard]] std::vector<Colour> grab(const Canvas& c, const ArtRect& r) {
    std::vector<Colour> out;
    out.reserve(static_cast<std::size_t>(r.w) * static_cast<std::size_t>(r.h));
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            out.push_back(c.at(x, y));
        }
    }
    return out;
}

// A band of the screen's rows thrown sideways, wrapping within it.
void tear(Canvas& c, const ArtRect& in, int from, int rows, int dx) {
    const std::vector<Colour> was = grab(c, in);
    for (int y = std::max(0, from); y < std::min(from + rows, in.h); ++y) {
        for (int x = 0; x < in.w; ++x) {
            const int sx = ((x - dx) % in.w + in.w) % in.w;
            c.put(in.x + x, in.y + y, was[static_cast<std::size_t>(y * in.w + sx)]);
        }
    }
}

// A faint copy of the screen's bright pixels beside themselves.
void ghost(Canvas& c, const ArtRect& in, int dx, Colour alpha) {
    const std::vector<Colour> was = grab(c, in);
    for (int y = 0; y < in.h; ++y) {
        for (int x = std::max(0, dx); x < std::min(in.w, in.w + dx); ++x) {
            const Colour px = was[static_cast<std::size_t>(y * in.w + x - dx)];
            const Colour light = ((px >> 16u) & 0xffu) + ((px >> 8u) & 0xffu) + (px & 0xffu);
            if (light > 250u) {
                c.set(in.x + x, in.y + y, (px & 0x00ffffffu) | (alpha << 24u));
            }
        }
    }
}

// A dead patch: black, with a few stuck pixels.
void dead(Canvas& c, const ArtRect& in, std::uint64_t roll) {
    const int w = std::min(in.w, 8 + static_cast<int>(roll % 12u));
    const int h = std::min(in.h, 6 + static_cast<int>((roll >> 8u) % 8u));
    const int x0 = in.x + static_cast<int>((roll >> 16u) % static_cast<unsigned>(in.w - w + 1));
    const int y0 = in.y + static_cast<int>((roll >> 32u) % static_cast<unsigned>(in.h - h + 1));
    c.fill({x0, y0, w, h}, kDark);
    for (int i = 0; i < w * h / 16; ++i) {
        const std::uint64_t spot = hash2(roll, i, 0, 31);
        const std::array<Colour, 4> stuck{kAccent, kGood, kInk, kWarn};
        c.set(x0 + static_cast<int>(spot % static_cast<unsigned>(w)),
              y0 + static_cast<int>((spot >> 16u) % static_cast<unsigned>(h)),
              stuck[(spot >> 32u) % stuck.size()]);
    }
    c.fill({x0, y0 + h / 3, w, 1}, kBrass);
}

// Broken lines of coloured noise.
void noise(Canvas& c, const ArtRect& in, std::uint64_t roll, int lines) {
    for (int i = 0; i < lines; ++i) {
        const std::uint64_t h = hash2(roll, i, 1, 37);
        const int y = in.y + static_cast<int>(h % static_cast<unsigned>(std::max(1, in.h)));
        const int w = std::min(in.w, 6 + static_cast<int>((h >> 16u) % 40u));
        const int x = in.x + static_cast<int>((h >> 32u) % static_cast<unsigned>(in.w - w + 1));
        for (int k = 0; k < w; ++k) {
            const std::uint64_t bit = hash2(h, k, 2, 41);
            const std::array<Colour, 4> kinds{kInk, kBrass, kDimInk, kAccent};
            if (bit % 3u != 0u) {
                c.set(x + k, y, (kinds[(bit >> 8u) % 4u] & 0x00ffffffu) | 0xb0000000u);
            }
        }
    }
}

[[nodiscard]] ArtRect inner(const ArtRect& r) noexcept {
    return {r.x + 2, r.y + 2, std::max(1, r.w - 4), std::max(1, r.h - 4)};
}

// A damaged screen: the harder it jitters, the more it tears, doubles and dies in patches.
void glitch(Canvas& c, const ArtRect& screen, const GaugeFault& fault, std::uint32_t tick,
            int which) {
    const ArtRect in = inner(screen);
    if (fault.blank) {
        c.fill({in.x, in.y, in.w, in.h}, kDark);
        return;
    }
    const float jitter = std::abs(fault.jitter_deg);
    if (jitter <= 0.0f) {
        return;
    }
    const std::uint64_t h = hash2(0, which, static_cast<int>(tick / 6u), 23);
    tear(c, in, static_cast<int>(h % static_cast<unsigned>(in.h)),
         2 + static_cast<int>((h >> 16u) % 4u),
         static_cast<int>(std::lround(fault.jitter_deg * 0.7f)));
    if (jitter > 3.0f && (h >> 24u) % 3u == 0u) {
        ghost(c, in, 3 + static_cast<int>((h >> 32u) % 3u), 0x60u);
    }
    if (jitter > 6.0f && (h >> 40u) % 4u == 0u) {
        dead(c, in, h);
    }
}

// Shot down, every screen breaks as the message line does.
void broken_screen(Canvas& c, const ArtRect& screen, std::uint32_t shake, int which) {
    const ArtRect in = inner(screen);
    const std::uint64_t h = hash2(0, which, static_cast<int>(shake / 4u), 27);
    ghost(c, in, 3 + static_cast<int>(h % 5u), 0x78u);
    ghost(c, in, -3 - static_cast<int>((h >> 8u) % 4u), 0x46u);
    tear(c, in, static_cast<int>((h >> 16u) % static_cast<unsigned>(in.h)), 5,
         (h & 1u) != 0u ? 7 : -7);
    tear(c, in, static_cast<int>((h >> 24u) % static_cast<unsigned>(in.h)), 3,
         (h & 2u) != 0u ? 4 : -4);
    noise(c, in, h, in.h > 20 ? 4 : 1);
    if ((h >> 40u) % 3u == 0u) {
        dead(c, in, hash2(0, which, 0, 29)); // the same patch stays dead
    }
    if ((h >> 48u) % 12u == 0u) {
        c.fill({in.x, in.y, in.w, in.h}, rgb(0, 0, 0, 150)); // it dims for a moment
    }
}

// A crack across a screen, sized to it.
void crack(Painter& p, const ArtRect& r, int variant) {
    if (r.w <= 0) {
        return;
    }
    const int small = std::min(r.w, r.h);
    const int size = small >= 48 ? 48 : small >= 38 ? 38 : small >= 30 ? 30 : small >= 24 ? 24 : 16;
    const std::string name =
        "crack_" + std::to_string(size) + "_" + static_cast<char>('a' + variant % kCrackVariants);
    p.stamp(name, r.x + r.w / 2, r.y + r.h / 2);
}

void wear(const PanelState& s, Painter& p) {
    Canvas& c = p.canvas();
    const ArtRect strip = p.rect("message_background");
    const ArtRect diagram = p.rect("damage_background");
    if (s.wrecked) {
        for (std::size_t i = 0; i < kScreens.size(); ++i) {
            const ArtRect r = p.rect(kScreens[i]);
            if (r.w > 0) {
                broken_screen(c, r, s.shake, static_cast<int>(i));
            }
        }
        broken_screen(c, p.rect("caution_face"), s.shake, static_cast<int>(kScreens.size()));
        struct Wound {
            int x;
            int y;
            bool tear;
            int variant;
        };
        constexpr std::array<Wound, 5> kWounds = {{{105, 62, false, 1},
                                                   {310, 62, true, 0},
                                                   {398, 8, false, 2},
                                                   {58, 30, false, 0},
                                                   {354, 64, true, 1}}};
        for (const Wound& w : kWounds) {
            p.stamp(panel_picture(w.tear, w.variant), w.x, w.y);
        }
        int n = 0;
        for (const char* name : kScreens) {
            if (std::string_view(name) != "heading_face") {
                crack(p, p.rect(name), (n * 3 + 2) % kCrackVariants);
            }
            ++n;
        }
        crack(p, p.rect("caution_face"), 1);
        p.stamp("crack_diagram", diagram.x + diagram.w / 2, diagram.y + diagram.h / 2);
        for (const int at : {50, 354}) {
            p.stamp("strip_crack", strip.x + at, strip.y + strip.h / 2);
        }
        const ArtRect lamp = p.rect("runway_lamp_green");
        p.stamp("lamp_broken", lamp.x + lamp.w / 2, lamp.y + lamp.h / 2);
        return;
    }
    // Glitching screens first, then the glass cracked over them.
    for (std::size_t i = 0; i < kScreens.size(); ++i) {
        const ArtRect r = p.rect(kScreens[i]);
        if (r.w > 0) {
            glitch(c, r, screen_fault(s, kScreens[i]), s.tick, static_cast<int>(i));
        }
    }
    // Holes and tears never on the warnings, the message strip, the damage diagram or the lamp;
    // the diagram's glass cracks, off centre so the plane still reads.
    const std::vector<ArtRect> keep = {p.rect("caution_face"), strip, diagram,
                                       p.rect("runway_lamp_green")};
    for (const PanelMark& m : s.panel_marks) {
        p.stamp(panel_picture(m.tear, m.variant), m.x, m.y, keep);
    }
    if (s.diagram_cracks > 0 && diagram.w > 0) {
        p.stamp("crack_48_a", diagram.x + diagram.w / 2 + 14, diagram.y + diagram.h / 2 - 14);
    }
    if (s.diagram_cracks > 1 && diagram.w > 0) {
        p.stamp("crack_48_b", diagram.x + diagram.w / 2 - 14, diagram.y + diagram.h / 2 + 12);
    }
    for (int i = 0; i < kGauges; ++i) {
        const int cracked = s.crack[static_cast<std::size_t>(i)];
        const char* screen = kScreenOf[static_cast<std::size_t>(i)];
        if (cracked > 0 && screen[0] != '\0') {
            crack(p, p.rect(screen), cracked - 1);
        }
    }
}

} // namespace

void paint_jet_panel(Painter& p, const PanelState& s) {
    p.image("panel_background");
    p.stretched("message_background");
    const ArtRect strip = p.rect("message_background");
    const Colour said = s.tone == Tone::Warning ? kWarn : s.tone == Tone::Notice ? kAccent : kInk;
    if (s.wrecked) {
        broken_words(p.canvas(), strip, s.message, said, s.shake);
    } else {
        p.strip_words(strip.cx(), strip.cy(), s.message, said, s.hold, s.pad_family, s.accent,
                      kAccent);
    }
    p.image("caution_face");
    for (const char* face : kScreens) {
        p.image(face);
    }
    cautions(s, p);
    engines(s, p);
    radar(s, p);
    heading_tape(s, p);
    speed_tape(s, p);
    targeting(s, p);
    alt_tape(s, p);
    horizon(s, p);
    clocks(s, p);
    damage_diagram(s, p);
    wear(s, p);
}

// The XF-77 Starling's cockpit (design/starling_panel.md): the same glass instruments in dark
// gunmetal, with amber/red CRTs, round dials, a round radar and the L-7's charge cells.
void paint_starling_panel(Painter& p, const PanelState& s) {
    p.image("panel_background");
    p.stretched("message_background");
    const ArtRect strip = p.rect("message_background");
    const Colour said = s.tone == Tone::Warning ? kWarn : s.tone == Tone::Notice ? kAccent : kInk;
    if (s.wrecked) {
        broken_words(p.canvas(), strip, s.message, said, s.shake);
    } else {
        p.strip_words(strip.cx(), strip.cy(), s.message, said, s.hold, s.pad_family, s.accent,
                      kAccent);
    }
    p.image("caution_face");
    for (const char* face : kScreens) {
        p.image(face);
    }
    cautions(s, p, 16);
    starling_engines(s, p);
    starling_radar(s, p);
    starling_heading(s, p);
    starling_speed(s, p);
    targeting(s, p);
    starling_alt(s, p);
    starling_horizon(s, p);
    starling_clocks(s, p);
    damage_diagram(s, p);
    wear(s, p);
}

} // namespace wof
