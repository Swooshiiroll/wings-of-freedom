#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "core/colour.hpp"
#include "core/dashboard.hpp"

namespace wof {

// The dashboard drawn from art (design/dashboard.md): the owner's design as one PNG per part,
// with a layout file saying where each sits. This works out what to draw each frame, in art
// pixels (a 1920 x 320 medium panel); the front end loads the PNGs and draws.

struct ArtRect {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    [[nodiscard]] float cx() const noexcept { return x + w * 0.5f; }
    [[nodiscard]] float cy() const noexcept { return y + h * 0.5f; }
};

struct ArtLayout {
    float width = 1920.0f;
    float height = 320.0f;
    Colour fill = rgb(78, 82, 54); // beside a panel narrower than the screen
    std::map<std::string, ArtRect, std::less<>> parts;

    [[nodiscard]] const ArtRect* find(std::string_view name) const noexcept;
};

// layout.txt: "canvas W H", "fill R G B", then "name x y w h" per part; # starts a comment.
// Each bad line, and each part the panel needs but can't find, adds a line to `errors`. True if
// there were none.
bool parse_art_layout(std::string_view text, ArtLayout& layout, std::string& errors);

struct ArtDraw {
    enum class Kind : std::uint8_t { Image, Text, Line, Dot };
    Kind kind = Kind::Image;
    std::string part; // Image: the PNG's name
    // Image: where; Line: from (x, y) to (w, h); Dot: middle (x, y), radius w; Text: its middle,
    // or its right end with `right`.
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    float src_x = 0.0f; // Image: only this slice across the PNG, as shares of its width
    float src_w = 1.0f;
    float angle_deg = 0.0f; // Image: turned clockwise about (pivot_x, pivot_y)
    float pivot_x = 0.0f;
    float pivot_y = 0.0f;
    std::string text;
    float scale = 4.0f; // Text: art pixels per pixel of the pixel font
    bool right = false;
    bool plate = false;                 // Text: on a dark plate, to read over the needles
    Colour colour = rgb(255, 255, 255); // Text, Line, Dot; an Image's tint
};

struct ArtPoint {
    float x = 0.0f;
    float y = 0.0f;
};

// An image's corners in art pixels, turned clockwise about its pivot: top left, top right, bottom
// right, bottom left. The front end draws these itself: SDL's own rotated draw came out wrong in
// the Linux build.
[[nodiscard]] std::array<ArtPoint, 4> art_corners(const ArtDraw& d) noexcept;

// Everything on the panel, back to front.
[[nodiscard]] std::vector<ArtDraw> panel_art(const ArtLayout& layout, const PanelState& s);

// A panel size's scale against the art (medium is 1).
[[nodiscard]] float art_scale(PanelSize size) noexcept;

} // namespace wof
