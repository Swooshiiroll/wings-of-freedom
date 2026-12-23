#pragma once

#include <SDL3/SDL.h>

#include <string>

#include "core/menu.hpp"
#include "core/settings.hpp"
#include "core/weapons.hpp"

namespace wof::game {

// Draws the pause and options menus (core/menu.hpp) over the view, in art pixels, with the debug
// font. `weapons` gives the aim bands for their descriptions.
void draw_menu(SDL_Renderer* r, const Menu& m, const Settings& s, const WeaponParams& weapons,
               int view_w, int view_h);

// How many characters a row's value has (0 for none), to find its arrows (core/menu.hpp).
[[nodiscard]] int menu_value_chars(const Menu& m, const Settings& s, int row);
// Whether a row's value is drawn "<value>", its arrows tight (core/menu.hpp, value_tight; #399).
[[nodiscard]] bool menu_value_tight(const Menu& m, const Settings& s, int row);

// A scancode's name for the player's keyboard layout, a mouse button's (#445), or "-" for none.
[[nodiscard]] std::string key_label(int scancode);

} // namespace wof::game
