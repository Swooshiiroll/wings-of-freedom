#pragma once

#include <cstdint>

#include "core/look.hpp"
#include "core/planes.hpp"
#include "core/progress.hpp"

namespace wof {

// The Hangar (design/paint_unlocks.md, #290; menus.md, #310): a showcase of the save's planes and
// their paint looks, and the only place a look is equipped. A menu-style list of the planes you
// own, a nation at a time (the plane screen's nation tab), the lit one drawn from the side and
// from above. Selecting a plane moves to its looks: Plain, then the Ace (Experte) and the Tour
// Complete look once earned, each with its name and year; a locked look isn't shown (owner,
// 2026-12-10). Selecting a look equips it for the save. No SDL; the front end draws it.

struct Showcase {
    int nation = 0;        // nation_slot() of the nation shown
    int plane = 0;         // the lit plane: its step in the nation's line (always one you own)
    bool in_looks = false; // moving through the lit plane's looks
    int look = 0;          // the lit look, a Look's number

    friend constexpr bool operator==(const Showcase&, const Showcase&) = default;
};

// Opens on the plane you fly of `nation`, its looks closed.
[[nodiscard]] Showcase open_showcase(const Progress& g, Nation nation) noexcept;

// The lit plane's id.
[[nodiscard]] PlaneId showcase_plane(const Showcase& s) noexcept;
// Up/Down: to the next owned plane round the list (never one you don't own), or the next look.
void showcase_move(Showcase& s, const Progress& g, int by) noexcept;
// Left/Right in the planes: the next playable nation round, on its plane you fly.
void showcase_nation(Showcase& s, const Progress& g, int by) noexcept;

enum class ShowcaseAction : std::uint8_t {
    None,
    Equipped, // a look was put on: the save should be written
    Back,     // out of the Hangar: to the Singleplayer Menu
};
// Enter: in the planes, open the lit plane's looks, on the look it wears (a plane without looks
// has only Plain). In the looks, equip the lit look.
ShowcaseAction showcase_select(Showcase& s, Progress& g) noexcept;
// Esc: from the looks back to the planes; from the planes out of the Hangar.
ShowcaseAction showcase_back(Showcase& s) noexcept;
// The mouse: lights a plane (by its step), or a look by its row in the looks shown.
void showcase_point_plane(Showcase& s, const Progress& g, int step) noexcept;
void showcase_point_look(Showcase& s, const Progress& g, int row) noexcept;

// The lit plane's looks shown, in order: Plain, then the ones earned (Ace or Experte, Tour
// Complete); a plane without looks has only Plain. How many, and the look at a row (Plain past
// the end).
[[nodiscard]] int showcase_looks(const Showcase& s, const Progress& g) noexcept;
[[nodiscard]] Look showcase_look_at(const Showcase& s, const Progress& g, int row) noexcept;
// The look the plane is drawn in: in the looks, the lit one; in the planes, the one it wears.
[[nodiscard]] Look showcase_shown(const Showcase& s, const Progress& g) noexcept;

// The Hangar's picture of the lit plane (owner, 2026-12-11): its side view on the left and its
// top view (nose up) on the right, at one whole number of pixels to the u, as big as both fit in
// w x h px with margins for their outlines (24 px across in all, 6 up and down). `length`, `span`
// and `height` are the model's reach in u, nose to tail, tip to tip and top to bottom. `side_w`
// is the side view's share of the width, by length against span; the top view has the rest.
struct ShowcaseFit {
    int px = 1;
    int side_w = 0;

    friend constexpr bool operator==(const ShowcaseFit&, const ShowcaseFit&) = default;
};
[[nodiscard]] ShowcaseFit showcase_fit(float length, float span, float height, int w,
                                       int h) noexcept;

} // namespace wof
