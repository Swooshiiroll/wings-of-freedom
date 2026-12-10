#include "core/pad_icons.hpp"

#include <array>
#include <string_view>

#include "core/colour.hpp"
#include "core/pixel_font.hpp"

namespace wof {
namespace {

constexpr Colour kBody = rgb(46, 50, 58);
constexpr Colour kEdge = rgb(150, 154, 162);
constexpr Colour kTab = rgb(196, 198, 204);
constexpr Colour kInkDark = rgb(20, 22, 26);
constexpr Colour kWhite = rgb(240, 240, 235);
constexpr Colour kLitArm = rgb(255, 220, 90);
constexpr Colour kSteamFace = rgb(92, 96, 106); // the Steam pads' grey face buttons

[[nodiscard]] const char* tab_words(PadFamily f, PadButton b) noexcept {
    const bool x = f != PadFamily::PlayStation; // the Steam pads' tabs are named as Xbox's
    switch (b) {
    case PadButton::LeftShoulder:
        return x ? "LB" : "L1";
    case PadButton::RightShoulder:
        return x ? "RB" : "R1";
    case PadButton::LeftTrigger:
        return x ? "LT" : "L2";
    case PadButton::RightTrigger:
        return x ? "RT" : "R2";
    case PadButton::LeftStick:
        return x ? "LS" : "L3";
    case PadButton::RightStick:
        return x ? "RS" : "R3";
    default:
        return nullptr;
    }
}

template <std::size_t N>
void bits(Canvas& c, int x, int y, const std::array<std::string_view, N>& rows, Colour colour) {
    for (std::size_t r = 0; r < N; ++r) {
        for (std::size_t i = 0; i < rows[r].size(); ++i) {
            if (rows[r][i] == '#') {
                c.set(x + static_cast<int>(i), y + static_cast<int>(r), colour);
            }
        }
    }
}

void round_button(Canvas& c, int x, int y, Colour colour) {
    bits<9>(c, x, y,
            {"..#####..", ".#######.", "#########", "#########", "#########", "#########",
             "#########", ".#######.", "..#####.."},
            colour);
}

[[nodiscard]] Colour xbox_colour(PadButton b) noexcept {
    return b == PadButton::A   ? rgb(104, 192, 76)
           : b == PadButton::B ? rgb(224, 74, 62)
           : b == PadButton::X ? rgb(66, 136, 224)
                               : rgb(236, 190, 48);
}

[[nodiscard]] const char* xbox_letter(PadButton b) noexcept {
    return b == PadButton::A ? "A" : b == PadButton::B ? "B" : b == PadButton::X ? "X" : "Y";
}

// A PlayStation face button's shape, 5 x 5.
void ps_shape(Canvas& c, int x, int y, PadButton b) {
    switch (b) {
    case PadButton::A: // cross
        bits<5>(c, x, y, {"#...#", ".#.#.", "..#..", ".#.#.", "#...#"}, rgb(126, 164, 238));
        break;
    case PadButton::B: // circle
        bits<5>(c, x, y, {".###.", "#...#", "#...#", "#...#", ".###."}, rgb(240, 100, 100));
        break;
    case PadButton::X: // square
        bits<5>(c, x, y, {"#####", "#...#", "#...#", "#...#", "#####"}, rgb(226, 138, 200));
        break;
    default: // triangle
        bits<5>(c, x, y, {"..#..", ".#.#.", ".#.#.", "#...#", "#####"}, rgb(86, 204, 160));
        break;
    }
}

void share_marks(Canvas& c, int x, int y) {
    bits<5>(c, x, y, {"#.#.#", "#.#.#", ".....", ".#.#.", "..#.."}, kWhite);
}

void face(Canvas& c, int x, int y, PadFamily f, PadButton b) {
    if (f == PadFamily::Xbox) {
        round_button(c, x, y, xbox_colour(b));
        c.text(x + 3, y + 2, xbox_letter(b), kInkDark);
        return;
    }
    if (f == PadFamily::Steam) {
        round_button(c, x, y, kSteamFace);
        c.text(x + 3, y + 2, xbox_letter(b), kWhite);
        return;
    }
    round_button(c, x, y, kBody);
    ps_shape(c, x + 2, y + 2, b);
}

void dpad(Canvas& c, int x, int y, PadButton b) {
    c.fill({x + 3, y, 3, 9}, kEdge);
    c.fill({x, y + 3, 9, 3}, kEdge);
    const Rect arm = b == PadButton::DpadUp     ? Rect{x + 3, y, 3, 4}
                     : b == PadButton::DpadDown ? Rect{x + 3, y + 5, 3, 4}
                     : b == PadButton::DpadLeft ? Rect{x, y + 3, 4, 3}
                                                : Rect{x + 5, y + 3, 4, 3};
    c.fill(arm, kLitArm);
}

// Start and Select: Xbox's Menu and View, PlayStation's Options and Share.
void small_button(Canvas& c, int x, int y, PadFamily f, PadButton b) {
    c.fill({x + 1, y, 9, 9}, kBody);
    c.fill({x, y + 1, 11, 7}, kBody);
    if (b == PadButton::Start) {
        c.fill({x + 3, y + 2, 5, 1}, kWhite);
        c.fill({x + 3, y + 4, 5, 1}, kWhite);
        c.fill({x + 3, y + 6, 5, 1}, kWhite);
    } else if (f != PadFamily::PlayStation) {
        c.frame({x + 2, y + 2, 5, 4}, kWhite);
        c.frame({x + 4, y + 4, 5, 4}, kWhite);
    } else {
        share_marks(c, x + 3, y + 2);
    }
}

} // namespace

int pad_icon_width(PadFamily f, PadButton b) noexcept {
    if (const char* words = tab_words(f, b)) {
        return text_width(words) + 4;
    }
    return b == PadButton::Start || b == PadButton::Back ? 11 : 9;
}

void draw_pad_icon(Canvas& c, int x, int y, PadFamily f, PadButton b) noexcept {
    const char* words = tab_words(f, b);
    const int w = pad_icon_width(f, b);
    switch (b) {
    case PadButton::A:
    case PadButton::B:
    case PadButton::X:
    case PadButton::Y:
        face(c, x, y, f, b);
        break;
    case PadButton::DpadUp:
    case PadButton::DpadDown:
    case PadButton::DpadLeft:
    case PadButton::DpadRight:
        dpad(c, x, y, b);
        break;
    case PadButton::Start:
    case PadButton::Back:
        small_button(c, x, y, f, b);
        break;
    case PadButton::LeftShoulder:
    case PadButton::RightShoulder:
        c.fill({x + 1, y + 1, w - 2, 7}, kTab);
        c.fill({x, y + 2, w, 5}, kTab);
        c.text(x + 2, y + 2, words, kInkDark);
        break;
    case PadButton::LeftTrigger:
    case PadButton::RightTrigger:
        // Rounded over the top, flat below: a trigger.
        c.fill({x + 2, y, w - 4, 1}, kTab);
        c.fill({x + 1, y + 1, w - 2, 1}, kTab);
        c.fill({x, y + 2, w, 7}, kTab);
        c.text(x + 2, y + 2, words, kInkDark);
        break;
    case PadButton::LeftStick:
    case PadButton::RightStick:
        // A stick pressed in: a ring round its name.
        c.fill({x + 1, y, w - 2, 9}, kEdge);
        c.fill({x, y + 1, w, 7}, kEdge);
        c.fill({x + 1, y + 1, w - 2, 7}, kBody);
        c.text(x + 2, y + 2, words, kWhite);
        break;
    case PadButton::Guide:
        break;
    }
}

// The message strip's buttons, 8 px high, each drawn whole: the letters sit on rows 2..6, level
// with the strip's words.
void draw_pad_strip_icon(Canvas& c, int x, int y, PadFamily f, PadButton b) noexcept {
    const char* words = tab_words(f, b);
    const int w = pad_icon_width(f, b);
    const auto disc = [&](Colour colour) {
        bits<8>(c, x, y,
                {"..#####..", ".#######.", "#########", "#########", "#########", "#########",
                 ".#######.", "..#####.."},
                colour);
    };
    switch (b) {
    case PadButton::A:
    case PadButton::B:
    case PadButton::X:
    case PadButton::Y:
        if (f == PadFamily::Xbox) {
            disc(xbox_colour(b));
            c.text(x + 3, y + 2, xbox_letter(b), kInkDark);
        } else if (f == PadFamily::Steam) {
            disc(kSteamFace);
            c.text(x + 3, y + 2, xbox_letter(b), kWhite);
        } else {
            disc(kBody);
            ps_shape(c, x + 2, y + 2, b);
        }
        break;
    case PadButton::DpadUp:
    case PadButton::DpadDown:
    case PadButton::DpadLeft:
    case PadButton::DpadRight: {
        c.fill({x + 3, y, 2, 8}, kEdge);
        c.fill({x, y + 3, 8, 2}, kEdge);
        const Rect arm = b == PadButton::DpadUp     ? Rect{x + 3, y, 2, 3}
                         : b == PadButton::DpadDown ? Rect{x + 3, y + 5, 2, 3}
                         : b == PadButton::DpadLeft ? Rect{x, y + 3, 3, 2}
                                                    : Rect{x + 5, y + 3, 3, 2};
        c.fill(arm, kLitArm);
        break;
    }
    case PadButton::Start:
    case PadButton::Back:
        c.fill({x + 1, y, w - 2, 8}, kBody);
        c.fill({x, y + 1, w, 6}, kBody);
        if (b == PadButton::Start) {
            for (int row = 2; row <= 6; row += 2) {
                c.fill({x + 3, y + row, 5, 1}, kWhite);
            }
        } else if (f != PadFamily::PlayStation) {
            c.frame({x + 2, y + 1, 5, 4}, kWhite);
            c.frame({x + 4, y + 3, 5, 4}, kWhite);
        } else {
            share_marks(c, x + 3, y + 2);
        }
        break;
    case PadButton::LeftShoulder:
    case PadButton::RightShoulder:
        c.fill({x + 1, y, w - 2, 8}, kTab);
        c.fill({x, y + 1, w, 6}, kTab);
        c.text(x + 2, y + 2, words, kInkDark);
        break;
    case PadButton::LeftTrigger:
    case PadButton::RightTrigger:
        c.fill({x + 2, y, w - 4, 1}, kTab);
        c.fill({x + 1, y + 1, w - 2, 1}, kTab);
        c.fill({x, y + 2, w, 6}, kTab);
        c.text(x + 2, y + 2, words, kInkDark);
        break;
    case PadButton::LeftStick:
    case PadButton::RightStick:
        c.fill({x + 1, y, w - 2, 8}, kEdge);
        c.fill({x, y + 1, w, 6}, kEdge);
        c.fill({x + 1, y + 1, w - 2, 6}, kBody);
        c.text(x + 2, y + 2, words, kWhite);
        break;
    case PadButton::Guide:
        break;
    }
}

} // namespace wof
