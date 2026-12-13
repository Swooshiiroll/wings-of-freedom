#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "core/canvas.hpp"
#include "core/dashboard.hpp"

namespace wof {

// The cockpit dashboard painted from its pixel art (design/dashboard.md): one picture per part
// of a 480 x 80 design, with a layout file saying where each sits. The still parts are used as
// painted. Needles, hands and the compass card are drawn here as pixel lines and pixel text,
// taking their colour and reach from their parts. The front end loads the pictures and shows
// the canvas.

struct ArtRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    [[nodiscard]] float cx() const noexcept {
        return static_cast<float>(x) + static_cast<float>(w) * 0.5f;
    }
    [[nodiscard]] float cy() const noexcept {
        return static_cast<float>(y) + static_cast<float>(h) * 0.5f;
    }
};

struct ArtLayout {
    Colour fill = rgb(78, 82, 55); // beside the panel on a wider screen
    std::map<std::string, ArtRect, std::less<>> parts;
    std::map<std::string, Colour, std::less<>> colours; // each part's main colour

    [[nodiscard]] const ArtRect* find(std::string_view name) const noexcept;
    [[nodiscard]] Colour colour(std::string_view name) const noexcept; // ink if not given
};

using ArtPictures = std::map<std::string, Picture, std::less<>>;

// layout.txt: "fill R G B", then "name x y w h R G B" per part; # starts a comment. Each bad
// line, and each part the panel needs but can't find, adds a line to `errors`. True if there
// were none.
bool parse_art_layout(std::string_view text, ArtLayout& layout, std::string& errors,
                      PanelKind panel = PanelKind::PreWar);

// Paints the whole panel onto a canvas of kPanelW x kPanelH, the pre-war one or the jet's by
// `s.panel` (with that panel's layout and art). A part with no picture is left out.
// Cockpit damage is drawn from the damage art, which shares `art` under its own names.
// At power-on (the mission intro) the needles swing up by `s.swing` (the altimeter rounds to the
// height times it), and the damage diagram's box ("damage_background", everything painted in it)
// is dimmed by `s.diagram_glow`; nothing else is.
void paint_panel(Canvas& c, const ArtLayout& layout, const ArtPictures& art, const PanelState& s);

// A colour at `glow` of its brightness (PanelState::diagram_glow): its red, green and blue scaled,
// 0 black, its alpha kept; unchanged from 1 up.
[[nodiscard]] Colour dimmed(Colour c, float glow) noexcept;

// The damage art's names (assets/damage/NAME.png).
[[nodiscard]] std::vector<std::string> damage_art_names();

// The shattered canopy over a play area of the canvas's size, from the damage art: see-through but
// for the cracks, and wholly clear in each impact's hole (magenta in the art).
void paint_canopy(Canvas& c, const ArtPictures& art);

} // namespace wof
