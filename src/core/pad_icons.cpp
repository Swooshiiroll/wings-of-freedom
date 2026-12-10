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

[[nodiscard]] const char* tab_words(PadFamily f, PadButton b) noexcept {
    const bool x = f == PadFamily::Xbox;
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

void face(Canvas& c, int x, int y, PadFamily f, PadButton b) {
    if (f == PadFamily::Xbox) {
        const Colour colour = b == PadButton::A   ? rgb(104, 192, 76)
                              : b == PadButton::B ? rgb(224, 74, 62)
                              : b == PadButton::X ? rgb(66, 136, 224)
                                                  : rgb(236, 190, 48);
        round_button(c, x, y, colour);
        const char* letter = b == PadButton::A   ? "A"
                             : b == PadButton::B ? "B"
                             : b == PadButton::X ? "X"
                                                 : "Y";
        c.text(x + 3, y + 2, letter, kInkDark);
        return;
    }
    round_button(c, x, y, kBody);
    switch (b) {
    case PadButton::A: // cross
        bits<5>(c, x + 2, y + 2, {"#...#", ".#.#.", "..#..", ".#.#.", "#...#"}, rgb(126, 164, 238));
        break;
    case PadButton::B: // circle
        bits<5>(c, x + 2, y + 2, {".###.", "#...#", "#...#", "#...#", ".###."}, rgb(240, 100, 100));
        break;
    case PadButton::X: // square
        bits<5>(c, x + 2, y + 2, {"#####", "#...#", "#...#", "#...#", "#####"}, rgb(226, 138, 200));
        break;
    default: // triangle
        bits<5>(c, x + 2, y + 2, {"..#..", ".#.#.", ".#.#.", "#...#", "#####"}, rgb(86, 204, 160));
        break;
    }
}

void dpad(Canvas& c, int x, int y, PadButton b) {
    c.fill({x + 3, y, 3, 9}, kEdge);
    c.fill({x, y + 3, 9, 3}, kEdge);
    const Rect arm = b == PadButton::DpadUp     ? Rect{x + 3, y, 3, 4}
                     : b == PadButton::DpadDown ? Rect{x + 3, y + 5, 3, 4}
                     : b == PadButton::DpadLeft ? Rect{x, y + 3, 4, 3}
                                                : Rect{x + 5, y + 3, 4, 3};
    c.fill(arm, rgb(255, 220, 90));
}

// Start and Select: Xbox's Menu and View, PlayStation's Options and Share.
void small_button(Canvas& c, int x, int y, PadFamily f, PadButton b) {
    c.fill({x + 1, y, 9, 9}, kBody);
    c.fill({x, y + 1, 11, 7}, kBody);
    if (b == PadButton::Start) {
        c.fill({x + 3, y + 2, 5, 1}, kWhite);
        c.fill({x + 3, y + 4, 5, 1}, kWhite);
        c.fill({x + 3, y + 6, 5, 1}, kWhite);
    } else if (f == PadFamily::Xbox) {
        c.frame({x + 2, y + 2, 5, 4}, kWhite);
        c.frame({x + 4, y + 4, 5, 4}, kWhite);
    } else {
        bits<5>(c, x + 3, y + 2, {"#.#.#", "#.#.#", ".....", ".#.#.", "..#.."}, kWhite);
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

} // namespace wof
