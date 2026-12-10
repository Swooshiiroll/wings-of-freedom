#include "core/pad_drawing.hpp"

#include <array>
#include <cmath>

#include "core/colour.hpp"
#include "core/pad_icons.hpp"

namespace wof {
namespace {

constexpr int kW = kPadDrawW;
constexpr int kH = kPadDrawH;

constexpr Colour kBody = rgb(58, 66, 82);
constexpr Colour kShadow = rgb(30, 34, 44);
constexpr Colour kRim = rgb(150, 162, 186);
constexpr Colour kRimLow = rgb(96, 106, 126);
constexpr Colour kWell = rgb(40, 46, 58);
constexpr Colour kWellRim = rgb(96, 106, 126);
constexpr Colour kCap = rgb(84, 94, 112);
constexpr Colour kCapRim = rgb(132, 142, 162);
constexpr Colour kCapDip = rgb(70, 78, 94);
constexpr Colour kCross = rgb(150, 154, 162);
constexpr Colour kTrigger = rgb(74, 83, 100);
constexpr Colour kBumper = rgb(90, 100, 118);
constexpr Colour kDim = rgb(70, 78, 96);
constexpr Colour kScreen = rgb(14, 18, 24);

// The pixel across the middle from `x`.
[[nodiscard]] constexpr int mx(int x) noexcept {
    return kW - 1 - x;
}

[[nodiscard]] constexpr Rect mirrored(Rect r) noexcept {
    return {kW - r.x - r.w, r.y, r.w, r.h};
}

// Where everything is: the left half of the body, and the rest by their middles.
struct Layout {
    std::vector<Point> half; // the body's outline, top middle round the left to the bottom middle
    Rect trigger;            // the left ones; the right ones are mirrored
    Rect bumper;
    int lsx, lsy; // left stick
    int rsx, rsy; // right stick (the 2015 pad: its right trackpad)
    int dx, dy;   // the D-pad (the 2015 pad: its left trackpad)
    int fx, fy;   // the face buttons' middle
    int gap;      // between a face button's middle and the cluster's
    int bx, by;   // Select (View, Create)
    int sx, sy;   // Start (Menu, Options)
    int gx, gy;   // the guide button
    float gr;
};

[[nodiscard]] Layout layout(PadModel m) {
    switch (m) {
    case PadModel::Xbox:
        return {{{100, 26},
                 {78, 24},
                 {62, 20},
                 {44, 20},
                 {30, 25},
                 {19, 36},
                 {11, 54},
                 {7, 72},
                 {9, 86},
                 {16, 94},
                 {28, 95},
                 {40, 89},
                 {52, 79},
                 {66, 75},
                 {84, 76},
                 {100, 76}},
                {38, 1, 26, 11},
                {30, 13, 40, 9},
                52,
                44,
                mx(76),
                64,
                76,
                64,
                mx(52),
                44,
                10,
                84,
                40,
                mx(84),
                40,
                99,
                32,
                4.5f};
    case PadModel::DualSense:
        return {{{100, 22},
                 {80, 21},
                 {62, 18},
                 {44, 19},
                 {30, 25},
                 {19, 37},
                 {11, 55},
                 {7, 73},
                 {9, 87},
                 {17, 95},
                 {29, 95},
                 {40, 87},
                 {52, 77},
                 {68, 78},
                 {86, 80},
                 {100, 80}},
                {38, 1, 26, 11},
                {30, 12, 40, 9},
                76,
                64,
                mx(76),
                64,
                48,
                44,
                mx(48),
                44,
                10,
                68,
                28,
                mx(68),
                28,
                99,
                58,
                4.0f};
    case PadModel::SteamController:
        return {{{100, 24},
                 {74, 22},
                 {54, 18},
                 {36, 20},
                 {23, 27},
                 {14, 40},
                 {9, 58},
                 {7, 76},
                 {10, 88},
                 {18, 95},
                 {32, 95},
                 {46, 91},
                 {58, 86},
                 {72, 82},
                 {88, 80},
                 {100, 80}},
                {34, 1, 28, 11},
                {28, 12, 40, 9},
                72,
                56,
                mx(72),
                56,
                44,
                40,
                mx(44),
                40,
                10,
                84,
                34,
                mx(84),
                34,
                99,
                46,
                4.5f};
    case PadModel::SteamController2015:
        return {{{100, 22},
                 {76, 20},
                 {54, 16},
                 {36, 18},
                 {22, 26},
                 {13, 40},
                 {8, 58},
                 {8, 76},
                 {13, 88},
                 {22, 95},
                 {34, 94},
                 {46, 86},
                 {58, 80},
                 {76, 82},
                 {100, 84}},
                {36, 1, 28, 11},
                {30, 10, 40, 9},
                80,
                70,
                mx(52),
                44,
                52,
                44,
                122,
                68,
                9,
                82,
                42,
                mx(82),
                42,
                99,
                32,
                6.0f};
    case PadModel::SteamDeck:
        return {{{100, 12},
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
                 {100, 84}},
                {16, 0, 26, 10},
                {10, 9, 36, 9},
                40,
                34,
                mx(40),
                34,
                18,
                33,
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
    return layout(PadModel::Xbox);
}

void rounded(Canvas& c, Rect r, Colour colour) {
    c.fill({r.x + 1, r.y, r.w - 2, r.h}, colour);
    c.fill({r.x, r.y + 1, r.w, r.h - 2}, colour);
}

// The body: a shadow under it, a light rim along its top and left edges, a darker one below.
void body(Canvas& c, int ox, int oy, const std::vector<Point>& half) {
    std::vector<Point> outline = half;
    for (auto it = half.rbegin(); it != half.rend(); ++it) {
        outline.push_back({static_cast<float>(kW) - it->x, it->y});
    }
    Canvas mask(kW, kH);
    mask.polygon(outline, rgb(255, 255, 255));
    const auto in = [&mask](int x, int y) { return (mask.at(x, y) >> 24u) != 0u; };
    for (int y = 0; y < kH; ++y) {
        for (int x = 0; x < kW; ++x) {
            if (!in(x, y)) {
                if (in(x, y - 2) || in(x, y - 1)) {
                    c.set(ox + x, oy + y, kShadow);
                }
                continue;
            }
            const bool top = !in(x, y - 1) || !in(x - 1, y);
            const bool low = !in(x, y + 1) || !in(x + 1, y);
            c.set(ox + x, oy + y, top ? kRim : low ? kRimLow : kBody);
        }
    }
}

void stick(Canvas& c, int x, int y) {
    const float cx = static_cast<float>(x) + 0.5f;
    const float cy = static_cast<float>(y) + 0.5f;
    c.disc(cx, cy, 10.0f, kWell);
    c.ring(cx, cy, 10.0f, kWellRim);
    c.disc(cx, cy, 7.0f, kCap);
    c.ring(cx, cy, 7.0f, kCapRim);
    c.ring(cx, cy, 4.0f, kCapDip);
}

void dpad(Canvas& c, int x, int y) {
    c.fill({x - 4, y - 10, 9, 21}, kWell);
    c.fill({x - 10, y - 4, 21, 9}, kWell);
    c.fill({x - 3, y - 9, 7, 19}, kCross);
    c.fill({x - 9, y - 3, 19, 7}, kCross);
    c.fill({x - 1, y - 1, 3, 3}, kCapRim);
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

void tab(Canvas& c, Rect r, Colour colour, PadFamily f, PadButton b) {
    rounded(c, r, colour);
    c.fill({r.x + 2, r.y, r.w - 4, 1}, kRim);
    icon_at(c, r.x + r.w / 2, r.y + r.h / 2, f, b);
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

void round_pad(Canvas& c, int x, int y, float r, bool cross) {
    const float cx = static_cast<float>(x) + 0.5f;
    const float cy = static_cast<float>(y) + 0.5f;
    c.disc(cx, cy, r, kWell);
    c.ring(cx, cy, r, kWellRim);
    c.ring(cx, cy, r - 3.0f, rgb(48, 55, 68));
    if (cross) { // the D-pad's marks round the edge
        const int d = static_cast<int>(r) - 6;
        for (const auto& [ax, ay] :
             std::array<std::pair<int, int>, 4>{{{0, -d}, {0, d}, {-d, 0}, {d, 0}}}) {
            c.fill({x + ax - 1, y + ay - 1, 3, 3}, kCross);
        }
    }
}

void back_button(Canvas& c, Rect r) {
    rounded(c, r, kDim);
    c.fill({r.x + 1, r.y, r.w - 2, 1}, kRimLow);
}

} // namespace

std::vector<PadSpot> pad_spots(PadModel m) {
    const Layout l = layout(m);
    const auto mid = [](Rect r, PadButton b) { return PadSpot{b, r.x + r.w / 2, r.y + r.h / 2}; };
    const int arm = m == PadModel::SteamController2015 ? 11 : 6;
    return {
        mid(l.trigger, PadButton::LeftTrigger),  mid(mirrored(l.trigger), PadButton::RightTrigger),
        mid(l.bumper, PadButton::LeftShoulder),  mid(mirrored(l.bumper), PadButton::RightShoulder),
        {PadButton::LeftStick, l.lsx, l.lsy},    {PadButton::RightStick, l.rsx, l.rsy},
        {PadButton::DpadUp, l.dx, l.dy - arm},   {PadButton::DpadDown, l.dx, l.dy + arm},
        {PadButton::DpadLeft, l.dx - arm, l.dy}, {PadButton::DpadRight, l.dx + arm, l.dy},
        {PadButton::Y, l.fx, l.fy - l.gap},      {PadButton::X, l.fx - l.gap, l.fy},
        {PadButton::B, l.fx + l.gap, l.fy},      {PadButton::A, l.fx, l.fy + l.gap},
        {PadButton::Back, l.bx, l.by},           {PadButton::Start, l.sx, l.sy},
        {PadButton::Guide, l.gx, l.gy}};
}

void draw_pad_model(Canvas& c, int x, int y, PadModel m) {
    const Layout l = layout(m);
    const PadFamily f = family_of(m);
    Canvas d(kW, kH);
    tab(d, l.trigger, kTrigger, f, PadButton::LeftTrigger);
    tab(d, mirrored(l.trigger), kTrigger, f, PadButton::RightTrigger);
    body(d, 0, 0, l.half);
    tab(d, l.bumper, kBumper, f, PadButton::LeftShoulder);
    tab(d, mirrored(l.bumper), kBumper, f, PadButton::RightShoulder);

    switch (m) {
    case PadModel::Xbox:
        break;
    case PadModel::DualSense:
        rounded(d, {78, 22, 44, 24}, kWell); // the touchpad
        d.fill({80, 22, 40, 1}, kWellRim);
        break;
    case PadModel::SteamController:
        square_pad(d, 46.5f, 72.5f, 9.0f, -0.21f);
        square_pad(d, static_cast<float>(mx(46)) + 0.5f, 72.5f, 9.0f, 0.21f);
        for (const Rect r : {Rect{11, 60, 4, 9}, Rect{11, 73, 4, 9}}) {
            back_button(d, r);
            back_button(d, mirrored(r));
        }
        break;
    case PadModel::SteamController2015:
        round_pad(d, l.dx, l.dy, 17.0f, true);
        round_pad(d, l.rsx, l.rsy, 17.0f, false);
        back_button(d, {14, 70, 4, 11});
        back_button(d, mirrored({14, 70, 4, 11}));
        break;
    case PadModel::SteamDeck:
        d.fill({56, 14, 88, 66}, kShadow);
        d.fill({58, 16, 84, 62}, kScreen);
        d.frame({57, 15, 86, 64}, kWellRim);
        rounded(d, {20, 52, 26, 26}, kWell); // the trackpads
        d.frame({21, 52, 24, 1}, kWellRim);
        rounded(d, mirrored({20, 52, 26, 26}), kWell);
        d.frame(mirrored({21, 52, 24, 1}), kWellRim);
        for (const Rect r : {Rect{4, 50, 3, 8}, Rect{4, 62, 3, 8}}) {
            back_button(d, r);
            back_button(d, mirrored(r));
        }
        guide(d, mx(52), 79, 3.0f); // the quick access button
        break;
    }

    stick(d, l.lsx, l.lsy);
    if (m != PadModel::SteamController2015) {
        stick(d, l.rsx, l.rsy);
        dpad(d, l.dx, l.dy);
    }
    faces(d, l, f);
    icon_at(d, l.bx, l.by, f, PadButton::Back);
    icon_at(d, l.sx, l.sy, f, PadButton::Start);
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
