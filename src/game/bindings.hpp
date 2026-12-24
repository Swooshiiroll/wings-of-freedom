#pragma once

#include <SDL3/SDL_scancode.h>

#include "core/input.hpp"
#include "core/settings.hpp"

namespace wof::game {

// Turns the keys held into a player's commands, by the settings' bindings (core/settings.hpp:
// scancodes, physical key positions whatever the keyboard layout, and the mouse buttons' codes).

// True if `key`, a scancode or a mouse_code, is bound to `action`.
[[nodiscard]] bool is_key(const KeyBindings& b, Action action, int key) noexcept;

// One tick's command from the keys and mouse buttons held now (`keys`: kKeyCodes of them, by
// code), with the player's auto-leveling in use: the pad's while `pad` (one is connected), else the
// keyboard's (#325). The `_pressed` flags: the switch-weapon, next-wave or extinguisher key went
// down since the last tick (they're presses, not holds).
[[nodiscard]] InputCommand read_command(const Settings& s, const bool* keys, bool switch_pressed,
                                        bool next_pressed, bool extinguish_pressed,
                                        bool sos_pressed, bool pad) noexcept;

} // namespace wof::game
