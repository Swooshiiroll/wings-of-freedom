#pragma once

#include <cstdint>

#include "core/look.hpp"
#include "core/planes.hpp"
#include "core/progress.hpp"

namespace wof {

// The Hangar (design/paint_unlocks.md, #290; menus.md, #310): a showcase of the save's planes and
// their paint looks, and the only place a look is equipped. A menu-style list of the planes you
// own, a nation at a time (the plane screen's nation tab), the lit one drawn large in side
// profile. Selecting a plane moves to its looks: Plain, then the Ace (Experte) and the Tour
// Complete look, each with its name and year; a locked one greyed out with its goal and your best.
// Selecting an unlocked look equips it for the save. No SDL; the front end draws it.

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
// has only Plain). In the looks, equip the lit look if it's unlocked; a locked one does nothing.
ShowcaseAction showcase_select(Showcase& s, Progress& g) noexcept;
// Esc: from the looks back to the planes; from the planes out of the Hangar.
ShowcaseAction showcase_back(Showcase& s) noexcept;
// The mouse: lights a plane (by its step) or a look, if it can be lit.
void showcase_point_plane(Showcase& s, const Progress& g, int step) noexcept;
void showcase_point_look(Showcase& s, int look) noexcept;

// How many looks the lit plane has to show: 3, or 1 (Plain) for a plane without looks.
[[nodiscard]] int showcase_looks(const Showcase& s) noexcept;
// The look the profile shows: in the looks, the lit one if it's unlocked, else the one the plane
// wears; in the planes, the one it wears.
[[nodiscard]] Look showcase_shown(const Showcase& s, const Progress& g) noexcept;

} // namespace wof
