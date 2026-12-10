#include "core/pad_drawing.hpp"

#include <array>
#include <cmath>
#include <utility>

#include "core/colour.hpp"
#include "core/pad_icons.hpp"

namespace wof {
namespace {

constexpr int kW = kPadDrawW;
constexpr int kH = kPadDrawH;

constexpr Colour kBody = rgb(58, 66, 82);
constexpr Colour kPanel = rgb(46, 52, 66); // a darker part of the face (DualSense, Steam 2026)
constexpr Colour kShadow = rgb(30, 34, 44);
constexpr Colour kRim = rgb(150, 162, 186);
constexpr Colour kRimLow = rgb(96, 106, 126);
constexpr Colour kWell = rgb(36, 42, 54);
constexpr Colour kWellRim = rgb(96, 106, 126);
constexpr Colour kCap = rgb(84, 94, 112);
constexpr Colour kCapRim = rgb(132, 142, 162);
constexpr Colour kCapDip = rgb(70, 78, 94);
constexpr Colour kCross = rgb(150, 154, 162);
constexpr Colour kTrigger = rgb(74, 83, 100);
constexpr Colour kBumper = rgb(104, 114, 134);
constexpr Colour kScreen = rgb(14, 18, 24);

// The pixel across the middle from `x`.
[[nodiscard]] constexpr int mx(int x) noexcept {
    return kW - 1 - x;
}

[[nodiscard]] constexpr Rect mirrored(Rect r) noexcept {
    return {kW - r.x - r.w, r.y, r.w, r.h};
}

// The owner's photos (2026-12-10) to the drawing: `cx` the photo's middle, `top` its top, `s` the
// scale, so each pad is 106 px tall from row 6.
struct Trace {
    float cx;
    float top;
    float s;

    [[nodiscard]] Point p(float x, float y) const noexcept {
        return {100.0f + (x - cx) * s, 6.0f + (y - top) * s};
    }
    [[nodiscard]] int x(float px) const noexcept {
        return static_cast<int>(std::floor(100.0f + (px - cx) * s));
    }
    [[nodiscard]] int y(float py) const noexcept {
        return static_cast<int>(std::floor(6.0f + (py - top) * s));
    }
};

// A left half, top middle round to the bottom middle, made whole.
[[nodiscard]] std::vector<Point> whole(const Trace& t,
                                       std::initializer_list<std::pair<int, int>> half) {
    const auto at = [&t](std::pair<int, int> xy) {
        return t.p(static_cast<float>(xy.first), static_cast<float>(xy.second));
    };
    std::vector<Point> out;
    for (const auto& xy : half) {
        out.push_back(at(xy));
    }
    for (auto it = half.end(); it != half.begin();) {
        --it;
        const Point q = at(*it);
        out.push_back({static_cast<float>(kW) - q.x, q.y});
    }
    return out;
}

enum class Dpad : std::uint8_t {
    Well,  // Xbox: a cross in a round dip
    Split, // DualSense: four arrow buttons
    Cross, // the 2026 Steam Controller, the Deck
    OnPad, // the 2015 Steam Controller: marked on its left trackpad
};

// Where everything is.
struct Layout {
    std::vector<Point> outline;
    std::vector<Point> panel; // a darker part of the face, if any
    int bump0, bump1;         // the left bumper's columns; the right one mirrored
    int trig0, trig1;         // the left trigger's, behind it
    int lsx, lsy;             // left stick
    int rsx, rsy;             // right stick (the 2015 pad: its right trackpad)
    float stick_r;
    int dx, dy, arm; // the D-pad (the 2015 pad: its left trackpad), arm: middle to an arrow's
    Dpad dpad;
    int fx, fy, gap; // the face buttons' middle, and from it to each button's
    int bx, by;      // Select (View, Create, the left arrow)
    int sx, sy;      // Start (Menu, Options, the right arrow)
    int gx, gy;      // the guide button (Xbox, PS, Steam)
    float gr;
};

[[nodiscard]] Layout layout(PadModel m) {
    switch (m) {
    case PadModel::Xbox: {
        const Trace t{430.0f, 140.0f, 0.171f};
        return {whole(t, {{430, 150},
                          {300, 143},
                          {200, 148},
                          {130, 168},
                          {80, 215},
                          {45, 300},
                          {25, 400},
                          {20, 500},
                          {28, 590},
                          {50, 670},
                          {90, 740},
                          {135, 760},
                          {180, 748},
                          {220, 705},
                          {265, 630},
                          {310, 575},
                          {370, 557},
                          {430, 555}}),
                {},
                t.x(120),
                t.x(300),
                t.x(150),
                t.x(270),
                t.x(215),
                t.y(280),
                t.x(550),
                t.y(425),
                9.4f,
                t.x(300),
                t.y(435),
                7,
                Dpad::Well,
                t.x(655),
                t.y(295),
                10,
                t.x(365),
                t.y(293),
                mx(t.x(365)),
                t.y(293),
                99,
                t.y(185),
                4.8f};
    }
    case PadModel::DualSense: {
        const Trace t{315.0f, 98.0f, 0.2637f};
        return {whole(t, {{315, 100},
                          {225, 100},
                          {180, 105},
                          {140, 115},
                          {110, 140},
                          {98, 180},
                          {95, 230},
                          {100, 300},
                          {108, 370},
                          {118, 440},
                          {130, 490},
                          {150, 500},
                          {170, 492},
                          {190, 460},
                          {215, 390},
                          {250, 335},
                          {285, 325},
                          {315, 325}}),
                whole(t, {{315, 200}, {200, 200}, {190, 240}, {215, 300}, {260, 325}, {315, 340}}),
                t.x(140),
                t.x(215),
                t.x(150),
                t.x(205),
                t.x(250),
                t.y(250),
                mx(t.x(250)),
                t.y(250),
                7.9f,
                t.x(160),
                t.y(182),
                8,
                Dpad::Split,
                mx(t.x(160)),
                t.y(182),
                9,
                t.x(190),
                t.y(128),
                mx(t.x(190)),
                t.y(128),
                99,
                t.y(262),
                3.5f};
    }
    case PadModel::SteamController: {
        const Trace t{425.0f, 38.0f, 0.2573f};
        return {whole(t, {{425, 40},
                          {330, 40},
                          {250, 40},
                          {200, 45},
                          {172, 65},
                          {156, 110},
                          {150, 180},
                          {153, 250},
                          {163, 320},
                          {178, 385},
                          {195, 432},
                          {222, 450},
                          {248, 442},
                          {266, 410},
                          {290, 380},
                          {330, 370},
                          {425, 370}}),
                whole(t, {{425, 185}, {215, 185}, {200, 260}, {220, 330}, {290, 380}, {425, 380}}),
                t.x(195),
                t.x(290),
                t.x(205),
                t.x(280),
                t.x(338),
                t.y(145),
                mx(t.x(338)),
                t.y(145),
                9.0f,
                t.x(243),
                t.y(110),
                11,
                Dpad::Cross,
                mx(t.x(243)),
                t.y(110),
                9,
                t.x(322),
                t.y(72),
                mx(t.x(322)),
                t.y(72),
                99,
                t.y(108),
                4.6f};
    }
    case PadModel::SteamController2015: {
        const Trace t{425.0f, 65.0f, 0.2812f};
        return {whole(t, {{425, 66},
                          {350, 68},
                          {300, 72},
                          {260, 88},
                          {240, 105},
                          {215, 150},
                          {207, 200},
                          {212, 260},
                          {222, 330},
                          {230, 390},
                          {240, 430},
                          {262, 442},
                          {285, 432},
                          {310, 395},
                          {340, 330},
                          {380, 305},
                          {425, 300}}),
                {},
                t.x(235),
                t.x(330),
                t.x(250),
                t.x(320),
                t.x(365),
                t.y(245),
                mx(t.x(283)),
                t.y(170),
                8.4f,
                t.x(283),
                t.y(170),
                11,
                Dpad::OnPad,
                119,
                57,
                9,
                87,
                t.y(158),
                mx(87),
                t.y(158),
                99,
                t.y(160),
                4.8f};
    }
    case PadModel::SteamDeck: { // no photo: the real one is about 2.5 to 1
        const Trace t{100.0f, 6.0f, 1.0f};
        return {whole(t, {{100, 12},
                          {16, 12},
                          {8, 15},
                          {3, 24},
                          {2, 48},
                          {3, 70},
                          {8, 84},
                          {16, 93},
                          {30, 95},
                          {42, 91},
                          {54, 84},
                          {100, 84}}),
                {},
                10,
                46,
                16,
                42,
                40,
                34,
                mx(40),
                34,
                9.0f,
                18,
                33,
                9,
                Dpad::Cross,
                mx(18),
                33,
                9,
                52,
                20,
                mx(52),
                20,
                52,
                79,
                4.0f};
    }
    }
    return layout(PadModel::Xbox);
}

// Where the body is, one bit a pixel.
class Mask {
  public:
    explicit Mask(const std::vector<Point>& outline) : c_(kW, kH) {
        c_.polygon(outline, rgb(255, 255, 255));
    }
    [[nodiscard]] bool in(int x, int y) const noexcept { return (c_.at(x, y) >> 24u) != 0u; }
    // The body's top row in a column.
    [[nodiscard]] int top(int x) const noexcept {
        for (int y = 0; y < kH; ++y) {
            if (in(x, y)) {
                return y;
            }
        }
        return kH;
    }

  private:
    Canvas c_;
};

void rounded(Canvas& c, Rect r, Colour colour) {
    c.fill({r.x + 1, r.y, r.w - 2, r.h}, colour);
    c.fill({r.x, r.y + 1, r.w, r.h - 2}, colour);
}

// The body: a shadow under it, a light rim along its top and left edges, a darker one below, and
// the darker panel inside.
void body(Canvas& c, const Mask& mask, const std::vector<Point>& panel) {
    Canvas inside(kW, kH);
    inside.polygon(panel, rgb(255, 255, 255));
    for (int y = 0; y < kH; ++y) {
        for (int x = 0; x < kW; ++x) {
            if (!mask.in(x, y)) {
                if (mask.in(x, y - 2) || mask.in(x, y - 1)) {
                    c.set(x, y, kShadow);
                }
                continue;
            }
            const bool top = !mask.in(x, y - 1) || !mask.in(x - 1, y);
            const bool low = !mask.in(x, y + 1) || !mask.in(x + 1, y);
            const bool dark = (inside.at(x, y) >> 24u) != 0u;
            c.set(x, y, top ? kRim : low ? kRimLow : dark ? kPanel : kBody);
        }
    }
}

// A bumper along the body's top edge, the trigger peeking out behind it.
void tabs(Canvas& c, const Mask& mask, int b0, int b1, int t0, int t1) {
    for (int x = t0; x <= t1; ++x) {
        const int top = mask.top(x);
        const int lift = x == t0 || x == t1 ? 1 : 0;
        c.fill({x, top - 6 + lift, 1, 3 - lift}, kTrigger);
    }
    for (int x = b0; x <= b1; ++x) {
        const int top = mask.top(x);
        const int lift = x == b0 || x == b1 ? 1 : 0;
        c.fill({x, top - 3 + lift, 1, 3 - lift}, kBumper);
        c.set(x, top - 3 + lift, kRim);
    }
}

void stick(Canvas& c, int x, int y, float r) {
    const float cx = static_cast<float>(x) + 0.5f;
    const float cy = static_cast<float>(y) + 0.5f;
    c.disc(cx, cy, r, kWell);
    c.ring(cx, cy, r, kWellRim);
    c.disc(cx, cy, r * 0.7f, kCap);
    c.ring(cx, cy, r * 0.7f, kCapRim);
    c.ring(cx, cy, r * 0.4f, kCapDip);
}

void dpad(Canvas& c, const Layout& l) {
    const int x = l.dx;
    const int y = l.dy;
    const int a = l.arm;
    switch (l.dpad) {
    case Dpad::Well:
        c.disc(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, 9.4f, kWell);
        c.ring(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, 9.4f, kWellRim);
        c.fill({x - 2, y - a, 5, 2 * a + 1}, kCross);
        c.fill({x - a, y - 2, 2 * a + 1, 5}, kCross);
        break;
    case Dpad::Split: // four buttons, each pointing in
        for (int i = 0; i < 4; ++i) {
            const int sx = i == 2 ? -1 : i == 3 ? 1 : 0;
            const int sy = i == 0 ? -1 : i == 1 ? 1 : 0;
            const int ax = x + sx * (a - 2);
            const int ay = y + sy * (a - 2);
            if (sx == 0) {
                c.fill({ax - 2, ay - 2, 5, 5}, kCross);
                c.fill({ax - 1, ay - sy * 3, 3, 1}, kCross);
            } else {
                c.fill({ax - 2, ay - 2, 5, 5}, kCross);
                c.fill({ax - sx * 3, ay - 1, 1, 3}, kCross);
            }
        }
        break;
    case Dpad::Cross:
        c.fill({x - 4, y - a - 1, 9, 2 * a + 3}, kWell);
        c.fill({x - a - 1, y - 4, 2 * a + 3, 9}, kWell);
        c.fill({x - 3, y - a, 7, 2 * a + 1}, kCross);
        c.fill({x - a, y - 3, 2 * a + 1, 7}, kCross);
        c.fill({x - 1, y - 1, 3, 3}, kCapRim);
        break;
    case Dpad::OnPad: // a cross pressed into the trackpad
        c.frame({x - 2, y - a - 1, 5, 2 * a + 3}, kWellRim);
        c.frame({x - a - 1, y - 2, 2 * a + 3, 5}, kWellRim);
        c.fill({x - 1, y - 1, 3, 3}, kWell);
        break;
    }
}

void icon_at(Canvas& c, int x, int y, PadFamily f, PadButton b) {
    draw_pad_icon(c, x - pad_icon_width(f, b) / 2, y - kPadIconH / 2, f, b);
}

void faces(Canvas& c, const Layout& l, PadFamily f) {
    icon_at(c, l.fx, l.fy - l.gap, f, PadButton::Y);
    icon_at(c, l.fx - l.gap, l.fy, f, PadButton::X);
    icon_at(c, l.fx + l.gap, l.fy, f, PadButton::B);
    icon_at(c, l.fx, l.fy + l.gap, f, PadButton::A);
}

void guide(Canvas& c, int x, int y, float r) {
    const float cx = static_cast<float>(x) + 0.5f;
    const float cy = static_cast<float>(y) + 0.5f;
    c.disc(cx, cy, r, kWellRim);
    c.ring(cx, cy, r, kRim);
}

// A trackpad, square and turned by `turn` radians (the 2026 pad's lean inward).
void square_pad(Canvas& c, float cx, float cy, float half, float turn) {
    const float co = std::cos(turn);
    const float si = std::sin(turn);
    std::vector<Point> corners;
    for (const auto& [px, py] : std::array<std::pair<float, float>, 4>{
             {{-half, -half}, {half, -half}, {half, half}, {-half, half}}}) {
        corners.push_back({cx + px * co - py * si, cy + px * si + py * co});
    }
    c.polygon(corners, kWell);
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const Point a = corners[i];
        const Point b = corners[(i + 1) % corners.size()];
        c.line(a.x, a.y, b.x, b.y, kWellRim);
    }
}

void round_pad(Canvas& c, int x, int y, float r) {
    const float cx = static_cast<float>(x) + 0.5f;
    const float cy = static_cast<float>(y) + 0.5f;
    c.disc(cx, cy, r, kWell);
    c.ring(cx, cy, r, kWellRim);
    c.ring(cx, cy, r - 3.0f, rgb(46, 53, 66));
}

// A small dark pill: Share, the mic, the quick access button.
void pill(Canvas& c, Rect r) {
    rounded(c, r, kWell);
}

} // namespace

std::vector<PadSpot> pad_spots(PadModel m) {
    const Layout l = layout(m);
    const Mask mask(l.outline);
    const auto tab = [&](int a, int b, int down, PadButton button) {
        const int x = (a + b) / 2;
        return PadSpot{button, x, mask.top(x) - down};
    };
    return {tab(l.trig0, l.trig1, 5, PadButton::LeftTrigger),
            tab(mx(l.trig1), mx(l.trig0), 5, PadButton::RightTrigger),
            tab(l.bump0, l.bump1, 2, PadButton::LeftShoulder),
            tab(mx(l.bump1), mx(l.bump0), 2, PadButton::RightShoulder),
            {PadButton::LeftStick, l.lsx, l.lsy},
            {PadButton::RightStick, l.rsx, l.rsy},
            {PadButton::DpadUp, l.dx, l.dy - l.arm + 1},
            {PadButton::DpadDown, l.dx, l.dy + l.arm - 1},
            {PadButton::DpadLeft, l.dx - l.arm + 1, l.dy},
            {PadButton::DpadRight, l.dx + l.arm - 1, l.dy},
            {PadButton::Y, l.fx, l.fy - l.gap},
            {PadButton::X, l.fx - l.gap, l.fy},
            {PadButton::B, l.fx + l.gap, l.fy},
            {PadButton::A, l.fx, l.fy + l.gap},
            {PadButton::Back, l.bx, l.by},
            {PadButton::Start, l.sx, l.sy},
            {PadButton::Guide, l.gx, l.gy}};
}

void draw_pad_model(Canvas& c, int x, int y, PadModel m) {
    const Layout l = layout(m);
    const PadFamily f = family_of(m);
    const Mask mask(l.outline);
    Canvas d(kW, kH);
    body(d, mask, l.panel);
    tabs(d, mask, l.bump0, l.bump1, l.trig0, l.trig1);
    tabs(d, mask, mx(l.bump1), mx(l.bump0), mx(l.trig1), mx(l.trig0));

    switch (m) {
    case PadModel::Xbox:
        pill(d, {97, l.by + 7, 6, 3}); // Share
        break;
    case PadModel::DualSense:
        rounded(d, {76, 7, 48, 26}, kWell); // the touchpad
        d.fill({78, 7, 44, 1}, kWellRim);
        for (const int sx : {95, 97, 102, 104}) { // the speaker
            d.set(sx, 37, kWell);
        }
        pill(d, {97, l.gy + 8, 6, 2}); // the mic
        break;
    case PadModel::SteamController:
        square_pad(d, static_cast<float>(l.lsx) - 6.0f, 65.5f, 16.0f, -0.09f);
        square_pad(d, static_cast<float>(l.rsx) + 7.0f, 65.5f, 16.0f, 0.09f);
        pill(d, {96, 64, 8, 4}); // the quick access button
        for (const int dot : {97, 102}) {
            d.set(dot, 65, kCross);
        }
        d.fill({99, 65, 2, 1}, kCross);
        break;
    case PadModel::SteamController2015:
        round_pad(d, l.dx, l.dy, 16.9f);
        round_pad(d, l.rsx, l.rsy, 16.9f);
        break;
    case PadModel::SteamDeck:
        d.fill({56, 14, 88, 66}, kShadow);
        d.fill({58, 16, 84, 62}, kScreen);
        d.frame({57, 15, 86, 64}, kWellRim);
        rounded(d, {20, 52, 26, 26}, kWell); // the trackpads
        d.fill({21, 52, 24, 1}, kWellRim);
        rounded(d, mirrored({20, 52, 26, 26}), kWell);
        d.fill(mirrored({21, 52, 24, 1}), kWellRim);
        guide(d, mx(52), 79, 3.0f); // the quick access button
        break;
    }

    stick(d, l.lsx, l.lsy, l.stick_r);
    if (m != PadModel::SteamController2015) {
        stick(d, l.rsx, l.rsy, l.stick_r);
    }
    dpad(d, l);
    faces(d, l, f);
    if (m == PadModel::DualSense) { // Create and Options: small pills, as on the pad
        rounded(d, {l.bx - 1, l.by - 3, 3, 7}, kCapRim);
        rounded(d, {l.sx - 1, l.sy - 3, 3, 7}, kCapRim);
    } else {
        icon_at(d, l.bx, l.by, f, PadButton::Back);
        icon_at(d, l.sx, l.sy, f, PadButton::Start);
    }
    guide(d, l.gx, l.gy, l.gr);
    for (int row = 0; row < kH; ++row) {
        for (int col = 0; col < kW; ++col) {
            const Colour p = d.at(col, row);
            if ((p >> 24u) != 0u) {
                c.set(x + col, y + row, p);
            }
        }
    }
}

} // namespace wof
